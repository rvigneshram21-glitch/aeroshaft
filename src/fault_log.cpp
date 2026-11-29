#include "fault_log.h"
#include <LittleFS.h>
#include <sys/time.h>

static const char* LOG_FILE = "/faults.jsonl";
static const char* OLD_FILE = "/faults.old.jsonl";   // one rotated generation is kept
const size_t LOG_ROTATE_BYTES = 48*1024;

static bool     ready=false;
static uint32_t boot=0, seq=0, lines=0;
static bool     timeSynced=false;

static String js(const char* s){
  String o="\"";
  for(const char* p=s;*p;p++){
    if(*p=='"'||*p=='\\'){ o+='\\'; o+=*p; }
    else if((uint8_t)*p<0x20) o+=' ';
    else o+=*p;
  }
  return o+"\"";
}

static uint32_t countLines(const char* path){
  File f=LittleFS.open(path,"r"); if(!f) return 0;
  uint32_t n=0; while(f.available()){ if(f.read()=='\n') n++; }
  f.close(); return n;
}

bool flogBegin(uint32_t bootCount){
  boot=bootCount;
  ready=LittleFS.begin(true);              // formats the data partition on first use
  if(!ready) return false;
  lines=countLines(OLD_FILE)+countLines(LOG_FILE);
  seq=lines;
  return true;
}
bool flogReady(){ return ready; }

void flogSetTime(uint32_t epoch){
  if(epoch<1600000000UL) return;
  struct timeval tv={(time_t)epoch,0};
  settimeofday(&tv,nullptr);
  timeSynced=true;
}
bool flogTimeSynced(){ return timeSynced; }
uint32_t flogNow(){ return timeSynced?(uint32_t)time(nullptr):0; }

static void append(const String& line){
  if(!ready) return;
  File f=LittleFS.open(LOG_FILE,"a");
  if(!f) return;
  f.print(line); f.print('\n'); f.close();
  lines++;
  if(LittleFS.exists(LOG_FILE)){
    File g=LittleFS.open(LOG_FILE,"r"); size_t sz=g?g.size():0; if(g) g.close();
    if(sz>LOG_ROTATE_BYTES){ LittleFS.remove(OLD_FILE); LittleFS.rename(LOG_FILE,OLD_FILE); lines=countLines(OLD_FILE); }
  }
}

static String head(const char* ev){
  String s="{\"seq\":"+String(++seq)+",\"ev\":\""+ev+"\",\"epoch\":"+String(flogNow())+",\"boot\":"+String(boot)+",\"up\":"+String(millis()/1000UL);
  return s;
}

void flogAlertEvent(const Alert& a, AlertEvent ev){
  static const char* evs[3]={"RAISED","ESCALATED","RESOLVED"};
  String s=head(evs[ev]);
  s+=",\"id\":"+String(a.id)+",\"sev\":"+js(sevName(a.sev))+",\"title\":"+js(a.title)+",\"test\":"+String(a.test?"true":"false");
  s+=",\"conf\":"+String(a.confidence);
  if(ev==AE_RESOLVED){ s+=",\"dur_s\":"+String(a.tLast-a.tStart)+"}"; append(s); return; }
  // Parameters responsible for the alert: abnormal ones, or the first three
  String p; uint8_t used=0;
  for(uint8_t i=0;i<a.nParams;i++) if(a.p[i].abnormal){ if(used++) p+="; "; p+=String(a.p[i].name)+" "+a.p[i].value+" (normal "+a.p[i].normal+")"; }
  for(uint8_t i=0;i<a.nParams&&!used&&i<3;i++){ if(i) p+="; "; p+=String(a.p[i].name)+" "+a.p[i].value; }
  s+=",\"params\":"+js(p.c_str())+",\"ai\":"+js(a.ai)+",\"cause\":"+js(a.cause)+",\"action\":"+js(a.action)+"}";
  append(s);
}

