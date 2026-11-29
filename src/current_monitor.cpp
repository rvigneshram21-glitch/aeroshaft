#include "current_monitor.h"
#include "adc_stream.h"
#include "analytics_common.h"
#include "driver/gpio.h"

CurrentState cur={};

const uint32_t WIN_SAMPLES      = ADC_PER_CH_HZ/4;    // 250 ms
const uint32_t BLK_SAMPLES      = ADC_PER_CH_HZ/50;   // 20 ms blocks: starting-current resolution
const uint32_t DRIVE_SETTLE_MS  = 2000;   // bridge off this long before a zero is accepted
const uint32_t START_CAPTURE_MS = 1500;   // starting current = largest block in this time (or the ramp)
const float    VCC_TOL          = 0.03f;  // 1 % resistors x2 + ADC calibration
const float    PROBE_RPU_K      = 45.0f;  // ESP32-S3 internal pull-up, typical (datasheet)

static int      pin=-1;
static double   wSum=0, wSum2=0;
static uint32_t wN=0, bSum=0, bN=0;
static float    wBlkMax=-1, wBlkMin=1e9f;            // raw 20 ms block means in this window
static volatile bool winReady=false;
static double   rSum=0, rSum2=0; static uint32_t rN=0;   // finished window copy
static float    rBlkMax=0, rBlkMin=0;

static bool  zeroCal=false, zeroSaved=false, levelLow=false;
static float zcSum=0, zcSd=0, zcMin=0, zcMax=0; static uint8_t zcWins=0;
static float secPeak=0, secMax=0, secMin=1e9f, secSum=0, secSum2=0; static uint8_t secN=0;
static uint8_t noisyWins=0, lostWins=0, noCurWins=0;

static bool     driveActive=false, driveRamping=false, startPending=false;
static uint32_t driveIdleSinceMs=0;
static bool     capturing=false, capByDrive=false; static uint32_t capStartMs=0; static float capPeak=0, runEma=NAN; static uint8_t runWins=0;

static uint8_t  probeStep=0; static bool probeRequested=false; static uint32_t lastProbeMs=0; static float probeV0=NAN;
static char     hintBuf[72]="";
static char     evBuf[160]; static bool evPending=false;

static void event(const char* fmt, ...){
  va_list ap; va_start(ap,fmt); vsnprintf(evBuf,sizeof evBuf,fmt,ap); va_end(ap);
  evPending=true;
}
bool currentTakeEvent(char* buf, size_t n){
  if(!evPending) return false;
  evPending=false; snprintf(buf,n,"%s",evBuf); return true;
}

static float dividerRatio(uint8_t w){
  if(w==CUR_WIRE_DIRECT) return 1.0f;            // pull-down alone does not divide
  float bot=CUR_R_BOT_K*CUR_R_PD_K/(CUR_R_BOT_K+CUR_R_PD_K);
  return bot/(CUR_R_TOP_K+bot);                  // 10k / (20k||100k) = 0.625
}
static float vccFor(float zeroMv, float k){ return 2.0f*zeroMv/k/1000.0f; }
static bool  vccInSpec(float v){ return v>CUR_VCC_MIN_V*(1-VCC_TOL)&&v<CUR_VCC_MAX_V*(1+VCC_TOL); }

// Ratiometric gain: S_pin = S_nom * (VCC/VCC_nom) * k  and  V_zero,pin = k * VCC/2
// -> S_pin = S_nom * 2 * V_zero,pin / VCC_nom  (k and VCC cancel)
static void setZero(float z){
  cur.zeroMv=z;
  cur.sensMvPerA=CUR_SENS_MV_PER_A*2.0f*z/(CUR_SENS_AT_VCC_V*1000.0f);
  cur.vccV=vccFor(z,cur.divRatio);
}

static bool driveIdle(uint32_t now){ return !driveActive&&now-driveIdleSinceMs>=DRIVE_SETTLE_MS; }

void currentBegin(int adcPin, float storedZeroMv, uint8_t wiring){
  pin=adcPin;
  cur.wiring=wiring==CUR_WIRE_DIRECT?CUR_WIRE_DIRECT:CUR_WIRE_DIVIDER;
  cur.divRatio=dividerRatio(cur.wiring);
  cur.fault="CALIBRATING"; cur.hint=hintBuf; cur.trust=0;
  cur.probeMv=NAN; cur.probeRsrcK=NAN; cur.startPeakA=NAN; cur.runA=NAN; cur.inrushX=NAN;
  cur.zeroMv=cur.sensMvPerA=cur.vccV=NAN; cur.ampsAvg=0;
  // A stored zero is only a starting point: the bridge is off at boot, so the
  // zero is measured again within a few seconds and replaces it.
  if(isfinite(storedZeroMv)&&vccInSpec(vccFor(storedZeroMv,cur.divRatio))){ setZero(storedZeroMv); cur.noiseA=0.02f; }
  currentStartZeroCal();
}

