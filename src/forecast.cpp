#include "forecast.h"
#include <math.h>

Forecast fc[FC_N];

static float    buf[FC_N][FC_WINDOW];
static uint16_t head[FC_N], cnt[FC_N];

// Minimum slope (unit per minute) that counts as a trend, per signal
static const float minSlope[FC_N]={0.05f, 0.01f, 0.0005f, 0.05f};

void fcInit(){
  static const char* names[FC_N]={"Motor temperature","Motor current","Vibration RMS","Air temperature"};
  static const char* units[FC_N]={"C","A","g","C"};
  for(uint8_t i=0;i<FC_N;i++){ fc[i]={}; fc[i].name=names[i]; fc[i].unit=units[i]; fc[i].etaMin=NAN; head[i]=cnt[i]=0; }
}

void fcReset(uint8_t id){
  if(id>=FC_N) return;
  head[id]=cnt[id]=0; fc[id].valid=false; fc[id].etaMin=NAN; fc[id].n=0;
}

void fcPush(uint8_t id, float v, bool ok, float limit){
  if(id>=FC_N) return;
  Forecast &f=fc[id];
  f.limit=limit;
  buf[id][head[id]]=ok?v:NAN;
  head[id]=(head[id]+1)%FC_WINDOW; if(cnt[id]<FC_WINDOW) cnt[id]++;
  // Least squares y = a + b*t over valid points (t in minutes, newest = 0)
  double sx=0, sy=0, sxx=0, sxy=0, syy=0; uint16_t n=0;
  for(uint16_t k=0;k<cnt[id];k++){
    float y=buf[id][(head[id]+FC_WINDOW-1-k)%FC_WINDOW];
    if(!isfinite(y)) continue;
    double t=-(double)k/60.0;
    sx+=t; sy+=y; sxx+=t*t; sxy+=t*y; syy+=(double)y*y; n++;
  }
  f.n=n;
  if(n<FC_MIN_PTS||!ok){ f.valid=false; f.etaMin=NAN; if(ok) f.value=v; return; }
  double den=n*sxx-sx*sx;
  if(fabs(den)<1e-12){ f.valid=false; return; }
  double b=(n*sxy-sx*sy)/den, a=(sy-b*sx)/n;
  double ssTot=syy-sy*sy/n, ssRes=0;
  for(uint16_t k=0;k<cnt[id];k++){
    float y=buf[id][(head[id]+FC_WINDOW-1-k)%FC_WINDOW];
    if(!isfinite(y)) continue;
    double e=y-(a+b*(-(double)k/60.0)); ssRes+=e*e;
  }
  f.r2=(ssTot>1e-12)?(float)fmax(0.0,1.0-ssRes/ssTot):0;
  f.slopePerMin=(float)b;
  f.value=(float)a;                                  // fitted value now (t = 0), less noisy than v
  bool rising=b>minSlope[id];
  f.valid=rising&&f.r2>=0.5f&&isfinite(limit);
  f.etaMin=(f.valid&&f.value<limit)?(float)((limit-f.value)/b):(f.valid&&f.value>=limit?0.0f:NAN);
}
