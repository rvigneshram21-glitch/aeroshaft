#include "sound_analyzer.h"
#include "dsp.h"
#include "adc_stream.h"

SoundState snd={};

static uint16_t frameBuf[SND_N];
static uint16_t frameN=0;
static float    re[SND_N], im[SND_N];
static float    welch[SND_N/2];
static uint8_t  welchFrames=0;

const uint8_t MAXF=48;                     // frames per second is ~31 (DMA) or 4 (fallback)
static float   fRms[MAXF], fCrest[MAXF], fBias[MAXF], fP2p[MAXF];
static float   fBand[SND_BANDS][MAXF], fTot[MAXF], fHF[MAXF], fLF[MAXF];   // per clean frame
static uint8_t nClean=0, nAll=0, nTrans=0, nClip=0;
static float   ebg=-1;                     // background frame energy (clean frames only)
static uint8_t tailHold=0;
static float   prevSub=1e30f;             // energy of the previous 8 ms sub-block

// Per-window accumulators for the sound classifier (mirrored in tools/sound_dsp.py)
static float    fCent[MAXF], fPeak[MAXF], fLvl[MAXF];   // per clean frame: centroid Hz, peak Hz, level dB
static float    prevP[SND_N/2];
static bool     prevPValid=false;          // previous frame was clean -> spectral flux is defined
static float    fluxSum=0; static uint8_t fluxN=0;
static uint32_t subIdx=0;                  // global 8 ms sub-block counter (onset timing)
static uint32_t onsetT[32]; static uint8_t onsetN=0;
static float    bgLevel=NAN;               // adaptive background level (dB), fast down / slow up

static Baseline bl[SND_CTX][SND_FEAT];
static uint8_t  persistBits=0, impulseBits=0;
static uint16_t railedS=0, flatS=0, satS=0;

// Transient (tap / knock) rejection tuning
const float TR_ENERGY_JUMP = 8.0f;   // frame energy vs background
const float TR_CREST       = 4.0f;   // peak/RMS: impulsive if above
const float TR_MIN_ENERGY  = 400.0f; // counts^2 (~20 counts RMS): below this nothing is an impact
const int16_t SPIKE_COUNTS = 40;     // isolated 1-sample ADC glitch threshold
const uint8_t TR_TAIL      = 1;      // frames dropped after an impulse (ring-down)
const uint16_t SUB_N       = 64;     // 8 ms sub-blocks for impact timing
const float BAND_SD_FLOOR  = 1.5f;   // dB

static const uint8_t bandLo[SND_BANDS]={2,8,16,32,64};    // FFT bins (31.25 Hz)
static const uint8_t bandHi[SND_BANDS]={7,15,31,63,127};

static float dbOf(float p){ return 10.0f*log10f(p+1e-3f); }

