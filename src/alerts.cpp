#include "alerts.h"

Alert    alertHist[ALERT_HIST];
uint8_t  alertCount=0, alertHead=0;
uint32_t alertTotal=0;

const char* sevName(AlertSeverity s){
  static const char* n[4]={"INFO","WATCH","WARNING","CRITICAL"};
  return s<=SEV_CRITICAL?n[s]:"?";
}

static void copyStr(char* dst, size_t n, const char* src){ strncpy(dst,src,n-1); dst[n-1]=0; }

void alertInit(Alert& a, uint16_t key, AlertSeverity sev, const char* title){
  memset(&a,0,sizeof a);
  a.key=key; a.sev=sev; a.active=true;
  copyStr(a.title,sizeof a.title,title);
  const char *c,*act; alertKnowledge(key,c,act);
  copyStr(a.cause,sizeof a.cause,c); copyStr(a.action,sizeof a.action,act);
}

void alertAddParam(Alert& a, const char* name, const String& value, const String& normal, bool abnormal){
  if(a.nParams>=ALERT_MAX_PARAMS) return;
  AlertParam& p=a.p[a.nParams++];
  copyStr(p.name,sizeof p.name,name);
  copyStr(p.value,sizeof p.value,value.c_str());
  copyStr(p.normal,sizeof p.normal,normal.c_str());
  p.abnormal=abnormal;
}