void currentStartZeroCal(){
  zeroCal=true; zcSum=0; zcSd=0; zcWins=0;
}

void currentSetWiring(uint8_t w){
  cur.wiring=w==CUR_WIRE_DIRECT?CUR_WIRE_DIRECT:CUR_WIRE_DIVIDER;
  cur.divRatio=dividerRatio(cur.wiring);
  cur.fitted=false; cur.zeroMv=cur.sensMvPerA=cur.vccV=NAN;
  currentStartZeroCal();
}

void currentStartProbe(){ probeRequested=true; }

bool currentTakeZeroSaved(float &mv){
  if(!zeroSaved) return false;
  zeroSaved=false; mv=cur.zeroMv; return true;
}

void currentSetDrive(bool active, bool ramping){
  uint32_t now=millis();
  if(active&&!driveActive) startPending=true;
  if(!active&&driveActive) driveIdleSinceMs=now;
  driveActive=active; driveRamping=ramping;
}

void currentPushSample(uint16_t raw){
  if(winReady) return;                       // previous window not consumed yet
  wSum+=raw; wSum2+=(double)raw*raw; wN++;
  bSum+=raw;
  if(++bN>=BLK_SAMPLES){
    float m=(float)bSum/bN;
    if(m>wBlkMax) wBlkMax=m;
    if(m<wBlkMin) wBlkMin=m;
    bSum=0; bN=0;
  }
  if(wN>=WIN_SAMPLES){
    rSum=wSum; rSum2=wSum2; rN=wN; rBlkMax=wBlkMax; rBlkMin=wBlkMin;
    wSum=wSum2=0; wN=0; wBlkMax=-1; wBlkMin=1e9f;
    winReady=true;
  }
}

// Why the pin does not carry a usable zero level (shown on TFT, dashboard and console)
static void diagnoseLevel(float meanMv, bool railed, bool noisy){
  float vCfg=vccFor(meanMv,cur.divRatio), vDiv=vccFor(meanMv,dividerRatio(CUR_WIRE_DIVIDER));
  if(railed&&meanMv>1000)
    snprintf(hintBuf,sizeof hintBuf,"ADC full scale: OUT without divider, or short to 3V3");
  else if(noisy)
    snprintf(hintBuf,sizeof hintBuf,"GPIO1 floating: check OUT wire and common GND");
  else if(meanMv<400){
    const float r=cur.probeRsrcK;
    if(isnan(r))          snprintf(hintBuf,sizeof hintBuf,"No ACS712 output (%.0f mV) - probing GPIO1",meanMv);
    else if(r>300)        snprintf(hintBuf,sizeof hintBuf,"GPIO1 open: nothing wired (no divider, no sensor)");
    else if(r>50)         snprintf(hintBuf,sizeof hintBuf,"Only pull-down on GPIO1: ACS712 OUT not connected");
    else                  snprintf(hintBuf,sizeof hintBuf,"Divider OK but OUT ~0 V: no 5 V on ACS712 VCC/GND");
  }
  else if(cur.wiring==CUR_WIRE_DIVIDER&&vccInSpec(vccFor(meanMv,1.0f)))
    snprintf(hintBuf,sizeof hintBuf,"%.0f mV = OUT wired direct, no divider: cwire direct",meanMv);
  else if(cur.wiring==CUR_WIRE_DIRECT&&vccInSpec(vDiv))
    snprintf(hintBuf,sizeof hintBuf,"%.0f mV = divider fitted: type cwire divider",meanMv);
  else if(vCfg>2.9f&&vCfg<3.7f)
    snprintf(hintBuf,sizeof hintBuf,"Zero %.0f mV = ACS712 on 3.3 V: needs 4.5-5.5 V",meanMv);
  else
    snprintf(hintBuf,sizeof hintBuf,"Zero %.0f mV = VCC %.2f V: needs 4.5-5.5 V",meanMv,vCfg);
}

static void probeWindow(float meanMv, bool railedHigh){
  if(probeStep==1){ probeStep=2; return; }    // pull-up just switched on: settling
  if(probeStep==2){                           // measured with the pull-up
    gpio_pullup_dis((gpio_num_t)pin);
    cur.probeMv=meanMv;
    float d=3300.0f-meanMv;
    cur.probeRsrcK=(railedHigh||d<50)?INFINITY:PROBE_RPU_K*(meanMv-probeV0)/d;
    if(cur.probeRsrcK<0) cur.probeRsrcK=0;
    event("Current pin probe: GPIO1 %.0f mV, with pull-up %.0f mV -> source ~%.0f kOhm",probeV0,meanMv,cur.probeRsrcK);
    probeStep=3; return;
  }
  probeStep=0;                                // pull-up released: settling window
}