static void processFrame(){
  // Remove isolated single-sample ADC glitches. The threshold adapts to the
  // frame's own sample-to-sample activity, so real high-frequency sound
  // (grinding noise, a 2 kHz squeal) is never mistaken for a glitch.
  uint32_t dsum=0;
  for(uint16_t i=1;i<SND_N;i++) dsum+=abs((int)frameBuf[i]-(int)frameBuf[i-1]);
  int spikeT=max<int>(SPIKE_COUNTS,(int)(6*dsum/(SND_N-1)));
  for(uint16_t i=1;i+1<SND_N;i++){
    int a=frameBuf[i-1], b=frameBuf[i], c=frameBuf[i+1];
    if(abs(b-a)>spikeT&&abs(b-c)>spikeT&&abs(a-c)<spikeT/2&&((b>a)==(b>c))) frameBuf[i]=(a+c)/2;
  }
  uint16_t mn=4095, mx=0; uint32_t sum=0;
  for(uint16_t i=0;i<SND_N;i++){ uint16_t v=frameBuf[i]; sum+=v; if(v<mn) mn=v; if(v>mx) mx=v; }
  float mean=(float)sum/SND_N;
  const float* w=hannWindow(SND_N);
  float ss=0, pk=0;
  for(uint16_t i=0;i<SND_N;i++){
    float x=frameBuf[i]-mean;
    ss+=x*x; float ax=fabsf(x); if(ax>pk) pk=ax;
    re[i]=x*w[i]; im[i]=0;
  }
  float var=ss/SND_N;                       // time-domain energy: independent of where
  float rms=sqrtf(var);                     // an impact falls inside the window
  float crest=rms>0.5f?pk/rms:0;
  if(nAll<MAXF){ fBias[nAll]=mean; fP2p[nAll]=(float)(mx-mn); }
  if(nAll<255) nAll++;
  snd.framesTotal++;

  // Impact detection on 8 ms sub-blocks: an impact is a sharp RISE of energy
  // (x4 over the previous sub-block and x8 over the noise floor). Each rise is
  // counted, so repeated knocks are counted individually; a sustained sound
  // rises only once.
  uint8_t onsets=0; float minSub=1e30f;
  for(uint8_t j=0;j<SND_N/SUB_N;j++){
    float es=0;
    for(uint16_t i=j*SUB_N;i<(j+1)*SUB_N;i++){ float x=frameBuf[i]-mean; es+=x*x; }
    es/=SUB_N;
    if(es<minSub) minSub=es;
    if(ebg>0&&es>TR_MIN_ENERGY&&es>TR_ENERGY_JUMP*ebg&&es>4.0f*prevSub){ onsets++; if(onsetN<32) onsetT[onsetN++]=subIdx; }
    prevSub=es; subIdx++;
  }
  bool clipped=(mn<=8||mx>=4087);
  if(clipped&&nClip<255) nClip++;
  if(onsets){ nTrans=min(255,nTrans+onsets); snd.transientsTotal+=onsets; }
  // Frame excluded from the spectrum if it holds an impact, clips, or is impulsive
  bool impulsive=clipped||onsets||(ebg>0&&var>TR_MIN_ENERGY&&var>TR_ENERGY_JUMP*ebg&&crest>TR_CREST);
  if(impulsive){ tailHold=TR_TAIL; prevPValid=false; return; }
  if(tailHold){ tailHold--; prevPValid=false; return; }

  // Clean frame: spectrum, background energy, Welch accumulator, band powers
  fftComplex(re,im,SND_N);
  static float wss=0;
  if(wss==0){ for(uint16_t i=0;i<SND_N;i++) wss+=w[i]*w[i]; }
  const float norm=2.0f/(SND_N*wss);       // one-sided power, sum(P) ~ mean square
  for(uint16_t k=1;k<SND_N/2;k++){
    float p=(re[k]*re[k]+im[k]*im[k])*norm;
    welch[k]+=p; re[k]=p;
  }
  welchFrames++;
  // Noise-floor tracker: fast down, slow up, so quiet gaps between knocks
  // reset it quickly while a sustained loud sound only raises it slowly
  if(ebg<0) ebg=minSub; else ebg+=(minSub<ebg?0.2f:0.01f)*(minSub-ebg);
  if(ebg<1.0f) ebg=1.0f;
  if(nClean<MAXF){
    float tot=0;
    for(uint8_t b=0;b<SND_BANDS;b++){
      float s=0;
      for(uint8_t k=bandLo[b];k<=bandHi[b];k++) s+=re[k];
      fBand[b][nClean]=s; tot+=s;
    }
    fTot[nClean]=tot;
    fHF[nClean]=fBand[3][nClean]+fBand[4][nClean];
    fLF[nClean]=fBand[0][nClean]+fBand[1][nClean];
    fRms[nClean]=rms; fCrest[nClean]=crest;
    // Classifier: per-frame centroid, dominant bin, level and spectral flux
    float cen=0, num=0, den=0; uint8_t pk=3;
    for(uint16_t k=2;k<SND_N/2;k++){
      cen+=k*re[k];
      if(k>=3&&re[k]>re[pk]) pk=k;
      if(prevPValid){ num+=fabsf(re[k]-prevP[k]); den+=re[k]+prevP[k]; }
    }
    fCent[nClean]=tot>0?cen/tot*31.25f:0;
    fPeak[nClean]=pk*31.25f;
    fLvl[nClean]=dbOf(tot);
    if(prevPValid&&den>0){ fluxSum+=num/den; fluxN++; }
    nClean++;
  }
  for(uint16_t k=2;k<SND_N/2;k++) prevP[k]=re[k];
  prevPValid=true;
}

void soundPushSample(uint16_t raw){
  frameBuf[frameN++]=raw;
  if(frameN>=SND_N){ processFrame(); frameN=0; }
}