bool flogMaintenance(const String& note, uint32_t alertId, const String& by){
  if(!ready) return false;
  String n=note.substring(0,200), b=by.substring(0,40);
  String s=head("MAINT");
  s+=",\"id\":"+String(alertId)+",\"note\":"+js(n.c_str())+",\"by\":"+js(b.c_str())+"}";
  append(s);
  return true;
}

static bool matches(const String& line, const String& filter){
  if(filter.length()==0||filter=="all") return true;
  bool maint=line.indexOf("\"ev\":\"MAINT\"")>=0;
  if(filter=="maint") return maint;
  if(filter=="alerts") return !maint;
  bool test=line.indexOf("\"test\":true")>=0;
  if(filter=="test") return test;
  if(filter=="real") return !maint&&!test;
  return true;
}

// Two passes over the files: count matches, then stream the newest N
static void eachLine(void (*fn)(const String&, void*), void* ctx){
  const char* files[2]={OLD_FILE,LOG_FILE};
  for(const char* path:files){
    File f=LittleFS.open(path,"r"); if(!f) continue;
    while(f.available()){ String l=f.readStringUntil('\n'); if(l.length()>2) fn(l,ctx); }
    f.close();
  }
}
struct Ctx { const String* filter; uint32_t total, skip, idx; FlogWriteFn write; bool first; };

void flogStreamJson(uint16_t maxEntries, const String& filter, FlogWriteFn write){
  write("[");
  if(ready){
    Ctx c={&filter,0,0,0,write,true};
    eachLine([](const String& l, void* p){ Ctx* c=(Ctx*)p; if(matches(l,*c->filter)) c->total++; },&c);
    c.skip=c.total>maxEntries?c.total-maxEntries:0;
    eachLine([](const String& l, void* p){
      Ctx* c=(Ctx*)p;
      if(!matches(l,*c->filter)) return;
      if(c->idx++<c->skip) return;
      c->write(c->first?l:","+l); c->first=false;
    },&c);
  }
  write("]");
}

void flogStreamCsv(FlogWriteFn write){
  write("seq,event,epoch,boot,uptime_s,alert_id,severity,test,confidence,title,parameters,cause,action,note\r\n");
  if(!ready) return;
  eachLine([](const String& l, void* p){
    FlogWriteFn w=(FlogWriteFn)p;
    // light-weight field extraction (records are written by this module)
    auto get=[&](const char* k)->String{
      String key=String("\"")+k+"\":"; int i=l.indexOf(key); if(i<0) return "";
      i+=key.length();
      if(l[i]=='"'){ String o; for(int j=i+1;j<(int)l.length();j++){ if(l[j]=='\\'&&j+1<(int)l.length()){ o+=l[++j]; continue; } if(l[j]=='"') break; o+=l[j]; } return o; }
      int e=i; while(e<(int)l.length()&&l[e]!=','&&l[e]!='}') e++; return l.substring(i,e);
    };
    auto q=[](String s){ s.replace("\"","\"\""); return "\""+s+"\""; };
    String row=get("seq")+","+get("ev")+","+get("epoch")+","+get("boot")+","+get("up")+","+get("id")+","+get("sev")+","+get("test")+","+get("conf")+","+
               q(get("title"))+","+q(get("params"))+","+q(get("cause"))+","+q(get("action"))+","+q(get("note"))+"\r\n";
    w(row);
  },(void*)write);
}

void flogClear(){
  if(!ready) return;
  LittleFS.remove(LOG_FILE); LittleFS.remove(OLD_FILE); lines=0;
}
uint32_t flogCount(){ return lines; }
uint32_t flogBytes(){
  if(!ready) return 0;
  uint32_t b=0;
  for(const char* p:{LOG_FILE,OLD_FILE}){ File f=LittleFS.open(p,"r"); if(f){ b+=f.size(); f.close(); } }
  return b;
}
