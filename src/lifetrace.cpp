#include "lifetrace.h"
#include <math.h>
#include <string.h>

LifeTraceState lt={};
LtPersist ltp={};

static uint32_t dur=0;
static float sumA=0, maxA=0, sumV=0, sumS=0, lastRise=NAN;
static uint32_t nV=0, nS=0;
static bool runNormal=true;

static const char* names[LT_FEAT]={"run duration","mean current","peak current","run vibration","run sound level","motor rise"};
static const float floors[LT_FEAT]={0.5f,0.05f,0.10f,0.005f,1.5f,1.0f};
const float LT_EWMA=0.15f;

const char* ltFeatureName(uint8_t i){ return i<LT_FEAT?names[i]:"?"; }

void ltReset(){ ltp={}; lt.dirty=true; lt.runsToLimit=NAN; lt.worst="-"; }

static void finishRun(){
  float f[LT_FEAT]={(float)dur, sumA/dur, maxA, nV?sumV/nV:NAN, nS?sumS/nS:NAN, lastRise};
  memcpy(lt.last,f,sizeof f);
  ltp.runs++;
  if(!runNormal){ lt.dirty=true; return; }     // anomalous runs are reported, never learned
  if(ltp.refRuns<LT_REF_RUNS){
    // Welford accumulation of the frozen reference
    ltp.refRuns++;
    for(uint8_t i=0;i<LT_FEAT;i++){
      if(!isfinite(f[i])) continue;
      ltp.refN[i]++;
      float d=f[i]-ltp.refMean[i];
      ltp.refMean[i]+=d/ltp.refN[i];
      ltp.refM2[i]+=d*(f[i]-ltp.refMean[i]);
    }
    lt.dirty=true; return;
  }
  float worstD=0; uint8_t worstI=0;
  for(uint8_t i=0;i<LT_FEAT;i++){
    if(!isfinite(f[i])||ltp.refN[i]<5){ lt.lastZ[i]=0; continue; }
    float sd=sqrtf(ltp.refM2[i]/(ltp.refN[i]-1)); if(sd<floors[i]) sd=floors[i];
    lt.lastZ[i]=(f[i]-ltp.refMean[i])/sd;
    ltp.drift[i]+=LT_EWMA*(lt.lastZ[i]-ltp.drift[i]);
    // Duration depends on the trip requested, so it is reported but not scored
    if(i>0&&fabsf(ltp.drift[i])>worstD){ worstD=fabsf(ltp.drift[i]); worstI=i; }
  }
  float deg=fminf(100.0f,worstD/4.0f*100.0f);   // drift of 4 sd sustained = 100 %
  ltp.trendPerRun+=0.1f*((deg-ltp.degradation)-ltp.trendPerRun);
  ltp.degradation=deg;
  lt.worst=worstD>0.5f?names[worstI]:"-";
  lt.runsToLimit=(ltp.trendPerRun>0.05f)?(100.0f-deg)/ltp.trendPerRun:NAN;
  lt.dirty=true;
}

void ltUpdate(bool active, bool running, float amps, float vib, bool vibOk,
              float sndDb, bool sndOk, float riseC, bool riseOk, bool normal){
  lt.active=active;
  if(!active){ lt.inRun=false; return; }
  if(running){
    if(!lt.inRun){ lt.inRun=true; dur=0; sumA=maxA=sumV=sumS=0; nV=nS=0; runNormal=true; lastRise=NAN; }
    dur++; sumA+=amps; if(amps>maxA) maxA=amps;
    if(vibOk){ sumV+=vib; nV++; }
    if(sndOk){ sumS+=sndDb; nS++; }
    if(riseOk) lastRise=riseC;
    if(!normal) runNormal=false;
  }else if(lt.inRun){
    lt.inRun=false;
    if(dur>=3) finishRun();
  }
}