void soundDiscontinuity(){ frameN=0; prevSub=1e30f; prevPValid=false; }

static float stdOf(const float* v, uint8_t n){
  if(n<2) return 0;
  float m=0; for(uint8_t i=0;i<n;i++) m+=v[i]; m/=n;
  float s=0; for(uint8_t i=0;i<n;i++) s+=(v[i]-m)*(v[i]-m);
  return sqrtf(s/(n-1));
}

// Classifier features from the Welch spectrum P (k = 0..127) and the frame stats
static void classifierFeatures(const float* P){
  static const uint8_t lo[8]={2,4,8,16,32,48,64,96}, hi[8]={3,7,15,31,47,63,95,127};
  float tot=0; for(uint16_t k=2;k<SND_N/2;k++) tot+=P[k];
  float totDb=dbOf(tot);
  for(uint8_t b=0;b<8;b++){ float s=0; for(uint8_t k=lo[b];k<=hi[b];k++) s+=P[k]; snd.cf[1+b]=dbOf(s)-totDb; }
  snd.cf[9]=snd.centroidHz/1000.0f;
  float acc=0; uint8_t rk=2;
  for(uint16_t k=2;k<SND_N/2;k++){ acc+=P[k]; if(acc>=0.85f*tot){ rk=k; break; } }
  snd.cf[10]=rk*31.25f/1000.0f;
  snd.cf[11]=snd.flatness;
  snd.cf[12]=clampf(snd.tonalDb,0,40);
  uint8_t k0=3; for(uint8_t k=3;k<=32;k++) if(P[k]>P[k0]) k0=k;
  float h=0;
  for(uint8_t m=1;m<=6&&m*k0+1<SND_N/2;m++){ uint16_t c=m*k0; h+=P[c-1]+P[c]+P[c+1]; }
  snd.cf[13]=tot>0?clampf(h/tot,0,1):0;
}

static void finishClassifierFeatures(){
  snd.cfValid=nClean>=4&&welchFrames>0;
  float lvl=snd.valid?snd.levelDb:NAN;
  if(isfinite(lvl)){
    if(!isfinite(bgLevel)) bgLevel=lvl;
    else bgLevel+=(lvl<bgLevel?0.3f:0.002f)*(lvl-bgLevel);
  }
  snd.bgDb=bgLevel;
  snd.actDb=(isfinite(lvl)&&isfinite(bgLevel))?lvl-bgLevel:0;
  snd.cf[0]=clampf(snd.actDb,-5,40);
  if(!snd.cfValid) for(uint8_t i=1;i<=13;i++) snd.cf[i]=0;
  snd.cf[14]=fluxN?fluxSum/fluxN:0;
  snd.cf[15]=stdOf(fLvl,nClean);
  snd.cf[16]=stdOf(fCent,nClean)/1000.0f;
  snd.cf[17]=stdOf(fPeak,nClean)/1000.0f;
  snd.cf[18]=clampf(nTrans,0,30);
  float cv=1.0f;
  if(onsetN>=4){
    float iv[31]; uint8_t n=0;
    for(uint8_t i=1;i<onsetN;i++) iv[n++]=(float)(onsetT[i]-onsetT[i-1]);
    float m=0; for(uint8_t i=0;i<n;i++) m+=iv[i]; m/=n;
    cv=m>0?clampf(stdOf(iv,n)/m,0,3):1.0f;
  }
  snd.cf[19]=cv;
  snd.cf[20]=snd.valid?clampf(snd.crest,0,10):0;
  snd.cf[21]=nAll?(float)nClean/nAll:0;
  snd.cfOnsets=onsetN;
  fluxSum=0; fluxN=0; onsetN=0;
}

