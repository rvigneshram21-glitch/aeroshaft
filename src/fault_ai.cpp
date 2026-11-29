#include "fault_ai.h"
#include <math.h>

AiState ai={};

static uint8_t histC[AI_HISTORY];
static float   histP[AI_HISTORY];
static uint8_t histN=0, histHead=0;

// Feature indices (same order as tools/train_model.py FEATURES)
enum { F_VIB_Z, F_VIB_PHYS, F_VIB_CREST, F_SND_LVL, F_SND_HF, F_SND_LF, F_SND_FLAT, F_SND_TONAL,
       F_SND_IMP, F_CUR_Z, F_CUR_LOAD, F_CUR_RIP, F_TH_RISE, F_TH_RESID, F_T_SLOPE, F_RUNNING };

const char* aiClassName(uint8_t c){ return c<AI_N_CLASSES?AI_CLASS_NAMES[c]:"UNCLASSIFIED ANOMALY"; }

static void mlp(const float* x, float* out){
  float z[AI_N_FEATURES], h[AI_N_HIDDEN];
  for(uint8_t i=0;i<AI_N_FEATURES;i++) z[i]=(x[i]-AI_FEAT_MEAN[i])/AI_FEAT_STD[i];
  for(uint8_t j=0;j<AI_N_HIDDEN;j++){
    float s=AI_B1[j];
    for(uint8_t i=0;i<AI_N_FEATURES;i++) s+=AI_W1[j][i]*z[i];
    h[j]=s>0?s:0;
  }
  float mx=-1e30f;
  for(uint8_t c=0;c<AI_N_CLASSES;c++){
    float s=AI_B2[c];
    for(uint8_t j=0;j<AI_N_HIDDEN;j++) s+=AI_W2[c][j]*h[j];
    out[c]=s; if(s>mx) mx=s;
  }
  float sum=0;
  for(uint8_t c=0;c<AI_N_CLASSES;c++){ out[c]=expf(out[c]-mx); sum+=out[c]; }
  for(uint8_t c=0;c<AI_N_CLASSES;c++) out[c]/=sum;
}

// Independent physical evidence per modality (not learned, so it can veto the model)
static uint8_t evidenceOf(const float* f){
  uint8_t e=0;
  if(f[F_VIB_Z]>3.0f||f[F_VIB_PHYS]>3.0f||f[F_VIB_CREST]>5.0f) e|=EV_VIB;
  if(f[F_SND_LVL]>3.0f||f[F_SND_HF]>3.0f||f[F_SND_LF]>3.0f||f[F_SND_IMP]>1.5f) e|=EV_SND;
  if(f[F_CUR_Z]>3.0f||f[F_CUR_LOAD]>1.1f||f[F_CUR_RIP]>0.3f) e|=EV_CUR;
  if(f[F_TH_RESID]>6.0f||f[F_TH_RISE]>40.0f||f[F_T_SLOPE]>2.0f) e|=EV_THERM;
  return e;
}

// Which modalities must agree before a class counts as confirmed
uint8_t aiRequiredEvidence(uint8_t c){
  switch(c){
    case AI_IMBALANCE:  return EV_VIB;              // + any second modality
    case AI_BEARING:    return EV_SND;              // + any second modality
    case AI_FRICTION:   return EV_CUR;              // + thermal or acoustic
    case AI_ELECTRICAL: return EV_CUR|EV_THERM;
    case AI_OVERHEAT:   return EV_THERM;            // motor + ambient probes both used
    case AI_RATTLE:     return EV_SND|EV_VIB;
    case AI_EXTERNAL:   return EV_SND;
    default:            return 0;
  }
}

static bool corroborated(uint8_t c, uint8_t ev, uint8_t cnt){
  uint8_t req=aiRequiredEvidence(c);
  if((ev&req)!=req) return false;
  switch(c){
    case AI_OVERHEAT:
    case AI_EXTERNAL: return true;                  // single modality by definition
    case AI_FRICTION: return (ev&(EV_THERM|EV_SND))!=0;
    default:          return cnt>=2;
  }
}

const char* aiEvidenceText(uint8_t m, char* buf, size_t n){
  snprintf(buf,n,"%s%s%s%s",m&EV_VIB?"VIB ":"",m&EV_SND?"SND ":"",m&EV_CUR?"CUR ":"",m&EV_THERM?"THERM ":"");
  size_t l=strlen(buf); if(l) buf[l-1]=0; else snprintf(buf,n,"none");
  return buf;
}

void aiStep(const float* feat, float trustFactor){
  uint32_t t0=micros();
  memcpy(ai.feat,feat,sizeof ai.feat);
  mlp(feat,ai.probs);
  uint8_t best=0;
  for(uint8_t c=1;c<AI_N_CLASSES;c++) if(ai.probs[c]>ai.probs[best]) best=c;
  ai.rawClass=best; ai.rawProb=ai.probs[best];

  // Novelty: largest deviation from healthy statistics, in healthy standard deviations
  float nov=0;
  for(uint8_t i=0;i<AI_N_FEATURES;i++){
    float d=fabsf(feat[i]-AI_NORMAL_MEAN[i])/AI_NORMAL_STD[i];
    if(d>nov) nov=d;
  }
  ai.novelty=nov;

  // Temporal voting over the last AI_HISTORY seconds
  histC[histHead]=best; histP[histHead]=ai.rawProb;
  histHead=(histHead+1)%AI_HISTORY; if(histN<AI_HISTORY) histN++;
  uint8_t cnt[AI_N_CLASSES]={0}; float psum[AI_N_CLASSES]={0};
  for(uint8_t i=0;i<histN;i++){ cnt[histC[i]]++; psum[histC[i]]+=histP[i]; }
  uint8_t mode=0;
  for(uint8_t c=1;c<AI_N_CLASSES;c++) if(cnt[c]>cnt[mode]) mode=c;
  if(cnt[mode]>=AI_VOTE_MIN&&psum[mode]/cnt[mode]>=0.55f){ ai.stableClass=mode; }
  ai.agree=cnt[ai.stableClass];
  ai.stableProb=ai.agree?psum[ai.stableClass]/ai.agree:0;

  ai.evidence=evidenceOf(feat);
  ai.evidenceCount=__builtin_popcount(ai.evidence);
  ai.corroborated=(ai.stableClass==AI_NORMAL)||corroborated(ai.stableClass,ai.evidence,ai.evidenceCount);
  // Unknown anomaly: model says normal but the pattern is far outside healthy data
  // and at least two modalities show physical evidence
  ai.unknown=(ai.stableClass==AI_NORMAL&&nov>8.0f&&ai.evidenceCount>=2);

  float conf=ai.stableProb*(0.6f+0.4f*ai.agree/(float)AI_HISTORY)*trustFactor;
  if(!ai.corroborated) conf*=0.6f;
  ai.confidence=(uint8_t)lroundf(fminf(fmaxf(conf,0),1)*100.0f);
  ai.inferUs=micros()-t0; ai.inferences++;
}
