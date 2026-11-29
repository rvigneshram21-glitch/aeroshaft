#include "sound_classifier.h"
#include "sound_analyzer.h"
#include "sound_model.h"

SoundClsState scls={};

// Must match tools/train_sound_model.py and tools/sound_dsp.py
const float   GATE_ACT_DB = 4.0f;
const uint8_t GATE_ONSETS = 2;
const uint8_t VOTE_N = 6, VOTE_K = 4, MECH_EXIT = 1;
const float   CONF_MIN = 0.60f, UNCERTAIN_P = 0.55f;

static uint8_t hCat[VOTE_N]; static float hProb[VOTE_N]; static uint8_t hN=0, hHead=0;
static uint8_t lastCat=SCAT_NORMAL;

const char* sclsName(uint8_t c){
  static const char* n[SCAT_N]={"NORMAL ELEVATOR","MECHANICAL","MUSIC","SPEECH","ENVIRONMENT","IMPACT","UNCERTAIN"};
  return c<SCAT_N?n[c]:"?";
}

static void mlp(const float* x, float* out){
  float z[SND_N_FEATURES], h[SND_N_HIDDEN];
  for(uint8_t i=0;i<SND_N_FEATURES;i++) z[i]=(x[i]-SND_FEAT_MEAN[i])/SND_FEAT_STD[i];
  for(uint8_t j=0;j<SND_N_HIDDEN;j++){
    float s=SND_B1[j];
    for(uint8_t i=0;i<SND_N_FEATURES;i++) s+=SND_W1[j][i]*z[i];
    h[j]=s>0?s:0;
  }
  float mx=-1e30f;
  for(uint8_t c=0;c<SND_N_CLASSES;c++){
    float s=SND_B2[c];
    for(uint8_t j=0;j<SND_N_HIDDEN;j++) s+=SND_W2[c][j]*h[j];
    out[c]=s; if(s>mx) mx=s;
  }
  float sum=0;
  for(uint8_t c=0;c<SND_N_CLASSES;c++){ out[c]=expf(out[c]-mx); sum+=out[c]; }
  for(uint8_t c=0;c<SND_N_CLASSES;c++) out[c]/=sum;
}

void sclsStep(bool legacyAnomalous){
  uint32_t t0=micros();
  scls.active=snd.trust>=50&&(snd.actDb>=GATE_ACT_DB||snd.framesTransient>=GATE_ONSETS||legacyAnomalous);
  for(uint8_t c=0;c<6;c++) scls.probs[c]=0;
  if(!scls.active){ scls.rawCat=SCAT_NORMAL; scls.rawProb=1.0f; scls.probs[SCAT_NORMAL]=1.0f; }
  else if(!snd.cfValid){
    // Not enough clean frames: only impacts this second (claps, taps, knocks)
    scls.rawCat=snd.framesTransient?SCAT_IMPACT:SCAT_NORMAL; scls.rawProb=0.9f; scls.probs[scls.rawCat]=0.9f;
  }else{
    mlp(snd.cf,scls.probs);
    uint8_t b=0; for(uint8_t c=1;c<6;c++) if(scls.probs[c]>scls.probs[b]) b=c;
    scls.rawCat=b; scls.rawProb=scls.probs[b];
    if(scls.rawProb<UNCERTAIN_P) scls.rawCat=SCAT_UNCERTAIN;
  }
  // Temporal vote over the last VOTE_N windows
  hCat[hHead]=scls.rawCat; hProb[hHead]=scls.rawProb; hHead=(hHead+1)%VOTE_N; if(hN<VOTE_N) hN++;
  uint8_t cnt[SCAT_N]={0}; float ps[SCAT_N]={0}; uint8_t mechVotes=0;
  for(uint8_t i=0;i<hN;i++){ cnt[hCat[i]]++; ps[hCat[i]]+=hProb[i]; if(hCat[i]==SCAT_MECH&&hProb[i]>=CONF_MIN) mechVotes++; }
  uint8_t mode=0; for(uint8_t c=1;c<SCAT_N;c++) if(cnt[c]>cnt[mode]) mode=c;
  if(!scls.active&&scls.rawCat==SCAT_NORMAL&&cnt[SCAT_NORMAL]>=2) scls.cat=SCAT_NORMAL;   // quiet again
  else if(cnt[mode]>=VOTE_K&&ps[mode]/cnt[mode]>=CONF_MIN) scls.cat=mode;
  else scls.cat=scls.active?SCAT_UNCERTAIN:SCAT_NORMAL;
  scls.conf=(uint8_t)lroundf(100.0f*(cnt[scls.cat]?ps[scls.cat]/cnt[scls.cat]:scls.rawProb)*min(1.0f,cnt[scls.cat]/(float)VOTE_K));
  // Hysteresis: enter at 4 of 6 confident mechanical windows, leave at <= 1 of 6
  scls.mechVotes=mechVotes;
  if(!scls.mechConfirmed&&mechVotes>=VOTE_K) scls.mechConfirmed=true;
  else if(scls.mechConfirmed&&mechVotes<=MECH_EXIT) scls.mechConfirmed=false;
  // Statistics
  scls.secs[scls.cat]++;
  if(scls.cat!=lastCat){ scls.events[scls.cat]++; lastCat=scls.cat; }
  if(scls.active) scls.activeSecs++;
  if(legacyAnomalous){ scls.legacyFlagged++; if(!scls.mechConfirmed) scls.legacySuppressed++; }
  if(scls.mechConfirmed) scls.mechConfirmedSecs++;
  scls.inferUs=micros()-t0;
}

void sclsNoteCorroboration(bool corroborated){
  if(!scls.mechConfirmed) return;
  if(corroborated) scls.mechCorroboratedSecs++; else scls.mechUncorroboratedSecs++;
}

bool sclsExternal(){ return scls.cat==SCAT_MUSIC||scls.cat==SCAT_SPEECH||scls.cat==SCAT_ENV||scls.cat==SCAT_IMPACT; }
bool sclsMechanical(){ return scls.mechConfirmed; }   // held by hysteresis, so it does not flicker
const char* sclsModelInfo(){ return SND_MODEL_INFO; }