static void spectralFeatures(){
  // Levels: median over clean frames (robust to the odd contaminated frame)
  for(uint8_t b=0;b<SND_BANDS;b++) snd.bandDb[b]=dbOf(medianOf(fBand[b],nClean));
  snd.levelDb=dbOf(medianOf(fTot,nClean));
  snd.hfDb=dbOf(medianOf(fHF,nClean));
  snd.lfDb=dbOf(medianOf(fLF,nClean));
  // Shape: Welch-averaged spectrum
  float P[SND_N/2];
  for(uint16_t k=0;k<SND_N/2;k++) P[k]=welch[k]/welchFrames;
  float tot=0, cen=0, lnSum=0;
  uint8_t pkK=3; uint16_t cnt=0;
  for(uint16_t k=2;k<SND_N/2;k++){
    tot+=P[k]; cen+=k*P[k]; lnSum+=logf(P[k]+1e-6f); cnt++;
    if(k>=3&&P[k]>P[pkK]) pkK=k;
  }
  snd.centroidHz=(tot>0)?cen/tot*(float)ADC_PER_CH_HZ/SND_N:0;
  float am=tot/cnt;
  snd.flatness=(am>0)?clampf(expf(lnSum/cnt)/am,0,1):0;
  snd.peakHz=pkK*(float)ADC_PER_CH_HZ/SND_N;
  // Median of the spectrum = noise floor for prominence (sample of every 2nd bin)
  float tmp[62]; uint8_t m=0;
  for(uint16_t k=3;k<SND_N/2&&m<62;k+=2) tmp[m++]=P[k];
  float med=medianOf(tmp,m);
  snd.tonalDb=dbOf(P[pkK])-dbOf(med);
  for(uint8_t i=0;i<SND_SPEC_BARS;i++){
    float s=0;
    for(uint8_t j=0;j<4;j++){ uint16_t k=i*4+j; if(k>=2) s+=P[k]; }
    snd.specDb[i]=dbOf(s);
  }
  classifierFeatures(P);
}

static float featValue(uint8_t f){
  if(f<SND_BANDS) return snd.bandDb[f];
  if(f==SND_BANDS) return snd.levelDb;
  if(f==SND_BANDS+1) return snd.hfDb;
  if(f==SND_BANDS+2) return snd.lfDb;
  if(f==SND_BANDS+3) return snd.flatness;
  if(f==SND_BANDS+4) return snd.tonalDb;
  return snd.impulseAvg;
}