// ---- Knowledge base: probable cause + recommended action per alert key ----
void alertKnowledge(uint16_t k, const char*& c, const char*& a){
  switch(k){
    case AK_AI_BASE+1: c="Rotating-mass imbalance, coupling/shaft misalignment or worn sheave; vibration rises with load.";
                       a="Check motor-to-gear coupling alignment, sheave runout and mounting bolts. Balance or realign.";break;
    case AK_AI_BASE+2: c="Rolling-element bearing wear, poor lubrication or contamination (broadband 1-4 kHz noise).";
                       a="Inspect and lubricate motor/sheave bearings, check for play and heat; plan bearing replacement.";break;
    case AK_AI_BASE+3: c="Brake shoe not fully lifting, guide-shoe or rope friction: extra current, unexplained heat, squeal.";
                       a="Check brake air gap and release, guide shoes/rails lubrication and rope tension. Do not run hot.";break;
    case AK_AI_BASE+4: c="Motor drawing more than rated current: overload, supply problem or winding/drive fault.";
                       a="Verify load vs rating, supply voltage and drive settings; measure winding insulation if repeated.";break;
    case AK_AI_BASE+5: c="Motor hotter than its current explains: blocked ventilation, failed fan or high ambient.";
                       a="Clear vents, check cooling fan and machine-room temperature; reduce duty until cooled.";break;
    case AK_AI_BASE+6: c="Repetitive impacts: loose panel, bracket, fastener or component striking the structure.";
                       a="Inspect and tighten fasteners, covers and brackets around the motor and car/top frame.";break;
    case AK_AI_BASE+7: c="Loud sound with no matching vibration, current or heat change: source is outside the machine.";
                       a="No maintenance action. Verify the surroundings; repeat if it coincides with machine operation.";break;
    case AK_UNKNOWN:   c="Several sensors deviate from the learned healthy pattern in a way no trained fault matches.";
                       a="Inspect the machine and record a labelled sample ('label' command) to train this pattern.";break;
    case AK_TH_VIB:    c="Vibration above the absolute prototype limit.";
                       a="Check mounting, balance and looseness before continuing operation.";break;
    case AK_TH_AIRT:   c="Air temperature near the motor above the prototype limit.";
                       a="Check ventilation, load and machine-room cooling.";break;
    case AK_TH_SOUND:  c="Sustained acoustic level well above the learned baseline, confirmed by another sensor.";
                       a="Listen at the machine; check for rubbing, grinding or loose parts.";break;
    case AK_TH_CURRENT:c="Motor current above the rated limit for a sustained period.";
                       a="Reduce load and check for mechanical binding or supply faults.";break;
    case AK_TH_MOTORT: c="Motor surface temperature above the safe limit.";
                       a="Stop the test rig, let it cool, find the heat source (load, friction, cooling).";break;
    case AK_TH_DEW:    c="Air is close to its dew point: condensation risk on electrics and bearings.";
                       a="Improve ventilation or dehumidify; inspect for corrosion.";break;
    case AK_SF_MPU:    c="MPU6050 offline, frozen or failing its gravity self-check.";
                       a="Check SDA GPIO8 / SCL GPIO9 wiring, 3.3 V supply and rigid mounting. Vibration excluded meanwhile.";break;
    case AK_SF_DHT:    c="DHT22 not answering or returning implausible values.";
                       a="Check data on GPIO5 with 10k pull-up and 3.3 V supply.";break;
    case AK_SF_SND:    c="KY-038 output railed, flat or clipping: the microphone signal is not usable.";
                       a="Set the KY-038 pot so the bias is ~1500-2500 ADC, power it from 3.3 V, check AO on GPIO2.";break;
    case AK_SF_CUR:    c="Current sensor railed, floating or disconnected.";
                       a="Check sensor output -> divider -> GPIO1, common ground, and the 100k pull-down. Run 'czero' with motor off.";break;
    case AK_SF_DS18:   c="DS18B20 not answering, CRC errors or implausible readings.";
                       a="Check data on GPIO17 with 4.7k pull-up to 3.3 V, VDD wired (no parasite power).";break;
    case AK_SF_BARO:   c="BMP280 not answering on I2C or frozen output.";
                       a="Check SDA/SCL (GPIO8/9), SDO to GND (0x76) or 3.3 V (0x77), CSB to 3.3 V.";break;
    case AK_SF_DS18_DECOUPLED: c="Current predicts motor heating but the DS18B20 stays at ambient: probe likely detached.";
                       a="Re-fix the DS18B20 to the motor housing with thermal paste and a clamp.";break;
    case AK_SF_TEMP_DISAGREE: c="One temperature sensor disagrees with the other two (DHT22 / BMP280 / idle DS18B20).";
                       a="Check the flagged sensor; it is excluded from the health index meanwhile.";break;
    case AK_SF_CUR_DISAGREE: c="Vibration and sound show the motor running but the current sensor reads idle.";
                       a="Check current sensor wiring/clamp and zero calibration ('czero' with motor off).";break;
    case AK_LIFETRACE: c="Run fingerprints drift away from the healthy reference: gradual wear trend.";
                       a="Schedule inspection of the drifting quantity before it becomes a fault.";break;
    case AK_PREDICT_BASE+0: c="Motor temperature is rising steadily towards its warning limit (trend over the last minutes).";
                       a="Check load, ventilation and friction now; reduce duty before the limit is reached.";break;
    case AK_PREDICT_BASE+1: c="Motor current is rising steadily towards its warning limit: increasing load or friction.";
                       a="Inspect brake release, guide shoes and lubrication; check the load.";break;
    case AK_PREDICT_BASE+2: c="Vibration is rising steadily towards its warning limit: developing looseness, imbalance or wear.";
                       a="Inspect mounting bolts, couplings and bearings at the next opportunity.";break;
    case AK_ACOUSTIC:  c="The microphone hears a persistent mechanical pattern (impacts, grinding, squeal, gear or rub signature) that is not music, speech or ambient noise.";
                       a="Listen at the machine; inspect bearings, guide shoes, brake and loose covers. Confirm with vibration readings.";break;
    case AK_PREDICT_BASE+3: c="Air temperature near the machine is rising steadily towards its warning limit.";
                       a="Check machine-room ventilation and cooling.";break;
    default:           c="Unknown"; a="Inspect the machine."; break;
  }
}

static Alert* findActive(uint16_t key){
  for(uint8_t i=0;i<alertCount;i++){
    Alert& a=alertHist[(alertHead+ALERT_HIST-1-i)%ALERT_HIST];
    if(a.active&&a.key==key) return &a;
  }
  return nullptr;
}

void alertPrint(const Alert& a, AlertPrintFn out){
  char l[200];
  snprintf(l,sizeof l,"================ ALERT #%lu  [%s] ================",(unsigned long)a.id,sevName(a.sev)); out(l);
  snprintf(l,sizeof l,"Detected      : %s  (t+%lus)",a.title,(unsigned long)a.tStart); out(l);
  if(a.ai[0]){ snprintf(l,sizeof l,"AI prediction : %s",a.ai); out(l); }
  snprintf(l,sizeof l,"Confidence    : %u%%",a.confidence); out(l);
  if(a.xcheck[0]){ snprintf(l,sizeof l,"Cross-check   : %s",a.xcheck); out(l); }
  out("Parameters    :  measured        normal range");
  for(uint8_t i=0;i<a.nParams;i++){
    const AlertParam& p=a.p[i];
    snprintf(l,sizeof l," %s %-18s %-14s %-22s%s",p.abnormal?">>":"  ",p.name,p.value,p.normal,p.abnormal?" ABNORMAL":"");
    out(l);
  }
  snprintf(l,sizeof l,"Possible cause: %s",a.cause); out(l);
  snprintf(l,sizeof l,"Action        : %s",a.action); out(l);
  out("=========================================================");
}

