#pragma once
// Shared statistics helpers used by every analytics module.
#include <Arduino.h>
#include <math.h>

const uint16_t BASELINE_WARMUP_S = 60;
const float    BASELINE_ALPHA    = 1.0f/300.0f;

// Exponentially weighted mean/variance of "normal" behaviour
struct Baseline { float mean, var; uint16_t n; bool ready; };

inline float clampf(float x, float lo, float hi){ return x<lo?lo:(x>hi?hi:x); }

inline void emaUpdate(float &s, float x, float a){
  if(!isfinite(x)) return;
  s=isfinite(s)?s+a*(x-s):x;
}

inline void baselineLearn(Baseline &b, float x, uint16_t warmup=BASELINE_WARMUP_S, float alpha=BASELINE_ALPHA){
  if(!isfinite(x)) return;
  float a=(b.n<warmup)?1.0f/(b.n+1):alpha;
  float d=x-b.mean;
  b.mean+=a*d;
  b.var=(1.0f-a)*(b.var+a*d*d);
  if(b.n<65535) b.n++;
  if(b.n>=warmup) b.ready=true;
}
inline float baselineZ(const Baseline &b, float x, float stdFloor){
  if(!b.ready||!isfinite(x)) return 0;
  float sd=sqrtf(b.var); if(sd<stdFloor) sd=stdFloor;
  return (x-b.mean)/sd;
}
inline float baselineSd(const Baseline &b, float stdFloor){
  float sd=sqrtf(b.var); return sd<stdFloor?stdFloor:sd;
}

// Two-parameter recursive least squares  y ~ t0 + t1*x  with forgetting.
// Used by the physics models (load-normalised vibration, I^2 thermal model).
struct Rls2 {
  float t0, t1, p00, p01, p11, residVar;
  uint32_t n;
  float xMin, xMax;
};
inline void rlsReset(Rls2 &r, float t0=0){
  r.t0=t0; r.t1=0; r.p00=100; r.p01=0; r.p11=100; r.residVar=0; r.n=0; r.xMin=INFINITY; r.xMax=-INFINITY;
}
inline float rlsPredict(const Rls2 &r, float x){ return r.t0+r.t1*x; }
inline void rlsUpdate(Rls2 &r, float x, float y, float lambda=0.999f){
  if(!isfinite(x)||!isfinite(y)) return;
  float e=y-rlsPredict(r,x);
  // k = P*phi / (lambda + phi'*P*phi),  phi=[1,x]
  float pp0=r.p00+r.p01*x, pp1=r.p01+r.p11*x;
  float den=lambda+pp0+pp1*x;
  float k0=pp0/den, k1=pp1/den;
  r.t0+=k0*e; r.t1+=k1*e;
  float n00=(r.p00-k0*pp0)/lambda, n01=(r.p01-k0*pp1)/lambda, n11=(r.p11-k1*pp1)/lambda;
  r.p00=n00; r.p01=n01; r.p11=n11;
  // Guard against covariance wind-up when x never changes
  if(r.p00>1e4f) r.p00=1e4f;
  if(r.p11>1e4f) r.p11=1e4f;
  float a=(r.n<100)?1.0f/(r.n+1):0.01f;
  r.residVar+=a*(e*e-r.residVar);
  if(r.n<0xFFFFFFFFu) r.n++;
  if(x<r.xMin) r.xMin=x;
  if(x>r.xMax) r.xMax=x;
}