void soundFinishSecond(uint8_t opState){
  if(opState>=SND_CTX) opState=0;
  snd.framesClean=nClean; snd.framesTransient=nTrans; snd.framesClipped=nClip;
  uint8_t nb=nAll<MAXF?nAll:MAXF;
  if(nb){ snd.bias=medianOf(fBias,nb); snd.p2p=medianOf(fP2p,nb); }
  snd.valid=nClean>0&&welchFrames>0;
  if(snd.valid){
    snd.rms=medianOf(fRms,nClean);
    snd.crest=medianOf(fCrest,nClean);
    spectralFeatures();
  }
  finishClassifierFeatures();
  snd.impulseRate=nTrans;
  snd.impulseAvg+=0.3f*(nTrans-snd.impulseAvg);
  impulseBits=(impulseBits<<1)|(nTrans?1:0);

  // ---- Sensor self-check (same rules as v2.1, now per second) ----
  bool railed=nb&&(snd.bias<60.0f||snd.bias>4035.0f);
  railedS=railed?min(railedS+1,1000):0;
  flatS=(nb&&!railed&&snd.p2p<=2)?min(flatS+1,1000):0;
  satS=(nb&&nClip*2>nb)?min(satS+1,1000):0;       // most frames clipping, not a single tap
  snd.railed=railedS>=2; snd.flat=flatS>=10; snd.saturated=satS>=5;
  if(!nb)               { snd.trust=0;   snd.fault="NO SAMPLES"; }
  else if(snd.railed)   { snd.trust=10;  snd.fault="OUTPUT RAILED"; }
  else if(snd.flat)     { snd.trust=20;  snd.fault="FLAT SIGNAL"; }
  else if(snd.saturated){ snd.trust=35;  snd.fault="CLIPPING"; }
  else                  { snd.trust=100; snd.fault="OK"; }

  // ---- Compare with the baseline of this operating state ----
  Baseline* b=bl[opState];
  snd.baselineReady=b[SND_BANDS].ready;
  snd.baselineN=b[SND_BANDS].n;
  bool above=false;
  if(snd.valid&&snd.trust>=50&&snd.baselineReady){
    for(uint8_t i=0;i<SND_BANDS;i++) snd.zBand[i]=baselineZ(b[i],snd.bandDb[i],BAND_SD_FLOOR);
    snd.zLevel=baselineZ(b[SND_BANDS],snd.levelDb,BAND_SD_FLOOR);
    snd.zHF=baselineZ(b[SND_BANDS+1],snd.hfDb,BAND_SD_FLOOR);
    snd.zLF=baselineZ(b[SND_BANDS+2],snd.lfDb,BAND_SD_FLOOR);
    snd.flatDelta=snd.flatness-b[SND_BANDS+3].mean;
    snd.tonalDelta=snd.tonalDb-b[SND_BANDS+4].mean;
    // A new pure tone (squeal) counts even if it adds little total energy
    snd.score=max(max(snd.zLevel,snd.zHF),max(snd.zLF,snd.tonalDelta/3.0f));
    above=snd.score>SND_Z_ANOM;
  }else if(!snd.valid){
    // Only impulses this second: hold the previous z-scores (no fresh clean data)
  }else{
    for(uint8_t i=0;i<SND_BANDS;i++) snd.zBand[i]=0;
    snd.zLevel=snd.zHF=snd.zLF=snd.score=0;
    snd.flatDelta=snd.tonalDelta=0;
  }
  persistBits=(persistBits<<1)|(above?1:0);
  snd.persist=__builtin_popcount(persistBits&0x1F);
  // Rattle = impulse rate clearly above the rate learned as normal. A steady
  // background of electrical bursts (display SPI, Wi-Fi) is part of "normal".
  Baseline &bi=b[SND_BANDS+5];
  snd.impulseDelta=bi.ready?snd.impulseAvg-bi.mean:0;
  float impSd=baselineSd(bi,0.5f);
  bool rattle=bi.ready&&snd.trust>=50&&__builtin_popcount(impulseBits&0x1F)>=4&&
              snd.impulseDelta>=max(1.5f,3.0f*impSd);
  snd.anomalous=(snd.persist>=3)||rattle;

  // ---- Sound class (DSP rules; the AI model makes the final call) ----
  if(snd.trust<50)                 snd.cls=SC_SENSOR;
  else if(rattle)                  snd.cls=SC_RATTLE;
  else if(!snd.baselineReady)      snd.cls=SC_LEARNING;
  else if(!snd.anomalous)          snd.cls=nTrans?SC_IMPULSE_REJECTED:(opState?SC_NORMAL_RUN:SC_QUIET);
  else if(snd.tonalDelta>=8.0f&&snd.peakHz>=1000.0f)                     snd.cls=SC_SQUEAL;
  else if(snd.zHF>=SND_Z_ANOM&&snd.zHF>=snd.zLF&&snd.flatness>=0.45f)   snd.cls=SC_GRINDING;   // broadband HF
  else if(snd.zLF>=SND_Z_ANOM&&snd.zLF>=snd.zHF+1.0f)                   snd.cls=SC_HUM;
  else                             snd.cls=SC_AMBIENT;

  for(uint16_t k=0;k<SND_N/2;k++) welch[k]=0;
  welchFrames=0; nClean=nAll=nTrans=nClip=0;
}

void soundLearn(uint8_t opState){
  if(snd.trust<50) return;
  Baseline* b=bl[opState<SND_CTX?opState:0];
  baselineLearn(b[SND_BANDS+5],snd.impulseAvg);          // learnable even without clean frames
  if(!snd.valid) return;
  for(uint8_t f=0;f<SND_FEAT-1;f++) baselineLearn(b[f],featValue(f));
}

void soundResetBaselines(){
  for(uint8_t s=0;s<SND_CTX;s++) for(uint8_t f=0;f<SND_FEAT;f++) bl[s][f]={0,0,0,false};
}

Baseline* soundBaselines(size_t &bytes){ bytes=sizeof(bl); return &bl[0][0]; }

float soundBaselineMean(uint8_t s, uint8_t f){ return bl[s<SND_CTX?s:0][f].mean; }
float soundBaselineSd(uint8_t s, uint8_t f){ return baselineSd(bl[s<SND_CTX?s:0][f],BAND_SD_FLOOR); }

const char* soundClassName(SoundClass c){
  static const char* n[SC_COUNT]={"LEARNING","QUIET","NORMAL RUN","IMPULSE REJECTED","GRINDING",
                                   "SQUEAL/FRICTION","LOW HUM","RATTLE/KNOCK","AMBIENT NOISE","SENSOR FAULT"};
  return c<SC_COUNT?n[c]:"?";
}
