#include "dsp.h"
#include <math.h>
#include <string.h>

static float    twCos[DSP_MAX_N/2], twSin[DSP_MAX_N/2];
static uint16_t twN=0;
static float    hann[DSP_MAX_N];
static uint16_t hannN=0;

static void buildTwiddles(uint16_t n){
  for(uint16_t i=0;i<n/2;i++){
    float a=-2.0f*(float)M_PI*i/n;
    twCos[i]=cosf(a); twSin[i]=sinf(a);
  }
  twN=n;
}

void fftComplex(float* re, float* im, uint16_t n){
  if(n<2||n>DSP_MAX_N||(n&(n-1))) return;
  if(twN!=n) buildTwiddles(n);
  // Bit-reversal permutation
  for(uint16_t i=1,j=0;i<n;i++){
    uint16_t bit=n>>1;
    for(;j&bit;bit>>=1) j^=bit;
    j|=bit;
    if(i<j){ float t=re[i]; re[i]=re[j]; re[j]=t; t=im[i]; im[i]=im[j]; im[j]=t; }
  }
  // Butterflies
  for(uint16_t len=2;len<=n;len<<=1){
    uint16_t half=len>>1, step=n/len;
    for(uint16_t i=0;i<n;i+=len){
      for(uint16_t k=0;k<half;k++){
        float wr=twCos[k*step], wi=twSin[k*step];
        uint16_t a=i+k, b=a+half;
        float xr=re[b]*wr-im[b]*wi, xi=re[b]*wi+im[b]*wr;
        re[b]=re[a]-xr; im[b]=im[a]-xi;
        re[a]+=xr;      im[a]+=xi;
      }
    }
  }
}

const float* hannWindow(uint16_t n){
  if(n>DSP_MAX_N) n=DSP_MAX_N;
  if(hannN!=n){
    for(uint16_t i=0;i<n;i++) hann[i]=0.5f-0.5f*cosf(2.0f*(float)M_PI*i/(n-1));
    hannN=n;
  }
  return hann;
}

float medianOf(const float* v, uint8_t n){
  if(!n) return NAN;
  float s[64]; if(n>64) n=64;
  memcpy(s,v,n*sizeof(float));
  for(uint8_t i=1;i<n;i++){ float x=s[i]; int8_t j=i-1; while(j>=0&&s[j]>x){ s[j+1]=s[j]; j--; } s[j+1]=x; }
  return (n&1)?s[n/2]:0.5f*(s[n/2-1]+s[n/2]);
}