static void evaluateWindow(uint32_t now){
  double mRaw=rSum/rN;
  double vRaw=rSum2/rN-mRaw*mRaw; if(vRaw<0) vRaw=0;
  float meanMv=adcRawToMv((float)mRaw);
  float slope=(adcRawToMv((float)mRaw+50)-adcRawToMv((float)mRaw-50))/100.0f;   // mV per count here
  float sdMv=(float)sqrt(vRaw)*slope;
  bool railed=mRaw<50||mRaw>4045;
  if(probeStep){ probeWindow(meanMv,mRaw>4045); return; }   // pull-up windows are not sensor data
  cur.rawMeanMv=meanMv; cur.rawSdMv=sdMv; cur.rawCounts=(float)mRaw;

  bool noisy=sdMv>150.0f;                    // floating pin / broken ground
  noisyWins=noisy?min(noisyWins+1,200):0;

  if(zeroCal){
    // 2 s of quiet, steady signal whose level implies VCC 4.5-5.5 V, with the L298N bridge off
    bool levelOk=!railed&&!noisy&&vccInSpec(vccFor(meanMv,cur.divRatio));
    if(levelOk&&driveIdle(now)){
      if(!zcWins){ zcMin=zcMax=meanMv; }
      zcSum+=meanMv; zcSd+=sdMv; zcWins++;
      zcMin=min(zcMin,meanMv); zcMax=max(zcMax,meanMv);
      if(zcMax-zcMin>10.0f){ zcSum=zcSd=0; zcWins=0; }   // still settling (coast-down, plugging in)
      else if(zcWins>=8){
        float z=zcSum/zcWins, prev=cur.zeroMv;
        setZero(z);
        cur.noiseA=(zcSd/zcWins)/cur.sensMvPerA;
        zeroCal=false; cur.fitted=true; zeroSaved=true; lostWins=0; hintBuf[0]=0;
        if(isfinite(prev)&&fabsf(z-prev)>=1.0f)
          event("Current zero %.0f mV (VCC %.2f V, %.1f mV/A at GPIO1), %+.0f mV = %+.3f A vs previous zero",
                z,cur.vccV,cur.sensMvPerA,z-prev,(z-prev)/cur.sensMvPerA);
        else
          event("Current zero %.0f mV (VCC %.2f V, %.1f mV/A at GPIO1), noise %.3f A",z,cur.vccV,cur.sensMvPerA,cur.noiseA);
      }
    }else{ zcSum=0; zcSd=0; zcWins=0; }
    levelLow=!levelOk&&meanMv<400;
    if(!levelOk) diagnoseLevel(meanMv,railed,noisy); else hintBuf[0]=0;
    if(zeroCal){
      cur.online=false; cur.amps=0; cur.ampsAvg=0; cur.ampsDc=0; cur.running=false; cur.trust=0;
      cur.fault=railed?(meanMv>1000?"NOT FITTED (RAILED)":"NO OUTPUT"):noisy?"NOT FITTED (FLOATING)":
                !levelOk?(cur.fitted?"ZERO OUT OF SPEC":meanMv<400?"NO OUTPUT":"NOT FITTED"):
                driveIdle(now)?"ZERO CALIBRATION":"ZERO: WAITING FOR MOTOR OFF";
      return;
    }
  }

  float s=cur.sensMvPerA;
  float dcA=(meanMv-cur.zeroMv)/s;
  // The ACS712 cannot output a level beyond its +-range: such a window is a wiring
  // or supply fault, never a current (an unplugged sensor would otherwise read -20 A).
  bool satHigh=railed&&mRaw>4045&&cur.wiring==CUR_WIRE_DIRECT&&dcA>0;   // direct wiring clips at ~3.1 V
  bool outOfRange=!satHigh&&(railed||fabsf(dcA)>CUR_RANGE_A*1.05f);
  lostWins=outOfRange?min(lostWins+1,200):0;
  if(outOfRange){
    cur.online=lostWins<8; cur.trust=0; cur.fault="OUT OF RANGE";
    if(lostWins==8){
      event("Current sensor signal lost: GPIO1 %.0f mV = %+.1f A, outside the ACS712 +-%.0f A range",meanMv,dcA,CUR_RANGE_A);
      cur.fitted=false; cur.online=false; cur.amps=cur.ampsAvg=cur.ampsDc=0; cur.running=false;
      currentStartZeroCal(); lastProbeMs=0;
    }
    return;
  }
  float acA=sdMv/s;
  float rms2=dcA*dcA+acA*acA-cur.noiseA*cur.noiseA;
  cur.amps=rms2>0?sqrtf(rms2):0;
  cur.ampsDc=dcA;
  emaUpdate(cur.ampsAvg,cur.amps,0.12f);     // ~2 s at 4 windows/s
  float blkA=max(fabsf(adcRawToMv(rBlkMax)-cur.zeroMv),fabsf(adcRawToMv(rBlkMin)-cur.zeroMv))/s;
  if(blkA>secPeak) secPeak=blkA;
  if(cur.amps>secMax) secMax=cur.amps;
  if(cur.amps<secMin) secMin=cur.amps;
  secSum+=cur.amps; secSum2+=cur.amps*cur.amps; secN++;

  // Motor commanded on (ramp finished) but the sensor sees nothing: the sensor is
  // not in the motor circuit, or the motor circuit is open.
  noCurWins=(driveActive&&!driveRamping&&cur.amps<0.03f)?min(noCurWins+1,200):0;

  if(satHigh)            { cur.online=true;  cur.trust=60;  cur.fault="ADC SATURATED"; }
  else if(noisyWins>=8)  { cur.online=true;  cur.trust=40;  cur.fault="NOISY / FLOATING"; }
  else if(noCurWins>=12) { cur.online=true;  cur.trust=40;  cur.fault="MOTOR ON, NO CURRENT"; }
  else                   { cur.online=true;  cur.trust=100; cur.fault="OK"; }

  bool was=cur.running;
  if(!cur.running&&cur.ampsAvg>CUR_RUN_ON_A) cur.running=true;
  else if(cur.running&&cur.ampsAvg<CUR_RUN_OFF_A) cur.running=false;
  if(cur.running&&!was){ cur.runStartMs=millis(); cur.runCount++; }

  // Starting vs running current. Start = L298N enabled or, for a motor powered some
  // other way, the first 20 ms block above the running threshold.
  bool extStart=!driveActive&&!capturing&&!cur.running&&blkA>CUR_RUN_ON_A;
  if(startPending||extStart){
    capByDrive=startPending; startPending=false;
    capturing=true; capStartMs=now; capPeak=0; runEma=NAN; runWins=0;
  }
  if(capturing){
    uint32_t age=now-capStartMs;
    if(age<=START_CAPTURE_MS||(driveActive&&driveRamping)) capPeak=max(capPeak,blkA);
    else if(age>START_CAPTURE_MS+1000&&cur.running){          // ramp done, 1 s to settle
      emaUpdate(runEma,cur.amps,0.25f);
      if(++runWins>=8){
        cur.startPeakA=capPeak; cur.runA=runEma; cur.inrushX=runEma>0.02f?capPeak/runEma:NAN;
        capturing=false;
        event("Motor start: starting current %.2f A (20 ms peak), running %.2f A, ratio %.1f",capPeak,runEma,cur.inrushX);
      }
    }
    if(age>(capByDrive?500u:START_CAPTURE_MS)&&!driveActive&&!cur.running){   // stopped before it settled
      capturing=false;
      if(capByDrive&&capPeak>CUR_RUN_ON_A){ cur.startPeakA=capPeak; cur.inrushX=NAN;
        event("Motor start: starting current %.2f A, stopped before steady running",capPeak); }
    }
  }
}

void currentService(uint32_t now){
  if(winReady){ evaluateWindow(now); winReady=false; }
  // Not fitted: every 15 s (or on request) test what drives GPIO1 by switching the
  // internal pull-up on for one window. A sensor through the divider barely moves;
  // an open pin rises to 3.3 V.
  if(pin>=0&&!cur.fitted&&zeroCal&&!probeStep&&cur.rawCounts>0&&(probeRequested||(levelLow&&now-lastProbeMs>15000))){
    probeRequested=false; lastProbeMs=now;
    probeV0=cur.rawMeanMv;
    gpio_pullup_en((gpio_num_t)pin);
    probeStep=1;
  }
  if(probeRequested&&cur.fitted){ probeRequested=false; event("Current pin probe skipped: sensor is fitted (the pull-up would bias the reading)"); }
}

void currentFinishSecond(){
  if(secN){
    cur.peakA=secPeak;
    float m=secSum/secN, v=secSum2/secN-m*m; if(v<0) v=0;
    cur.rippleCv=m>0.1f?sqrtf(v)/m:0;
    cur.lastSecMax=secMax; cur.lastSecMin=secMin;
  }
  secPeak=0; secMax=0; secMin=1e9f; secSum=secSum2=0; secN=0;
}