static void (*hook)(const Alert&, AlertEvent)=nullptr;
void alertSetHook(void (*fn)(const Alert&, AlertEvent)){ hook=fn; }

void alertRaise(Alert& a, uint32_t now, AlertPrintFn out){
  Alert* e=findActive(a.key);
  if(e){
    bool escalate=a.sev>e->sev;
    uint32_t id=e->id, t0=e->tStart; AlertSeverity peak=max(a.sev,e->sev);
    *e=a; e->id=id; e->tStart=t0; e->tLast=now/1000UL; e->sev=peak; e->active=true;
    if(escalate){ alertPrint(*e,out); if(hook) hook(*e,AE_ESCALATED); }
    return;
  }
  Alert& n=alertHist[alertHead];
  n=a; n.id=++alertTotal; n.tStart=n.tLast=now/1000UL; n.active=true;
  alertHead=(alertHead+1)%ALERT_HIST; if(alertCount<ALERT_HIST) alertCount++;
  alertPrint(n,out);
  if(hook) hook(n,AE_RAISED);
}

void alertResolveMissing(const uint16_t* keys, uint8_t n, uint32_t now, AlertPrintFn out){
  for(uint8_t i=0;i<alertCount;i++){
    Alert& a=alertHist[i];
    if(!a.active) continue;
    bool still=false;
    for(uint8_t k=0;k<n;k++) if(keys[k]==a.key) still=true;
    if(still) continue;
    a.active=false; a.tLast=now/1000UL;
    char l[160];
    snprintf(l,sizeof l,"ALERT #%lu RESOLVED: %s (active %lus)",(unsigned long)a.id,a.title,(unsigned long)(a.tLast-a.tStart));
    out(l);
    if(hook) hook(a,AE_RESOLVED);
  }
}

const Alert* alertMostSevere(){
  const Alert* best=nullptr;
  for(uint8_t i=0;i<alertCount;i++){
    const Alert& a=alertHist[i];
    if(a.active&&(!best||a.sev>best->sev||(a.sev==best->sev&&a.id>best->id))) best=&a;
  }
  return best;
}

uint8_t alertActiveCount(){
  uint8_t n=0;
  for(uint8_t i=0;i<alertCount;i++) if(alertHist[i].active) n++;
  return n;
}

static String js(const char* s){
  String o="\"";
  for(const char* p=s;*p;p++){ if(*p=='"'||*p=='\\') o+='\\'; o+=((uint8_t)*p<0x20)?' ':*p; }
  return o+"\"";
}

String alertsJson(){
  String j; j.reserve(4096);
  j="{\"total\":"+String(alertTotal)+",\"active\":"+String(alertActiveCount())+",\"alerts\":[";
  for(uint8_t i=0;i<alertCount;i++){
    const Alert& a=alertHist[(alertHead+ALERT_HIST-1-i)%ALERT_HIST];   // newest first
    if(i) j+=",";
    j+="{\"id\":"+String(a.id)+",\"active\":"+String(a.active?"true":"false")+",\"severity\":"+js(sevName(a.sev));
    j+=",\"title\":"+js(a.title)+",\"test\":"+String(a.test?"true":"false")+",\"ai\":"+js(a.ai)+",\"confidence_pct\":"+String(a.confidence);
    j+=",\"xcheck\":"+js(a.xcheck)+",\"t_start_s\":"+String(a.tStart)+",\"t_last_s\":"+String(a.tLast);
    j+=",\"cause\":"+js(a.cause)+",\"action\":"+js(a.action)+",\"params\":[";
    for(uint8_t k=0;k<a.nParams;k++){
      if(k) j+=",";
      j+="{\"name\":"+js(a.p[k].name)+",\"value\":"+js(a.p[k].value)+",\"normal\":"+js(a.p[k].normal)+",\"abnormal\":"+String(a.p[k].abnormal?"true":"false")+"}";
    }
    j+="]}";
  }
  return j+"]}";
}
