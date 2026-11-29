#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <XPT2046_Touchscreen.h>
#include <DHT.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>
#include <Preferences.h>
#include <stdarg.h>
#include <math.h>
#include "dashboard_html.h"   // INDEX_HTML - generated from aeroshaft_dashboard.html
#include "analytics_common.h"
#include "adc_stream.h"
#include "sound_analyzer.h"
#include "current_monitor.h"
#include "ds18b20_sensor.h"
#include "bmp280_sensor.h"
#include "physics_model.h"
#include "lifetrace.h"
#include "fault_ai.h"
#include "alerts.h"
#include "motor_control.h"
#include "forecast.h"
#include "fault_log.h"
#include "sound_classifier.h"

// =========================================================
//  KONE AeroShaft AI  ·  ESP32-S3 Firmware v3.0
//  TFT: ILI9341 320x240 + XPT2046 touch · BOOT button
//  Sensors: MPU6050 + BMP280 (I2C) · DHT22 (GPIO5) · DS18B20 (GPIO17)
//           KY-038 (ADC1 GPIO2) · current sensor (ADC1 GPIO1), both via ADC DMA
//  Analytics: FFT acoustic analysis · CM-SSD sensor self-diagnostics ·
//             PAE-AD physics models · LifeTrace · on-device MLP classifier
//  Debug:   USB Serial + BLE UART terminal (Nordic UART)
//
//  Libraries: Adafruit GFX, Adafruit ILI9341, XPT2046_Touchscreen,
//             DHT sensor library (+ Adafruit Unified Sensor)
//             DS18B20 / BMP280 / FFT / AI are implemented in this project.
//  Board "ESP32S3 Dev Module", partition "Huge APP (3MB No OTA/1MB SPIFFS)"
// =========================================================
#define FW_VERSION "3.3"

// ---------- TFT pin map (unchanged) ----------
#define TFT_CS    10
#define TFT_DC    14
#define TFT_RST   15
#define TFT_BL     6
#define TFT_SCK   12
#define TFT_MOSI  11
#define TFT_MISO  13
#define TFT_SPI_HZ 27000000UL   // 40 MHz is unreliable over jumper wires

// ---------- XPT2046 resistive touch ----------
// Shared-bus wiring: T_CLK->GPIO12  T_DIN->GPIO11  T_DO->GPIO13  T_CS->GPIO16
// If touch reads are erratic, disconnect the display's SDO(MISO) pin: on many
// ILI9341 boards it never releases MISO and corrupts the touch controller reads.
#define TOUCH_CS          16
#define TOUCH_IRQ         -1  // T_IRQ GPIO (e.g. 18) or -1 to poll over SPI only
#define TOUCH_SHARED_SPI   1  // 0 = touch on its own SPI bus (pins below)
#define TOUCH_SCK         39
#define TOUCH_MOSI        40
#define TOUCH_MISO        41

// ---------- Sensor pin map ----------
#define I2C_SDA        8
#define I2C_SCL        9
#define KY038_AO       2   // ADC1_CH1 - safe to use while Wi-Fi is on
#define DHT_PIN        5   // DHT22 data (10k pull-up to 3.3 V)
#define DHT_TYPE   DHT22
#define CUR_ADC_PIN    1   // ADC1_CH0 - current sensor output through divider (100k pull-down)
#define DS18B20_PIN   17   // 1-Wire, 4.7k pull-up to 3.3 V
#define RELAY_PIN      4   // Permanently disabled

// ---------- BOOT button (GPIO0 on ESP32-S3 dev boards) ----------
#define BOOT_BTN_PIN   0

// ---------- Wi-Fi AP ----------
const char* AP_SSID = "KONE-AeroShaft-AP";
const char* AP_PASS = "12345678";

// ---------- BLE UART debug terminal (Nordic UART Service) ----------
#define BLE_NAME         "KONE-AeroShaft-BT"
#define NUS_SERVICE_UUID "6E400001-B5A3-F393-E0A9-E50E24DCCA9E"
#define NUS_RX_UUID      "6E400002-B5A3-F393-E0A9-E50E24DCCA9E"  // phone -> ESP32
#define NUS_TX_UUID      "6E400003-B5A3-F393-E0A9-E50E24DCCA9E"  // ESP32 -> phone

// ---------- Prototype thresholds (tune after calibration) ----------
const float VIB_WATCH_G  = 0.20f;
const float VIB_WARN_G   = 0.35f;
const float TEMP_WATCH_C = 45.0f;
const float TEMP_WARN_C  = 55.0f;
const float HUMID_WATCH_PCT  = 85.0f;
const float DEW_MARGIN_C     = 2.0f;   // T - dew point below this = condensation risk
const float TEMP_SLOPE_WATCH = 2.0f;   // degC per minute
const float Z_ANOM           = 3.0f;   // baseline z-score treated as anomalous

const float MOTOR_T_WATCH_C  = 55.0f;  // DS18B20 on the motor housing
const float MOTOR_T_WARN_C   = 70.0f;
const float MOTOR_T_CRIT_C   = 85.0f;
const float CUR_WATCH_X      = 0.90f;  // x CUR_RATED_A
const float CUR_WARN_X       = 1.10f;
const float CUR_CRIT_X       = 1.40f;
const float THERM_RESID_WATCH= 6.0f;   // degC of heat the current does not explain
const float TEMP_DISAGREE_C  = 5.0f;   // DHT22 vs BMP280 after learned offset

const uint32_t DHT_PERIOD_MS  = 2500;  // DHT22 needs >= 2 s between conversions
const float    DHT_MAX_STEP_C = 3.0f;  // bigger jump between two reads = glitch
const uint32_t NVS_SAVE_MS    = 600000UL;   // learned models -> flash every 10 min

// =========================================================
//  Hardware objects
// =========================================================
SPIClass displaySpi(FSPI);
Adafruit_ILI9341 tft(&displaySpi, TFT_DC, TFT_CS, TFT_RST);
#if !TOUCH_SHARED_SPI
SPIClass touchSpi(HSPI);
#endif
XPT2046_Touchscreen ts(TOUCH_CS);   // IRQ is polled here, not via the library ISR
DHT dht(DHT_PIN, DHT_TYPE);
WebServer server(80);

// =========================================================
//  Colour palette  (RGB565, matches the web dashboard)
// =========================================================
const uint16_t C_BG      = 0x0083;  // #07111F
const uint16_t C_PANEL   = 0x0928;  // #0E2540
const uint16_t C_BORDER  = 0x2AF7;  // #295CB8
const uint16_t C_BLUE    = 0x1C7D;  // #1B8FE8
const uint16_t C_WHITE   = 0xFFFF;
const uint16_t C_MUTED   = 0x9DBA;  // #9BB6D0
const uint16_t C_CYAN    = 0x363D;  // #35C5E8
const uint16_t C_GREEN   = 0x2631;  // #27C58A
const uint16_t C_AMBER   = 0xF5C9;  // #F1B84B
const uint16_t C_RED     = 0xFB4F;  // #FF6B7A
const uint16_t C_PURPLE  = 0xA45F;  // #A78BFA
const uint16_t C_DARK    = 0x08E5;  // #0B1C2E
const uint16_t C_GRID    = 0x19CB;  // #1A3B5C

#define DEG "\xF8"   // degree glyph in the GFX CP437 font (needs tft.cp437(true))

// =========================================================
//  Debug log  ->  USB Serial + BLE terminal
// =========================================================
enum DbgLevel : uint8_t { DBG_INFO, DBG_WARN, DBG_ERR, DBG_DATA };

BLEServer*         bleServer = nullptr;
BLECharacteristic* bleTx     = nullptr;
volatile bool bleConnected=false, bleConnectEvent=false, bleDisconnectEvent=false;
uint32_t bleAdvertiseAt=0;

const uint16_t BLE_TXQ_SIZE=4096;
char     bleTxq[BLE_TXQ_SIZE];
uint16_t bleTxHead=0, bleTxTail=0;
uint32_t lastBleTxMs=0, bleDropped=0;

char rxCmd[96]; volatile bool rxCmdReady=false;

bool     streamOn=true;
uint32_t streamPeriodMs=2000, lastStreamMs=0;

struct ErrEntry { uint32_t t; char lvl; char msg[80]; };
const uint8_t ERR_N=12;
ErrEntry errLog[ERR_N];
uint8_t  errHead=0, errCount=0;
uint32_t errTotal=0;

void bleQueue(const char* s, size_t n){
  if(!bleConnected) return;
  size_t used=(bleTxHead+BLE_TXQ_SIZE-bleTxTail)%BLE_TXQ_SIZE;
  if(n>=BLE_TXQ_SIZE-1-used){ bleDropped++; return; }   // keep whole lines only
  for(size_t i=0;i<n;i++){ bleTxq[bleTxHead]=s[i]; bleTxHead=(bleTxHead+1)%BLE_TXQ_SIZE; }
}

void logMsg(DbgLevel lv, const char* fmt, ...){
  char msg[200];
  va_list ap; va_start(ap,fmt); vsnprintf(msg,sizeof msg,fmt,ap); va_end(ap);
  char line[232];
  if(lv==DBG_DATA) snprintf(line,sizeof line,"%s\r\n",msg);
  else snprintf(line,sizeof line,"[%6lus] %c: %s\r\n",(unsigned long)(millis()/1000UL),"IWE"[lv],msg);
  Serial.print(line);
  bleQueue(line,strlen(line));
  if(lv==DBG_WARN||lv==DBG_ERR){
    ErrEntry &e=errLog[errHead];
    e.t=millis()/1000UL; e.lvl="IWE"[lv];
    strncpy(e.msg,msg,sizeof e.msg-1); e.msg[sizeof e.msg-1]=0;
    errHead=(errHead+1)%ERR_N;
    if(errCount<ERR_N) errCount++;
    errTotal++;
  }
}

const char* lastErrorText(){
  return errCount?errLog[(errHead+ERR_N-1)%ERR_N].msg:"";
}

// =========================================================
//  Sensor state
// =========================================================
// --- MPU6050 ---
uint8_t  mpuAddress=0, mpuWhoAmI=0;
bool     mpuOnline=false, mpuFrozen=false, gravityPrimed=false;
float    axG=0, ayG=0, azG=1.0f;
float    gravityEstG=1.0f;           // slow EMA of |a|: removes 1 g + sensor offset
float    gravitySum=0, gravityMeanG=1.0f;
uint16_t gravityN=0;
float    vibrationRmsG=0, vibrationSqSum=0;
uint16_t vibrationSamples=0;
int16_t  lastRaw[3]={0,0,0};
uint16_t mpuSameCount=0;
uint8_t  mpuReadFailures=0;
uint32_t mpuLastSuccessMs=0;

// --- DHT22 ---
bool     dhtOnline=false;
float    temperatureC=NAN, humidityPct=NAN, dewPointC=NAN, dhtPendingT=NAN;
uint8_t  dhtFailStreak=0;
uint32_t dhtReadsOk=0, dhtReadsFail=0, dhtGlitchAtMs=0, lastDhtReadMs=0;

// --- KY-038 acoustic ---
uint16_t acousticP2P=0, acousticFullScale=60;  // RMS ADC counts above floor = index 100
uint8_t  acousticIndex=0;
float    acousticRms=0, acousticBias=0, acousticFloor=-1, acousticIndexF=0;
bool     soundRailed=false, soundFlat=false, soundSaturated=false;

float vibPeakG=0, vibCrest=0;          // per-second peak |dynamic accel| and crest factor
float vibPeakAcc=0;

float currentSimA=0.0f;                // visual lift-cycle load (used when no current sensor)

// --- Extended sensors / analytics (v3.0) ---
const uint8_t N_CTX=SND_CTX;                       // operating contexts, see updateOpContext()
Baseline blCur[N_CTX]={};                          // current: per operating context
Baseline blVibCtx[N_CTX]={};                       // vibration: per operating context (blVib = active one)
Baseline blTOff={0,0,0,false};                     // BMP280 - DHT22 offset (enclosure self-heating)
float   curZ=0;
bool    curHigh=false, motorTHigh=false;
uint8_t trustTempBaro=0;
const char* tempVote="-";
uint16_t curDisagreeS=0;
float   curSeverity=0, motorSeverity=0;
float   motorSlopeCpm=0;
bool    analyticsNormal=true;          // nothing anomalous: models may learn
// Operating context: which learned "normal" the analytics compare against.
// 0 = idle; 1..4 = test-rig motor running in speed band 1-25/26-50/51-75/76-100 %.
// Commanded motor vibration is therefore part of normal for that context and is
// never reported as an elevator fault; deviations from it still are (tagged TEST).
uint8_t  opCtx=0;
uint32_t ctxSettleUntil=0;             // no learning / no AI alerts until the rig settles
uint8_t  lastMotorSpeed=0; bool lastMotorOn=false;
const uint32_t CTX_SETTLE_MS=8000;
uint32_t bootCount=0;

// AI training data capture
int8_t   aiLabel=-1;                   // -1 = unlabelled
bool     featStream=false;
const uint16_t FEAT_ROWS=240;          // 4 min ring buffer for /features.csv
struct FeatRow { uint32_t t; int8_t label; float f[AI_N_FEATURES]; };
FeatRow  featBuf[FEAT_ROWS];
uint16_t featHead=0, featCount=0;

Preferences prefs;
uint32_t lastNvsSaveMs=0, lastLtSaveMs=0;
uint32_t lastAdcFallbackMs=0;

uint32_t lastMpuSampleMs=0, lastAcousticMs=0, lastTickMs=0, lastTftMs=0;

// --- Health ---
float  healthScore   = 100.0f;
float  vibSeverity=0, tempSeverity=0, soundSeverity=0;
uint8_t channelsOnline=0;
String healthStatus  = "LIMITED DATA";
String healthMessage = "Waiting for sensor readings";
String insightTitle  = "Monitoring is starting";
String insightText   = "Collect live samples. Current channel and lift are simulated.";
String leadingRisk   = "Awaiting data";

// --- CrossSense / CM-SSD sensor self-diagnostics ---
Baseline blVib={0,0,0,false}, blSnd={0,0,0,false}, blTemp={0,0,0,false};
float vibShort=NAN, sndShort=NAN, tempShort=NAN;
float vibZ=0, sndZ=0, tempZ=0, tempSlopeCpm=0;
bool  vibHigh=false, sndHigh=false, tempHigh=false;
uint8_t trustVib=0, trustTemp=0, trustSnd=0, fusionConfidence=0;
const char* mpuFault="STARTING";
const char* dhtFault="STARTING";
const char* sndFault="STARTING";
const char* xcVerdict="STARTING";
String xcDetail="Collecting first samples.";

// =========================================================
//  Lift simulation (visual only – no position sensor)
// =========================================================
String  liftState     = "IDLE";
float   liftPositionM = 0;
float   liftPhasePct  = 0;
uint8_t liftFloor     = 0;

// =========================================================
//  CSV ring buffer  (last 120 seconds of data)
// =========================================================
#define CSV_ROWS 120
struct CsvRow {
  uint32_t ts;
  float    vib, temp, hum, sound, health;
  uint8_t  conf;
  bool     mpuOk, tempOk;
};
CsvRow csvBuf[CSV_ROWS];
uint8_t csvHead = 0, csvCount = 0;

// =========================================================
//  TFT page / demo scenario / input state
// =========================================================
enum Page : uint8_t { PG_OVERVIEW, PG_SENSORS, PG_LIFT, PG_MOTOR, PG_TRENDS,
                      PG_XCHECK, PG_SCENARIO, PG_DEVICE, PG_EXTSENS, PG_SPECTRUM, PG_AI, PG_MOTORCTL, PAGE_COUNT };
uint8_t  currentPage      = 0;
const uint8_t SCENARIO_COUNT = 6;
uint8_t  demoScenario     = 0;   // 0=live  1–5=injection
bool     bootButtonDown   = false;
bool     bootLongHandled  = false;
uint32_t bootPressedAt    = 0;

// Touch
bool     touchDown=false, touchFault=false, touchDebug=false;
bool     touchSwapXY=false, touchInvX=false, touchInvY=false;
int16_t  touchCal[4]={300,3800,300,3800};   // raw minX maxX minY maxY
uint32_t touchDownAt=0, touchLastPressMs=0, lastTouchPollMs=0, touchTaps=0;

// Short trend history (measured, not forecasts)
const uint8_t TREND_N = 36;
float vibHistory[TREND_N], tempHistory[TREND_N], healthHistory[TREND_N];
uint8_t historyHead=0, historyCount=0;

// Display refresh state
bool     needFullDraw = true;
bool     pageFresh    = true;    // set by a full redraw, cleared after first dynamic pass
uint8_t  apClients    = 0;

// =========================================================
//  Utility helpers
// =========================================================
// clampf / emaUpdate / Baseline helpers live in analytics_common.h

void resetBaselines(){
  blVib={0,0,0,false}; blSnd={0,0,0,false}; blTemp={0,0,0,false};
  for(uint8_t i=0;i<N_CTX;i++){ blCur[i]={0,0,0,false}; blVibCtx[i]={0,0,0,false}; } blTOff={0,0,0,false};
  soundResetBaselines(); physicsReset(); ltReset();
}

// =========================================================
//  NVS persistence of learned baselines / models (survive reboot)
// =========================================================
const uint8_t NVS_LAYOUT=7;   // bump when a persisted struct changes
void saveLearned(){
  prefs.putUChar("ver",NVS_LAYOUT);
  blVibCtx[opCtx]=blVib;                          // active vibration baseline back into its slot
  Baseline core[3]={blSnd,blTemp,blTOff};
  prefs.putBytes("core",core,sizeof core);
  prefs.putBytes("vibctx",blVibCtx,sizeof blVibCtx);
  prefs.putBytes("curctx",blCur,sizeof blCur);
  size_t n; Baseline* sb=soundBaselines(n); prefs.putBytes("snd",sb,n);
  Rls2* pm=physicsModels(n); prefs.putBytes("phys",pm,n);
  prefs.putBytes("lt",&ltp,sizeof ltp);
  lt.dirty=false;
}
void loadLearned(){
  if(prefs.getUChar("ver",0)!=NVS_LAYOUT){ logMsg(DBG_INFO,"No stored models (first boot or layout change) - learning from scratch"); return; }
  Baseline core[3];
  if(prefs.getBytes("core",core,sizeof core)==sizeof core){ blSnd=core[0]; blTemp=core[1]; blTOff=core[2]; }
  if(prefs.getBytesLength("vibctx")==sizeof blVibCtx) prefs.getBytes("vibctx",blVibCtx,sizeof blVibCtx);
  if(prefs.getBytesLength("curctx")==sizeof blCur) prefs.getBytes("curctx",blCur,sizeof blCur);
  blVib=blVibCtx[0];
  size_t n; Baseline* sb=soundBaselines(n);
  if(prefs.getBytesLength("snd")==n) prefs.getBytes("snd",sb,n);
  Rls2* pm=physicsModels(n);
  if(prefs.getBytesLength("phys")==n) prefs.getBytes("phys",pm,n);
  if(prefs.getBytesLength("lt")==sizeof ltp) prefs.getBytes("lt",&ltp,sizeof ltp);
  logMsg(DBG_INFO,"Restored learned baselines (vib n=%u, snd n=%u), LifeTrace %lu runs",
         blVib.n,blSnd.n,(unsigned long)ltp.runs);
}

// =========================================================
//  Operating context (keeps test-motor excitation apart from fault detection)
// =========================================================
bool testCtx(){ return opCtx!=0&&motor.on; }
bool ctxSettling(uint32_t now){ return (int32_t)(ctxSettleUntil-now)>0; }
const char* ctxName(){
  static const char* n[]={"IDLE","MOTOR TEST 1-25%","MOTOR TEST 26-50%","MOTOR TEST 51-75%","MOTOR TEST 76-100%"};
  if(opCtx==1&&!motor.on) return "MACHINE RUNNING";
  return opCtx<N_CTX?n[opCtx]:"?";
}
// Vibration used for absolute limits: in a motor test only the part above the
// learned healthy vibration at that speed counts (the commanded shaking is not a fault)
float vibAbs(){
  if(!testCtx()) return vibrationRmsG;
  return blVib.ready?max(0.0f,vibrationRmsG-blVib.mean):0.0f;
}
void updateOpContext(uint32_t now){
  uint8_t c=0;
  if(motor.on&&motor.speedPct>0) c=1+min(3,(motor.speedPct-1)/25);
  else if(cur.running) c=1;
  // Any commanded change (start, stop, speed) or ramp makes the rig settle first
  if(motor.on!=lastMotorOn||motor.speedPct!=lastMotorSpeed||motor.ramping||(!motor.on&&motor.dutyPct>0))
    ctxSettleUntil=now+CTX_SETTLE_MS;
  lastMotorOn=motor.on; lastMotorSpeed=motor.speedPct;
  if(c!=opCtx){
    blVibCtx[opCtx]=blVib;                        // swap the active vibration baseline
    blVib=blVibCtx[c];
    vibShort=NAN;
    logMsg(DBG_INFO,"Analytics context %u -> %u (%s): baselines %s",opCtx,c,
           c==0?"IDLE":"MOTOR TEST",blVib.ready?"restored":"learning");
    opCtx=c;
    fcReset(FC_VIB); fcReset(FC_CURRENT);         // their trends restart in the new context
    ctxSettleUntil=now+CTX_SETTLE_MS;
  }
}

bool writeMpu(uint8_t reg, uint8_t val){
  Wire.beginTransmission(mpuAddress);
  Wire.write(reg); Wire.write(val);
  return Wire.endTransmission()==0;
}
uint8_t readMpuReg(uint8_t reg){
  Wire.beginTransmission(mpuAddress); Wire.write(reg);
  if(Wire.endTransmission(false)!=0) return 0xFF;
  if(Wire.requestFrom(mpuAddress,(size_t)1,true)!=1) return 0xFF;
  return Wire.read();
}

bool detectMpu(){
  const uint8_t cands[2]={0x68,0x69};
  for(uint8_t i=0;i<2;i++){
    Wire.beginTransmission(cands[i]);
    if(Wire.endTransmission()==0){
      mpuAddress=cands[i];
      writeMpu(0x6B,0x00); delay(20);   // wake
      writeMpu(0x1A,0x03);              // DLPF 44 Hz
      writeMpu(0x19,0x04);              // 200 Hz sample rate
      writeMpu(0x1C,0x00);              // +-2 g
      mpuWhoAmI=readMpuReg(0x75);
      if(mpuWhoAmI!=0x68&&mpuWhoAmI!=0x69)
        logMsg(DBG_WARN,"Device at 0x%02X has WHO_AM_I 0x%02X (not a genuine MPU6050 / clone?)",mpuAddress,mpuWhoAmI);
      gravityPrimed=false; mpuSameCount=0;
      return true;
    }
  }
  mpuAddress=0; return false;
}

bool readMpu(){
  if(!mpuAddress) return false;
  Wire.beginTransmission(mpuAddress); Wire.write(0x3B);
  if(Wire.endTransmission(false)!=0) return false;
  if(Wire.requestFrom(mpuAddress,(size_t)6,true)!=6) return false;
  int16_t rx=(int16_t)((Wire.read()<<8)|Wire.read());
  int16_t ry=(int16_t)((Wire.read()<<8)|Wire.read());
  int16_t rz=(int16_t)((Wire.read()<<8)|Wire.read());
  // A live MPU always has LSB noise; identical samples mean it reset into sleep
  if(rx==lastRaw[0]&&ry==lastRaw[1]&&rz==lastRaw[2]){ if(mpuSameCount<60000) mpuSameCount++; }
  else mpuSameCount=0;
  lastRaw[0]=rx; lastRaw[1]=ry; lastRaw[2]=rz;
  axG=(float)rx/16384.0f; ayG=(float)ry/16384.0f; azG=(float)rz/16384.0f;
  float mag=sqrtf(axG*axG+ayG*ayG+azG*azG);
  if(!gravityPrimed){ gravityEstG=mag; gravityPrimed=true; }
  gravityEstG+=0.01f*(mag-gravityEstG);   // ~2 s time constant at 50 Hz
  float dyn=mag-gravityEstG;
  vibrationSqSum+=dyn*dyn; vibrationSamples++;
  if(fabsf(dyn)>vibPeakAcc) vibPeakAcc=fabsf(dyn);
  gravitySum+=mag; gravityN++;
  mpuLastSuccessMs=millis();
  return true;
}

// =========================================================
//  Acoustic self-test: synthetic events added to the live KY-038 signal so the
//  real FFT -> classifier -> AI -> alert chain can be verified ('sndtest <n>')
// =========================================================
uint8_t  sndInject=0;          // 0 off 1 tap 2 grinding 3 squeal 4 hum 5 rattle 6 music 7 speech 8 clapping 9 env 10 bearing
const uint8_t SNDTEST_N=11;
uint32_t injN=0;
uint32_t injRng=12345;
float    injLp=0, injLp2=0, injEnv=0;
const char* sndTestName(uint8_t m){
  static const char* n[SNDTEST_N]={"OFF","TAP every 3 s","GRINDING 1-4 kHz","SQUEAL 2.2 kHz","HUM 120 Hz","RATTLE 5 knocks/s",
                                    "MUSIC (chords, melody, drums)","SPEECH (voiced syllables)","CLAPPING","ENVIRONMENT (traffic-like noise)","BEARING DEFECT 120 Hz"};
  return m<SNDTEST_N?n[m]:"?";
}
static float injNoise();
static float injSine(float f, float t){ return sinf(2*(float)M_PI*fmodf(f*t,1.0f)); }
// Test signals for the sound classifier (music / speech / clapping / environment / bearing)
static float injComplex(uint8_t mode, uint32_t n){
  float t=(float)n/ADC_PER_CH_HZ;
  if(mode==6){                                         // 4-chord loop, pentatonic melody, kick + hat
    static const float roots[4]={261.6f,220.0f,174.6f,196.0f};
    static const float pent[6]={523.3f,587.3f,659.3f,784.0f,880.0f,1046.5f};
    uint32_t bar=(n/16000)%4, step=n/2000, inBeat=n%4000, inStep=n%2000;
    float r=roots[bar], x=0;
    for(uint8_t k=0;k<3;k++){ float f=r*(k==0?1.0f:k==1?1.26f:1.5f); x+=0.35f*(injSine(f,t)+0.4f*injSine(2*f,t)+0.15f*injSine(3*f,t)); }
    float mf=pent[(step*7+bar*3)%6]*(1+0.006f*injSine(5.5f,t));
    x+=0.8f*expf(-(float)inStep/1600.0f)*(injSine(mf,t)+0.3f*injSine(2*mf,t));
    x+=1.6f*expf(-(float)inBeat/300.0f)*injSine(55.0f+40.0f*expf(-(float)inBeat/200.0f),t);
    if(n%4000>=2000&&n%4000<2240) x+=0.5f*injNoise()*expf(-(float)(n%4000-2000)/60.0f);
    return 22.0f*x;
  }
  if(mode==7){                                         // voiced speech: intonation, syllables, formants
    static const float F1[5]={730,270,530,570,300}, F2[5]={1090,2290,1840,840,870};
    float f0=150.0f+30.0f*injSine(0.4f,t)+15.0f*injSine(3.1f,t);
    uint32_t syl=n/1800; uint8_t v=(syl*3+syl/4)%5;
    float env=sinf((float)M_PI*(n%1800)/1800.0f); env*=env;
    if(syl%7==6) env=0;                                // pauses between words
    float x=0;
    for(uint8_t k=1;k<=14;k++){
      float fk=k*f0; if(fk>3800) break;
      float a=expf(-sq((fk-F1[v])/120.0f))+0.6f*expf(-sq((fk-F2[v])/180.0f))+0.05f;
      x+=a*injSine(fk,t);
    }
    return 45.0f*env*x;
  }
  if(mode==8){                                         // clapping: sharp broadband bursts, irregular
    static uint32_t next=0, start=0;
    if(n==0){ next=1200; start=0; }
    if(n>=next){ start=n; injRng^=n; next=n+1200+(injRng>>20)%3600; }
    uint32_t i=n-start;
    return i<160?700.0f*injNoise()*expf(-(float)i/30.0f):0.0f;
  }
  if(mode==9){                                         // traffic / ambience: low rumble + hiss, slow swells
    float w=injNoise(); injLp+=0.02f*(w-injLp); injLp2+=0.3f*(w-injLp2);
    float swell=0.6f+0.4f*injSine(0.15f,t);
    return swell*(380.0f*injLp+18.0f*(w-injLp2));
  }
  if(mode==10){                                        // bearing defect: 120 Hz impacts ringing at 3.1 kHz
    uint32_t i=n%67;                                   // 8000/67 = 119 Hz
    float ring=expf(-(float)i/8.0f)*injSine(3100.0f,(float)i/ADC_PER_CH_HZ);
    return 140.0f*(1+0.4f*injSine(15.0f,t))*ring+35.0f*injSine(100.0f,t);
  }
  return 0;
}
static float injNoise(){ injRng=injRng*1664525u+1013904223u; return ((injRng>>8)&0xFFFF)/32768.0f-1.0f; }
static float injBurst(uint32_t i, float amp){   // decaying 300 Hz ring, ~10 ms
  if(i>=120) return 0;
  return amp*expf(-(float)i/24.0f)*sinf(2*(float)M_PI*300.0f*i/ADC_PER_CH_HZ);
}
void micSample(uint16_t raw){
  if(!sndInject){ soundPushSample(raw); return; }
  float t=(float)injN/ADC_PER_CH_HZ, x=0;
  switch(sndInject){
    case 1: x=injBurst(injN%24000,900.0f); break;
    case 2: { float w=injNoise(); x=60.0f*(w-injLp); injLp=w; } break;          // differentiated noise = HF
    case 3: x=45.0f*sinf(2*(float)M_PI*2200.0f*t); break;
    case 4: x=70.0f*sinf(2*(float)M_PI*120.0f*t)+35.0f*sinf(2*(float)M_PI*240.0f*t); break;
    case 5: x=injBurst(injN%1600,350.0f); break;
    default: x=injComplex(sndInject,injN); break;
  }
  injN++;
  if(!isfinite(x)) x=0;
  int v=(int)raw+(int)lroundf(x);
  soundPushSample((uint16_t)constrain(v,0,4095));
}

// =========================================================
//  Current-sensor self-test ('ctest <n>'): a synthetic ACS712-20A signal replaces
//  the GPIO1 samples. The current comes from a 6 V DC-motor model driven by the
//  real L298N duty, so start/stop/speed commands behave like the rig. The model
//  is simplified (averaged PWM, motor lead through the sensor). It checks the
//  firmware chain - zero, gain, starting/running current, TFT, API, AI inputs -
//  not the motor. Learning is snapshotted at start and restored at the end.
// =========================================================
uint8_t  curTest=0;            // 0 off 1 healthy motor 2 binding after 75 s 3 unplugged after 20 s 4 no divider 5 ACS712 on 3.3 V
const uint8_t CURTEST_N=6;
uint32_t curTestStartMs=0;
const char* curTestName(uint8_t m){
  static const char* n[CURTEST_N]={"OFF","HEALTHY MOTOR (VCC 4.85 V)","BINDING LOAD AFTER 75 S","SENSOR UNPLUGGED AFTER 20 S",
                                    "OUT WIRED WITHOUT DIVIDER","ACS712 POWERED FROM 3.3 V"};
  return m<CURTEST_N?n[m]:"?";
}
const float CT_VS=6.0f, CT_R=4.0f, CT_L=1.0e-3f, CT_K=0.005f, CT_J=5.0e-7f, CT_B=1.0e-7f;
const float CT_TF=CT_K*0.12f;                 // friction torque = 0.12 A of motor current
float    ctI=0, ctW=0, ctTh=0;
float    ctKnot[65];                          // adcRawToMv at raw 0,64,...,4095 (inverse lookup)
uint32_t ctRng=777;
float    ctBlkSum=0, ctWinSum=0, ctWinSum2=0; uint16_t ctBlkN=0, ctWinN=0;
float    ctTrueMean=0, ctTrueRms=0, ctTrueStart=0; bool ctPrevDrive=false;
Baseline ctSaveBl[N_CTX]; PhysicsState ctSavePhys; uint8_t ctSaveModels[2*sizeof(Rls2)];

static float ctGauss(){                       // sum of 4 uniforms, sd 1
  float s=0;
  for(uint8_t k=0;k<4;k++){ ctRng^=ctRng<<13; ctRng^=ctRng>>17; ctRng^=ctRng<<5; s+=(ctRng&0xFFFF)/65535.0f; }
  return (s-2.0f)*1.7320508f;
}
static uint16_t ctMvToRaw(float mv){
  if(mv<=ctKnot[0]) return 0;
  for(uint8_t i=0;i<64;i++)
    if(mv<ctKnot[i+1]){ float r=64.0f*i+(i==63?63.0f:64.0f)*(mv-ctKnot[i])/(ctKnot[i+1]-ctKnot[i]); return (uint16_t)constrain(lroundf(r),0,4095); }
  return 4095;
}
static uint16_t curTestSample(){
  const float dt=1.0f/ADC_PER_CH_HZ;
  const uint32_t ms=millis()-curTestStartMs;
  float D=motor.dutyPct/100.0f, V=(motor.reverse?-CT_VS:CT_VS)*D;
  float load=CT_TF;
  if(curTest==2&&ms>75000) load+=CT_K*0.8f*min(1.0f,(ms-75000)/30000.0f);   // +0.8 A of load torque over 30 s
  if(D<0.005f) ctI=0;                                                       // bridge off: L298N fast decay, no current
  else ctI+=dt/CT_L*(V-CT_R*ctI-CT_K*ctW);
  float drive=CT_K*ctI;
  if(fabsf(ctW)<0.5f&&fabsf(drive)<=load) ctW=0;                             // static friction holds the rotor
  else{ float sg=fabsf(ctW)>=0.5f?(ctW>0?1.0f:-1.0f):(drive>0?1.0f:-1.0f); ctW+=dt*(drive-sg*load-CT_B*ctW)/CT_J; }
  ctTh+=ctW*dt;
  float i=ctI*(1.0f+0.06f*sinf(6.0f*ctTh));                                  // commutator ripple, 6 per revolution
  // truth for comparison: 20 ms block peak since the drive started, 250 ms mean / RMS
  bool drv=D>0.005f;
  if(drv&&!ctPrevDrive) ctTrueStart=0;
  ctPrevDrive=drv;
  ctBlkSum+=i; if(++ctBlkN>=160){ ctTrueStart=max(ctTrueStart,fabsf(ctBlkSum/160)); ctBlkSum=0; ctBlkN=0; }
  ctWinSum+=i; ctWinSum2+=i*i; if(++ctWinN>=2000){ ctTrueMean=ctWinSum/2000; ctTrueRms=sqrtf(ctWinSum2/2000); ctWinSum=ctWinSum2=0; ctWinN=0; }
  float vcc=curTest==5?3.3f:4.85f, k=curTest==4?1.0f:cur.wiring==CUR_WIRE_DIRECT?1.0f:0.625f;
  float mv=1000.0f*k*(vcc/2+i*(CUR_SENS_MV_PER_A/1000.0f)*vcc/CUR_SENS_AT_VCC_V);
  if(curTest==3&&ms>20000) mv=30.0f;                                         // output lost (VCC/GND wire off)
  return ctMvToRaw(mv+6.0f*ctGauss());                                       // ACS712 + ADC noise
}
void curTestSet(uint8_t m){
  size_t mb=0; Rls2* models=physicsModels(mb);
  if(m&&!curTest){                                     // snapshot what the test could teach
    memcpy(ctSaveBl,blCur,sizeof ctSaveBl); ctSavePhys=phys; memcpy(ctSaveModels,models,min(mb,sizeof ctSaveModels));
    for(uint8_t i=0;i<=64;i++) ctKnot[i]=adcRawToMv(min(4095,i*64));
  }
  if(!m&&curTest){                                     // restore it
    memcpy(blCur,ctSaveBl,sizeof ctSaveBl); phys=ctSavePhys; memcpy(models,ctSaveModels,min(mb,sizeof ctSaveModels));
    fcReset(FC_CURRENT);
  }
  ctI=ctW=ctTh=0; ctBlkSum=ctWinSum=ctWinSum2=0; ctBlkN=ctWinN=0; ctTrueStart=0;
  curTest=m; curTestStartMs=millis();
}
void curSample(uint16_t raw){
  currentPushSample(curTest?curTestSample():raw);
}

// =========================================================
//  Analog inputs: KY-038 + current sensor via ADC1 DMA (8 kHz each)
// =========================================================
void serviceAnalog(uint32_t now){
  if(adcStreamActive()){
    if(adcStreamTakeOverflow()) soundDiscontinuity();   // samples lost: restart the frame
    adcStreamPoll(micSample,curSample);
  }else if(now-lastAdcFallbackMs>=250){
    lastAdcFallbackMs=now;                              // fallback: one 32 ms frame, 4x per s
    soundDiscontinuity();
    adcStreamCaptureBlocking(SND_N,micSample,curSample);
  }
  currentSetDrive(motor.dutyPct>0.5f,motor.ramping);   // zero-cal only with the bridge off
  currentService(now);
  char ev[160];
  if(currentTakeEvent(ev,sizeof ev)) logMsg(DBG_INFO,"%s",ev);
}

// KY-038 AO is the raw electret signal (no pre-amp). The FFT analyser
// (sound_analyzer.cpp) rejects taps/impulses and works on clean frames only;
// here the legacy 0-100 acoustic index and the sensor-health log messages are
// derived from its per-second results.
void updateAcousticIndex(){
  acousticBias=snd.bias; acousticRms=snd.rms; acousticP2P=(uint16_t)snd.p2p;
  if(snd.railed!=soundRailed) logMsg(snd.railed?DBG_ERR:DBG_INFO,snd.railed?"KY-038 output railed (bias %.0f ADC) - turn the pot until bias is ~1500-2500, power from 3.3 V":"KY-038 bias back in range (%.0f ADC)",acousticBias);
  if(snd.flat!=soundFlat)   logMsg(snd.flat?DBG_ERR:DBG_INFO,snd.flat?"KY-038 signal flat for 10 s - check AO wire to GPIO%d":"KY-038 signal activity restored",KY038_AO);
  if(snd.saturated!=soundSaturated) logMsg(snd.saturated?DBG_WARN:DBG_INFO,snd.saturated?"KY-038 clipping continuously - reduce gain/pot":"KY-038 clipping cleared");
  soundRailed=snd.railed; soundFlat=snd.flat; soundSaturated=snd.saturated;
  if(!snd.valid) return;                                 // impulses only: keep the last index
  if(acousticFloor<0) acousticFloor=acousticRms;
  else if(acousticRms<acousticFloor) acousticFloor+=0.5f*(acousticRms-acousticFloor);   // fast down
  else acousticFloor+=0.005f*(acousticRms-acousticFloor);                               // slow up
  float level=soundRailed?0.0f:acousticRms-acousticFloor; if(level<0) level=0;
  float idx=clampf(level*100.0f/acousticFullScale,0,100);
  acousticIndexF+=(idx>acousticIndexF?0.5f:0.3f)*(idx-acousticIndexF);
  acousticIndex=(uint8_t)constrain((int)roundf(acousticIndexF),0,100);
}

void readDht(uint32_t now){
  float h=dht.readHumidity();
  float t=dht.readTemperature();
  bool ok=isfinite(h)&&isfinite(t)&&t>-40.0f&&t<80.0f&&h>=0.0f&&h<=100.0f;
  if(!ok){
    dhtReadsFail++;
    if(dhtFailStreak<255) dhtFailStreak++;
    if(dhtFailStreak==1) logMsg(DBG_WARN,"DHT22 read failed (timeout/checksum)");
    if(dhtOnline&&dhtFailStreak>=3){
      dhtOnline=false; temperatureC=NAN; humidityPct=NAN; dewPointC=NAN;
      logMsg(DBG_ERR,"DHT22 offline - check data on GPIO%d, 10k pull-up, 3.3 V supply",DHT_PIN);
    }
    return;
  }
  // Physical plausibility: air temperature cannot step >3 C in 2.5 s.
  // Reject a single jump; accept it if the next read confirms the new level.
  if(isfinite(temperatureC)&&fabsf(t-temperatureC)>DHT_MAX_STEP_C){
    if(!(isfinite(dhtPendingT)&&fabsf(t-dhtPendingT)<1.0f)){
      dhtPendingT=t; dhtGlitchAtMs=now;
      logMsg(DBG_WARN,"DHT22 implausible step %.1f -> %.1f C, waiting for confirmation",temperatureC,t);
      return;
    }
  }
  dhtPendingT=NAN;
  temperatureC=t; humidityPct=h;
  // Magnus dew point
  float g=logf(clampf(h,1.0f,100.0f)/100.0f)+(17.62f*t)/(243.12f+t);
  dewPointC=243.12f*g/(17.62f-g);
  dhtReadsOk++; dhtFailStreak=0;
  if(!dhtOnline){ dhtOnline=true; logMsg(DBG_INFO,"DHT22 online on GPIO%d: %.1f C %.1f %%RH",DHT_PIN,t,h); }
}

void updateLiftSimulation(uint32_t now){
  const uint32_t cycle=now%24000UL;
  float p=0;
  if(cycle<3000){       liftState="IDLE LOWER";  p=0.0f; }
  else if(cycle<9000){  liftState="ASCENDING";   p=(cycle-3000)/6000.0f*5.0f; }
  else if(cycle<12000){ liftState="IDLE UPPER";  p=5.0f; }
  else if(cycle<18000){ liftState="DESCENDING";  p=5.0f-(cycle-12000)/6000.0f*5.0f; }
  else{                 liftState="IDLE LOWER";  p=0.0f; }
  liftPositionM=p*3.0f;
  liftFloor=(uint8_t)constrain((int)roundf(p),0,5);
  liftPhasePct=(cycle/24000.0f)*100.0f;
  float base=(liftState=="ASCENDING")?1.65f:(liftState=="DESCENDING")?1.35f:0.55f;
  currentSimA=base+0.10f*sinf((float)now/850.0f);
  currentSimA=clampf(currentSimA,0.35f,1.9f);
}

// =========================================================
//  CrossSense (CM-SSD): per-sensor trust + cross-modal agreement
// =========================================================
void evaluateSensorTrust(uint32_t now){
  if(!mpuOnline)                               { trustVib=0;   mpuFault="OFFLINE"; }
  else if(mpuFrozen)                           { trustVib=10;  mpuFault="FROZEN OUTPUT"; }
  else if(gravityMeanG<0.80f||gravityMeanG>1.20f){ trustVib=45; mpuFault="GRAVITY CHECK FAIL"; }
  else                                         { trustVib=100; mpuFault="OK"; }

  if(!dhtOnline)                               { trustTemp=0;   dhtFault="OFFLINE"; }
  else if(dhtGlitchAtMs&&now-dhtGlitchAtMs<30000){ trustTemp=60; dhtFault="IMPLAUSIBLE STEP"; }
  else if(dhtFailStreak>0)                     { trustTemp=70;  dhtFault="READ RETRY"; }
  else                                         { trustTemp=100; dhtFault="OK"; }

  trustSnd=snd.trust; sndFault=snd.fault;

  // Temperature voting (CM-SSD): DHT22 vs BMP280 after the learned enclosure
  // offset; an idle DS18B20 (motor at ambient) breaks the tie.
  trustTempBaro=baro.trust; tempVote="-";
  if(dhtOnline&&isfinite(temperatureC)&&baro.online&&blTOff.ready){
    float off=baro.tempC-temperatureC-blTOff.mean;
    if(fabsf(off)>TEMP_DISAGREE_C){
      bool dsIdle=ds18.online&&!cur.running&&(!phys.thermReady||phys.riseExpC-phys.riseC<2.0f);
      if(dsIdle&&fabsf(ds18.tempC-temperatureC)<3.0f){ trustTempBaro=30; tempVote="BMP280 OUTVOTED"; }
      else if(dsIdle&&fabsf(ds18.tempC-(baro.tempC-blTOff.mean))<3.0f){ trustTemp=30; dhtFault="OUTVOTED BY 2"; tempVote="DHT22 OUTVOTED"; }
      else { trustTemp=min<uint8_t>(trustTemp,60); trustTempBaro=60; tempVote="DHT22/BMP280 DISAGREE"; }
    }else tempVote="AGREE";
  }
}

bool curUsable(){ return cur.online&&cur.trust>=50; }
// Measured current when the sensor is online, else the lift-cycle demo profile
float displayCurrentA(){ return cur.online?cur.ampsAvg:currentSimA; }
String currentLabel(){ return String(displayCurrentA(),2)+(cur.online?" A":" A SIM"); }
bool ds18Usable(){ return ds18.online&&ds18.trust>=50; }
float ambientC(bool &ok){
  if(dhtOnline&&isfinite(temperatureC)&&trustTemp>=50){ ok=true; return temperatureC; }
  if(baro.online&&trustTempBaro>=50&&blTOff.ready){ ok=true; return baro.tempC-blTOff.mean; }
  ok=false; return NAN;
}

void runCrossCheck(uint32_t now){
  evaluateSensorTrust(now);
  bool vUse=trustVib>=50, tUse=trustTemp>=50, sUse=trustSnd>=50;
  bool cUse=curUsable(), dUse=ds18Usable();
  vibZ =baselineZ(blVib, vibShort, 0.01f);
  // Acoustic z: spectral (FFT band) score once its baseline exists, else index z
  sndZ =snd.baselineReady?snd.score:baselineZ(blSnd, sndShort, 3.0f);
  tempZ=baselineZ(blTemp,tempShort,0.5f);
  uint8_t op=opCtx;
  curZ =cUse?baselineZ(blCur[op],cur.ampsAvg,0.03f):0;
  vibHigh =vUse&&(vibAbs()>VIB_WATCH_G||vibZ>Z_ANOM);
  // Persistent spectral anomaly only: a tap is rejected by the FFT stage and a
  // single loud second cannot reach 3-of-5 persistence.
  // Only sounds the classifier recognises as mechanical count (music, speech,
  // environment and impacts are never evidence of a machine fault)
  sndHigh =sUse&&sclsMechanical()&&(snd.baselineReady?snd.anomalous:(!testCtx()&&(acousticIndex>55||sndZ>Z_ANOM)));
  tempHigh=tUse&&(temperatureC>TEMP_WATCH_C||tempSlopeCpm>TEMP_SLOPE_WATCH);
  curHigh =cUse&&(cur.ampsAvg>CUR_WATCH_X*CUR_RATED_A||curZ>Z_ANOM);
  motorTHigh=dUse&&(ds18.tempC>MOTOR_T_WATCH_C||phys.thermResidC>THERM_RESID_WATCH);
  bool vibQuiet=vUse&&vibZ<1.0f&&vibAbs()<VIB_WATCH_G*0.5f;
  bool sndQuiet=sUse&&sndZ<1.0f&&acousticIndex<30;
  bool motorIdle=cUse&&cur.ampsAvg<CUR_RUN_OFF_A;

  // Current vs mechanics: vibration AND sound show activity but current is ~0
  curDisagreeS=(cUse&&vibHigh&&sndHigh&&cur.ampsAvg<0.05f)?min(curDisagreeS+1,1000):0;

  String bad="";
  if(mpuOnline&&!vUse)                 bad+=String(bad.length()?", ":"")+"MPU6050 "+mpuFault;
  if(dhtOnline&&!tUse)                 bad+=String(bad.length()?", ":"")+"DHT22 "+dhtFault;
  if(!sUse)                            bad+=String(bad.length()?", ":"")+"KY-038 "+sndFault;
  if(cur.fitted&&!cUse)                bad+=String(bad.length()?", ":"")+"CURRENT "+cur.fault;
  if(ds18.everSeen&&!dUse)             bad+=String(bad.length()?", ":"")+"DS18B20 "+ds18.fault;
  if(baro.everSeen&&trustTempBaro<50)  bad+=String(bad.length()?", ":"")+"BMP280 "+(trustTempBaro<baro.trust?tempVote:baro.fault);
  if(phys.probeDecoupled)              bad+=String(bad.length()?", ":"")+"DS18B20 NOT ON MOTOR";
  uint8_t used=(vUse?1:0)+(tUse?1:0)+(sUse?1:0)+(cUse?1:0)+(dUse?1:0);

  float agreement=1.0f;
  if(bad.length()){
    xcVerdict="SENSOR FAULT"; xcDetail="Untrusted: "+bad+". Excluded from health index."; agreement=0.6f;
  }else if(used<2){
    xcVerdict="LOW COVERAGE"; xcDetail="Fewer than two trusted channels; cross-validation is not possible."; agreement=0.6f;
  }else if(vibHigh&&sndQuiet&&motorIdle){
    // PDF example: IMU severe vibration, microphone quiet, current idle -> sensor fault
    xcVerdict="IMU SUSPECT"; xcDetail="IMU vibration with a quiet mic and idle motor current: no mechanical source. Check MPU6050 mounting.";
    agreement=0.6f; trustVib=min<uint8_t>(trustVib,30);
  }else if(curDisagreeS>=20){
    xcVerdict="CURRENT SUSPECT"; xcDetail="Vibration and sound show the machine running but current reads ~0 A. Check the current sensor.";
    agreement=0.7f; cur.trust=min<uint8_t>(cur.trust,40);
  }else if(vibHigh&&phys.vibReady&&phys.vibResidZ<2.0f&&!sndHigh){
    xcVerdict="LOAD-CONSISTENT"; xcDetail="Vibration is elevated but matches what the motor current predicts (physics model).";
    agreement=0.9f;
  }else if(vibHigh&&sndHigh){
    xcVerdict="CORROBORATED ANOMALY"; xcDetail="Vibration and acoustic rise together: likely a real mechanical source.";
  }else if((vibHigh||sndHigh)&&curHigh){
    xcVerdict="CORROBORATED ANOMALY"; xcDetail=String(vibHigh?"Vibration":"Acoustic")+" rise confirmed by abnormal motor current.";
  }else if(curHigh&&motorTHigh){
    xcVerdict="ELECTRICAL/THERMAL"; xcDetail="High motor current with motor heating: overload or drag. Mechanics otherwise quiet.";
  }else if(vibHigh&&sndQuiet){
    xcVerdict="VIB UNCONFIRMED"; xcDetail="Vibration rise without acoustic support. Check MPU mounting/cable first.";
    agreement=0.7f; trustVib=min<uint8_t>(trustVib,60);
  }else if(sndHigh&&vibQuiet){
    xcVerdict="AMBIENT NOISE?"; xcDetail="Acoustic rise without vibration: likely external noise, not the machine.";
    agreement=0.75f; trustSnd=min<uint8_t>(trustSnd,60);
  }else if((tempHigh||motorTHigh)&&!vibHigh&&!sndHigh&&!curHigh){
    xcVerdict="THERMAL ONLY"; xcDetail=motorTHigh?"Motor heating without load or mechanical change: check cooling/ventilation.":
                                                  "Temperature rising with no mechanical activity: check ambient heat/placement.";
    agreement=0.85f;
  }else if(vibHigh||sndHigh||tempHigh||curHigh||motorTHigh){
    xcVerdict="SINGLE CHANNEL"; xcDetail="One channel elevated, others inconclusive. Keep observing the trend.";
    agreement=0.85f;
  }else{
    xcVerdict="CONSISTENT"; xcDetail="All trusted channels agree with each other and the learned baseline.";
  }
  // Mean trust over the core channels plus every fitted extended sensor
  float tsum=trustVib+trustTemp+trustSnd; uint8_t tn=3;
  if(cur.fitted){ tsum+=cur.trust; tn++; }
  if(ds18.everSeen){ tsum+=ds18.trust; tn++; }
  if(baro.everSeen){ tsum+=trustTempBaro; tn++; }
  float c=tsum/(100.0f*tn)*agreement*((blVib.ready||blSnd.ready)?1.0f:0.85f);
  fusionConfidence=(uint8_t)roundf(clampf(c*100.0f,0,100));
  if(!blSnd.ready||!snd.baselineReady) xcDetail+=" (Learning baseline.)";
}

void calculateHealth(){
  bool vOk=mpuOnline&&trustVib>=40;
  bool tOk=dhtOnline&&isfinite(temperatureC)&&trustTemp>=40;
  bool sOk=trustSnd>=40;
  vibSeverity=vOk?clampf(vibAbs()/0.60f,0,1):0.0f;
  tempSeverity=tOk?clampf((temperatureC-30.0f)/40.0f,0,1):0.0f;
  soundSeverity=(sOk&&!testCtx()&&sclsMechanical())?clampf(acousticIndex/100.0f,0,1):0.0f;
  bool cOk=cur.online&&cur.trust>=40;
  bool mOk=ds18.online&&ds18.trust>=40&&!phys.probeDecoupled;
  float ia=cur.ampsAvg/CUR_RATED_A;
  curSeverity=cOk?clampf((ia-0.8f)/0.6f,0,1):0.0f;
  motorSeverity=mOk?clampf((ds18.tempC-40.0f)/50.0f,0,1):0.0f;
  float weighted=0,weights=0;
  if(vOk){weighted+=0.45f*vibSeverity;weights+=0.45f;}
  if(tOk){weighted+=0.30f*tempSeverity;weights+=0.30f;}
  if(sOk){weighted+=0.25f*soundSeverity;weights+=0.25f;}
  if(cOk){weighted+=0.30f*curSeverity;weights+=0.30f;}     // optional sensors: absent ->
  if(mOk){weighted+=0.25f*motorSeverity;weights+=0.25f;}   // same index as v2.1
  healthScore=(weights>0)?100.0f*(1.0f-weighted/weights):0.0f;
  bool humidRisk=tOk&&isfinite(humidityPct)&&(humidityPct>HUMID_WATCH_PCT||(temperatureC-dewPointC)<DEW_MARGIN_C);
  channelsOnline=(vOk?1:0)+(tOk?1:0)+(sOk?1:0);
  // Sound alone may only raise WATCH; WARNING/CRITICAL from sound needs a
  // second modality (vibration or current) or a confirmed AI mechanical class.
  bool sndCorr=sOk&&(vibHigh||curHigh||(ai.corroborated&&ai.stableClass!=AI_NORMAL&&ai.stableClass!=AI_EXTERNAL));
  // Severity is graded on whatever channels are trusted; missing coverage no
  // longer masks a WARNING/CRITICAL reading from the remaining sensors.
  const bool sIdx=!testCtx()&&sclsMechanical(); // sound limits: mechanical sound only, no test excitation
  if((vOk&&vibAbs()>0.60f)||(tOk&&temperatureC>65.0f)||(sIdx&&sndCorr&&acousticIndex>90)||
     (cOk&&ia>CUR_CRIT_X)||(mOk&&ds18.tempC>MOTOR_T_CRIT_C)) healthStatus="CRITICAL";
  else if((vOk&&vibAbs()>VIB_WARN_G)||(tOk&&temperatureC>TEMP_WARN_C)||(sIdx&&sndCorr&&acousticIndex>75)||
          (cOk&&ia>CUR_WARN_X)||(mOk&&ds18.tempC>MOTOR_T_WARN_C)) healthStatus="WARNING";
  else if((vOk&&vibAbs()>VIB_WATCH_G)||(tOk&&temperatureC>TEMP_WATCH_C)||(sIdx&&sOk&&acousticIndex>55)||(sOk&&snd.anomalous&&sclsMechanical())||
          (tOk&&tempSlopeCpm>TEMP_SLOPE_WATCH)||humidRisk||(channelsOnline==3&&healthScore<90)||
          (cOk&&ia>CUR_WATCH_X)||(mOk&&(ds18.tempC>MOTOR_T_WATCH_C||phys.thermResidC>THERM_RESID_WATCH))) healthStatus="WATCH";
  else if(channelsOnline<3) healthStatus="LIMITED DATA";
  else healthStatus="NORMAL";
  if(healthStatus=="LIMITED DATA"){
    healthMessage="One or more sensor channels unavailable or untrusted. Index is incomplete.";
  }else if(healthStatus=="NORMAL"){
    healthMessage="No threshold exceeded. Continue observing live trends.";
  }else if(healthStatus=="WATCH"){
    healthMessage="Signal outside prototype baseline. Review the recent trend.";
  }else if(healthStatus=="WARNING"){
    healthMessage="Threshold elevated. Inspect motor rig with calibrated instruments.";
  }else{
    healthMessage="High anomaly score. Stop test rig safely and inspect.";
  }
  if(channelsOnline<3&&healthStatus!="LIMITED DATA") healthMessage+=" Sensor coverage is incomplete.";
  if(vOk&&(!tOk||vibSeverity>=tempSeverity)&&vibSeverity>=soundSeverity){
    leadingRisk="Vibration"; insightTitle="Vibration is the leading contributor";
    insightText=(vibrationRmsG>VIB_WARN_G)?"Above warning band. Check mounting, balance and looseness.":"Track RMS over time; confirm mounting is rigid.";
  }else if(tOk&&tempSeverity>=soundSeverity){
    leadingRisk="Temperature"; insightTitle="Thermal channel is the leading contributor";
    insightText=(temperatureC>TEMP_WARN_C)?"Above warning band. Check load, ventilation and coupling.":"Watch slope during a longer run.";
  }else{
    leadingRisk="Acoustic"; insightTitle="Acoustic activity is the leading contributor";
    insightText="KY-038 is a relative envelope. Compare repeatable runs; not calibrated dB.";
  }
  float mech=max(vibSeverity,max(tempSeverity,soundSeverity));
  if(cOk&&curSeverity>mech&&curSeverity>=motorSeverity){
    leadingRisk="Current"; insightTitle="Motor current is the leading contributor";
    insightText=(ia>CUR_WARN_X)?"Above rated current. Check load, binding and brake release.":"Approaching rated current; watch the trend.";
  }else if(mOk&&motorSeverity>mech){
    leadingRisk="Motor temp"; insightTitle="Motor temperature is the leading contributor";
    insightText=phys.thermResidC>THERM_RESID_WATCH?"Hotter than the current explains: check cooling and friction.":"Heating follows load; keep duty within rating.";
  }
  if(humidRisk&&max(mech,max(curSeverity,motorSeverity))<0.4f){
    leadingRisk="Humidity"; insightTitle="Condensation risk near the motor";
    insightText="Air is close to its dew point. Check ventilation; moisture accelerates corrosion.";
  }
  if(healthStatus=="LIMITED DATA"){
    insightTitle="Sensor coverage incomplete";
    insightText="Reconnect or fix the flagged sensor before interpreting the health index.";
  }
}

// =========================================================
//  AI feature vector  (order MUST match tools/train_model.py FEATURES)
//  Untrusted / missing sensors get the neutral values used in training.
// =========================================================
void assembleFeatures(float* f, float &trustFactor){
  bool vUse=mpuOnline&&trustVib>=50;
  bool sUse=trustSnd>=50&&snd.baselineReady&&sclsMechanical();   // non-mechanical sound -> neutral inputs
  bool cUse=curUsable();
  bool ambOk; ambientC(ambOk);
  bool thOk=ds18Usable()&&ambOk&&!phys.probeDecoupled;
  f[0] =vUse?clampf(vibZ,-3,15):0;
  f[1] =vUse?clampf(phys.vibReady?phys.vibResidZ:vibZ,-3,15):0;
  f[2] =vUse?clampf(vibCrest,1,12):2.7f;
  f[3] =sUse?clampf(snd.zLevel,-5,15):0;
  f[4] =sUse?clampf(snd.zHF,-5,15):0;
  f[5] =sUse?clampf(snd.zLF,-5,15):0;
  f[6] =sUse?clampf(snd.flatDelta,-0.5f,0.5f):0;
  f[7] =sUse?clampf(snd.tonalDelta,-10,30):0;
  f[8] =sUse?clampf(snd.impulseDelta,0,15):0;              // impulses/s above learned normal
  f[9] =cUse?clampf(curZ,-5,15):0;
  f[10]=cUse?clampf(cur.ampsAvg/CUR_RATED_A,0,2.5f):0;
  f[11]=cUse?clampf(cur.rippleCv,0,1):0;
  f[12]=(thOk&&isfinite(phys.riseC))?clampf(phys.riseC,-10,80):0;
  f[13]=thOk?clampf(phys.thermResidC,-15,40):0;
  f[14]=clampf(motorSlopeCpm,-5,10);
  f[15]=(cUse&&cur.running)?1:0;
  // Confidence scaling: mean trust of the inputs x modality coverage
  float t=trustSnd; uint8_t n=1, mod=(sUse?1:0);
  if(mpuOnline){ t+=trustVib; n++; } if(vUse) mod++;
  if(cur.fitted){ t+=cur.trust; n++; } if(cUse) mod++;
  if(ds18.everSeen){ t+=ds18.trust; n++; } if(thOk) mod++;
  trustFactor=(t/(100.0f*n))*(0.7f+0.3f*mod/4.0f);
}

void recordFeatures(const float* f){
  FeatRow &r=featBuf[featHead];
  r.t=millis()/1000UL; r.label=aiLabel; memcpy(r.f,f,sizeof r.f);
  featHead=(featHead+1)%FEAT_ROWS; if(featCount<FEAT_ROWS) featCount++;
  if(featStream){   // USB only: tools/collect_data.py reads these lines
    Serial.printf("FEAT,%lu,%d",(unsigned long)r.t,aiLabel);
    for(uint8_t i=0;i<AI_N_FEATURES;i++) Serial.printf(",%.4f",f[i]);
    // Raw physical measurements and context (dataset documentation / offline analysis)
    auto nz=[](float v){ return isfinite(v)?v:-999.0f; };
    Serial.printf(",%u,%d,%u,%.5f,%.5f,%.2f,%.2f,%.2f,%.2f,%.0f,%.3f,%.2f,%.2f,%.3f,%.2f,%u,%u",
      opCtx,motor.on?1:0,motor.speedPct,mpuOnline?vibrationRmsG:-999.0f,mpuOnline?vibPeakG:-999.0f,nz(vibCrest),
      snd.levelDb,snd.hfDb,snd.lfDb,snd.peakHz,snd.flatness,
      ds18.online?ds18.tempC:-999.0f,nz(temperatureC),cur.online?cur.ampsAvg:-999.0f,baro.online?baro.pressurePa/100.0f:-999.0f,
      ai.stableClass,ai.confidence);
    Serial.print("\r\n");
  }
}

// =========================================================
//  Intelligent text alerts
// =========================================================
void alertOut(const char* line){ logMsg(DBG_DATA,"%s",line); }

String fmtRange(float lo, float hi, uint8_t dp, const char* unit){
  return String(lo,(unsigned)dp)+" - "+String(hi,(unsigned)dp)+" "+unit;
}
String dbDelta(float d){ return (d>=0?"+":"")+String(d,1)+" dB"; }
String fmtBelow(float hi, uint8_t dp, const char* unit){ return "< "+String(hi,(unsigned)dp)+" "+unit; }

enum ParamId : uint16_t { P_VIB=1, P_VIBRES=2, P_CREST=4, P_SLVL=8, P_SHF=16, P_SLF=32, P_STONE=64, P_IMP=128,
                          P_CUR=256, P_RIPPLE=512, P_MT=1024, P_RESID=2048, P_AIRT=4096, P_HUM=8192 };

void addParams(Alert &a, uint16_t mask){
  uint8_t op=opCtx;
  if((mask&P_VIB)&&mpuOnline){
    float hi=blVib.ready?blVib.mean+3*baselineSd(blVib,0.01f):VIB_WATCH_G;
    alertAddParam(a,"Vibration RMS",String(vibrationRmsG,3)+" g",fmtBelow(min(hi,VIB_WATCH_G),3,"g"),vibHigh);
  }
  if((mask&P_VIBRES)&&phys.vibReady)
    alertAddParam(a,"Vib vs load model",(phys.vibResidZ>=0?"+":"")+String(phys.vibResidZ,1)+" sd","-3 - +3 sd",phys.vibResidZ>3);
  if((mask&P_CREST)&&mpuOnline)
    alertAddParam(a,"Vib crest factor",String(vibCrest,1),"2.0 - 3.5",vibCrest>5.0f||vibCrest<1.6f);
  if(snd.baselineReady&&trustSnd>=50){
    if(mask&P_SLVL){
      float sd=soundBaselineSd(op,SND_BANDS);
      alertAddParam(a,"Sound level",dbDelta(snd.levelDb-soundBaselineMean(op,SND_BANDS)),"+/- "+String(3*sd,1)+" dB",snd.zLevel>SND_Z_ANOM);
    }
    if(mask&P_SHF){
      float sd=soundBaselineSd(op,SND_BANDS+1);
      alertAddParam(a,"Sound 1-4 kHz",dbDelta(snd.hfDb-soundBaselineMean(op,SND_BANDS+1)),"+/- "+String(3*sd,1)+" dB",snd.zHF>SND_Z_ANOM);
    }
    if(mask&P_SLF){
      float sd=soundBaselineSd(op,SND_BANDS+2);
      alertAddParam(a,"Sound 60-500 Hz",dbDelta(snd.lfDb-soundBaselineMean(op,SND_BANDS+2)),"+/- "+String(3*sd,1)+" dB",snd.zLF>SND_Z_ANOM);
    }
    if(mask&P_STONE)
      alertAddParam(a,"Dominant tone",String((int)snd.peakHz)+" Hz +"+String(snd.tonalDelta,0)+"dB","< +6 dB vs normal",snd.tonalDelta>=6.0f);
  }
  if(mask&P_IMP)
    alertAddParam(a,"Impacts per second",String(snd.impulseAvg,1)+" /s","< "+String(snd.impulseAvg-snd.impulseDelta+1.5f,1)+" /s",snd.impulseDelta>=1.5f);
  if((mask&P_CUR)&&cur.online){
    String nr=blCur[op].ready?fmtRange(max(0.0f,blCur[op].mean-3*baselineSd(blCur[op],0.03f)),blCur[op].mean+3*baselineSd(blCur[op],0.03f),2,"A")
                             :fmtBelow(CUR_WATCH_X*CUR_RATED_A,2,"A");
    alertAddParam(a,"Motor current",String(cur.ampsAvg,2)+" A",nr,curHigh);
  }
  if((mask&P_RIPPLE)&&cur.online)
    alertAddParam(a,"Current ripple",String(cur.rippleCv*100,0)+" %","< 30 %",cur.rippleCv>0.3f);
  if((mask&P_MT)&&ds18.online)
    alertAddParam(a,"Motor temperature",String(ds18.tempC,1)+" C",fmtBelow(MOTOR_T_WATCH_C,0,"C"),ds18.tempC>MOTOR_T_WATCH_C);
  if((mask&P_RESID)&&phys.thermReady)
    alertAddParam(a,"Heat vs I^2 model",(phys.thermResidC>=0?"+":"")+String(phys.thermResidC,1)+" C",fmtBelow(THERM_RESID_WATCH,0,"C"),phys.thermResidC>THERM_RESID_WATCH);
  else if((mask&P_RESID)&&ds18.online&&isfinite(phys.riseC))
    alertAddParam(a,"Rise over ambient",String(phys.riseC,1)+" C","model learning",false);
  if((mask&P_AIRT)&&dhtOnline&&isfinite(temperatureC))
    alertAddParam(a,"Air temperature",String(temperatureC,1)+" C",fmtBelow(TEMP_WATCH_C,0,"C"),temperatureC>TEMP_WATCH_C);
  if((mask&P_HUM)&&dhtOnline&&isfinite(dewPointC))
    alertAddParam(a,"Dew-point margin",String(temperatureC-dewPointC,1)+" C","> "+String(DEW_MARGIN_C,0)+" C",(temperatureC-dewPointC)<DEW_MARGIN_C);
}

uint16_t classParams(uint8_t c){
  switch(c){
    case AI_IMBALANCE:  return P_VIB|P_VIBRES|P_CREST|P_SLF|P_CUR|P_RIPPLE;
    case AI_BEARING:    return P_SHF|P_SLVL|P_VIB|P_CREST|P_RESID|P_MT|P_CUR;
    case AI_FRICTION:   return P_CUR|P_RIPPLE|P_RESID|P_MT|P_STONE|P_SHF|P_VIB;
    case AI_ELECTRICAL: return P_CUR|P_MT|P_RESID|P_VIB|P_SLF|P_AIRT;
    case AI_OVERHEAT:   return P_MT|P_RESID|P_AIRT|P_CUR|P_VIB;
    case AI_RATTLE:     return P_IMP|P_CREST|P_VIB|P_SLF|P_SLVL;
    case AI_EXTERNAL:   return P_SLVL|P_SHF|P_SLF|P_VIB|P_CUR;
    default:            return P_VIB|P_SLVL|P_SHF|P_CUR|P_MT|P_RESID|P_AIRT;
  }
}

void fillAiLines(Alert &a){
  char ev[32];
  // runner-up class for context
  uint8_t second=ai.stableClass==0?1:0;
  for(uint8_t c=0;c<AI_N_CLASSES;c++) if(c!=ai.stableClass&&ai.probs[c]>ai.probs[second]) second=c;
  snprintf(a.ai,sizeof a.ai,"%s p=%u%% votes %u/%u (next: %s %u%%)",aiClassName(ai.stableClass),
           (unsigned)lroundf(ai.stableProb*100),ai.agree,AI_HISTORY,AI_CLASS_NAMES[second],(unsigned)lroundf(ai.probs[second]*100));
  snprintf(a.xcheck,sizeof a.xcheck,"%s: %s | %s",ai.corroborated?"CONFIRMED":"UNCONFIRMED",aiEvidenceText(ai.evidence,ev,sizeof ev),xcVerdict);
  a.confidence=ai.confidence;
}

const uint8_t AK_SLOTS=40;
uint8_t  condS[AK_SLOTS];           // consecutive seconds a condition held
uint32_t lastTrueS[AK_SLOTS];

// Returns true when the condition has held for `need` seconds (debounce)
bool condHeld(uint16_t key, bool cond, uint8_t need, uint32_t nowS){
  if(key>=AK_SLOTS) return false;
  if(cond){ if(condS[key]<255) condS[key]++; }
  else condS[key]=0;
  if(cond&&condS[key]>=need){ lastTrueS[key]=nowS; return true; }
  return false;
}

void tagTest(Alert& a);
void sensorFaultAlert(uint16_t key, bool cond, const char* title, uint8_t trust, uint32_t now){
  if(!condHeld(key,cond,5,now/1000UL)) return;
  Alert a; alertInit(a,key,trust==0?SEV_WARNING:SEV_WATCH,title);
  snprintf(a.xcheck,sizeof a.xcheck,"CM-SSD: %s",xcVerdict);
  a.confidence=100-trust/2;
  addParams(a,P_VIB|P_SLVL|P_CUR|P_MT|P_AIRT);
  if(curTest&&(key==AK_SF_CUR||key==AK_SF_CUR_DISAGREE)) tagTest(a);   // simulated sensor fault
  alertRaise(a,now,alertOut);
}

// Alerts raised while the test motor excites the rig are tagged and kept apart
void tagTest(Alert& a){
  if(!testCtx()&&!curTest) return;
  a.test=true;
  char t[sizeof a.title]; snprintf(t,sizeof t,"[TEST] %s",a.title); strncpy(a.title,t,sizeof a.title-1);
}

void evaluateAlerts(uint32_t now){
  const uint32_t nowS=now/1000UL;
  if(demoScenario) return;              // synthetic injection must not create real alerts
  // While the rig settles after a motor change only sensor faults and critical
  // safety limits are evaluated (start/stop transients are not faults)
  const bool settling=ctxSettling(now);
  // ---- 1. AI diagnosis (already voted over 8 s) ----
  uint8_t c=ai.stableClass;
  bool aiFault=(c!=AI_NORMAL&&c!=AI_EXTERNAL);
  if(condHeld(AK_AI_BASE+c,c!=AI_NORMAL&&c!=AI_EXTERNAL&&!settling,1,nowS)){
    AlertSeverity sv=SEV_INFO;
    if(aiFault){
      sv=(ai.corroborated&&ai.confidence>=60)?SEV_WARNING:SEV_WATCH;
      if(ai.corroborated&&healthStatus=="CRITICAL") sv=SEV_CRITICAL;
    }
    String t=String(aiClassName(c))+(aiFault&&!ai.corroborated?" ?":"");
    Alert a; alertInit(a,AK_AI_BASE+c,sv,t.c_str());
    fillAiLines(a); addParams(a,classParams(c)); tagTest(a);
    alertRaise(a,now,alertOut);
  }
  if(condHeld(AK_UNKNOWN,ai.unknown&&!settling,3,nowS)){
    Alert a; alertInit(a,AK_UNKNOWN,SEV_WATCH,"UNCLASSIFIED ANOMALY");
    fillAiLines(a);
    snprintf(a.ai,sizeof a.ai,"no trained class fits; novelty %.1f sd from healthy",ai.novelty);
    a.confidence=(uint8_t)clampf(ai.novelty*8,0,90);
    addParams(a,classParams(AI_NORMAL)); tagTest(a);
    alertRaise(a,now,alertOut);
  }
  // ---- 2. Absolute safety limits (raised even if the AI says normal) ----
  bool aiActive=aiFault&&ai.corroborated;
  struct { uint16_t key; bool warn, crit; const char* title; uint16_t params; } th[]={
    {AK_TH_VIB,    mpuOnline&&trustVib>=40&&vibAbs()>VIB_WARN_G, vibAbs()>0.60f, "VIBRATION LIMIT EXCEEDED", P_VIB|P_VIBRES|P_CREST|P_SLVL|P_CUR},
    {AK_TH_AIRT,   dhtOnline&&trustTemp>=40&&temperatureC>TEMP_WARN_C, temperatureC>65.0f, "AIR TEMPERATURE HIGH", P_AIRT|P_MT|P_CUR|P_HUM},
    {AK_TH_CURRENT,curUsable()&&cur.ampsAvg>CUR_WARN_X*CUR_RATED_A, cur.ampsAvg>CUR_CRIT_X*CUR_RATED_A, "MOTOR OVERCURRENT", P_CUR|P_RIPPLE|P_MT|P_RESID|P_VIB},
    {AK_TH_MOTORT, ds18Usable()&&ds18.tempC>MOTOR_T_WARN_C, ds18.tempC>MOTOR_T_CRIT_C, "MOTOR OVER-TEMPERATURE", P_MT|P_RESID|P_CUR|P_AIRT},
    {AK_TH_SOUND,  !testCtx()&&sclsMechanical()&&trustSnd>=40&&acousticIndex>75&&(vibHigh||curHigh), !testCtx()&&sclsMechanical()&&acousticIndex>90, "ABNORMAL MACHINE NOISE", P_SLVL|P_SHF|P_SLF|P_STONE|P_VIB|P_CUR},
  };
  for(auto &t:th){
    if(!condHeld(t.key,t.warn,3,nowS)) continue;
    if(aiActive&&!t.crit) continue;     // the AI alert already explains it
    if(settling&&!t.crit) continue;
    Alert a; alertInit(a,t.key,t.crit?SEV_CRITICAL:SEV_WARNING,t.title);
    fillAiLines(a); a.confidence=fusionConfidence;
    addParams(a,t.params); tagTest(a);
    alertRaise(a,now,alertOut);
  }
  // ---- 2b. Predicted limit crossings (time-to-limit forecasts) ----
  static const uint16_t fcParams[FC_N]={P_MT|P_RESID|P_CUR|P_AIRT, P_CUR|P_RIPPLE|P_MT|P_VIB, P_VIB|P_VIBRES|P_CREST|P_SLVL, P_AIRT|P_MT|P_HUM};
  for(uint8_t i=0;i<FC_N;i++){
    const Forecast& f=fc[i];
    bool soon=f.valid&&isfinite(f.etaMin)&&f.etaMin>0&&f.etaMin<=30.0f&&f.r2>=0.6f&&f.value>=0.5f*f.limit&&!settling;
    if(!condHeld(AK_PREDICT_BASE+i,soon,10,nowS)) continue;
    char title[40]; snprintf(title,sizeof title,"PREDICTED: %s LIMIT",i==FC_MOTOR_T?"MOTOR TEMP":i==FC_CURRENT?"CURRENT":i==FC_VIB?"VIBRATION":"AIR TEMP");
    Alert a; alertInit(a,AK_PREDICT_BASE+i,f.etaMin<5.0f?SEV_WARNING:SEV_WATCH,title);
    snprintf(a.ai,sizeof a.ai,"trend %+.3f %s/min reaches %.2f %s in ~%.0f min (fit R2 %.2f)",f.slopePerMin,f.unit,f.limit,f.unit,f.etaMin,f.r2);
    snprintf(a.xcheck,sizeof a.xcheck,"Forecast over the last %u s of data",f.n);
    a.confidence=(uint8_t)clampf(f.r2*100.0f*min(1.0f,f.n/(float)FC_WINDOW),0,95);
    alertAddParam(a,f.name,String(f.value,f.unit[0]=='g'?3:1)+" "+f.unit,"< "+String(f.limit,f.unit[0]=='g'?2:1)+" "+f.unit,false);
    alertAddParam(a,"Trend",String(f.slopePerMin,3)+" /min","~0 (steady)",true);
    alertAddParam(a,"Time to limit",String(f.etaMin,0)+" min","> 30 min",true);
    addParams(a,fcParams[i]); tagTest(a);
    alertRaise(a,now,alertOut);
  }
  bool humid=dhtOnline&&isfinite(dewPointC)&&(temperatureC-dewPointC)<DEW_MARGIN_C;
  if(condHeld(AK_TH_DEW,humid,30,nowS)){
    Alert a; alertInit(a,AK_TH_DEW,SEV_WATCH,"CONDENSATION RISK");
    a.confidence=trustTemp; addParams(a,P_HUM|P_AIRT);
    alertRaise(a,now,alertOut);
  }
  // ---- 3. Sensor faults (CM-SSD): the device checks itself first ----
  sensorFaultAlert(AK_SF_MPU, mpuOnline?(trustVib<50):false, !strcmp(xcVerdict,"IMU SUSPECT")?"VIBRATION SENSOR SUSPECT":"MPU6050 SENSOR FAULT", trustVib, now);
  sensorFaultAlert(AK_SF_DHT, dhtReadsOk>0&&trustTemp<50, "DHT22 SENSOR FAULT", trustTemp, now);
  sensorFaultAlert(AK_SF_SND, trustSnd<50, "KY-038 MICROPHONE FAULT", trustSnd, now);
  sensorFaultAlert(AK_SF_CUR, cur.fitted&&cur.trust<50&&curDisagreeS<20, "CURRENT SENSOR FAULT", cur.trust, now);
  sensorFaultAlert(AK_SF_CUR_DISAGREE, curDisagreeS>=20, "CURRENT SENSOR DISAGREES", cur.trust, now);
  sensorFaultAlert(AK_SF_DS18, ds18.everSeen&&ds18.trust<50, "DS18B20 SENSOR FAULT", ds18.trust, now);
  sensorFaultAlert(AK_SF_DS18_DECOUPLED, phys.probeDecoupled, "DS18B20 NOT ON MOTOR", 40, now);
  sensorFaultAlert(AK_SF_BARO, baro.everSeen&&baro.trust<50, "BMP280 SENSOR FAULT", baro.trust, now);
  sensorFaultAlert(AK_SF_TEMP_DISAGREE, strstr(tempVote,"OUTVOTED")||strstr(tempVote,"DISAGREE"), "TEMPERATURE SENSORS DISAGREE", 50, now);
  // ---- 4. LifeTrace slow degradation ----
  if(condHeld(AK_LIFETRACE,ltp.refRuns>=LT_REF_RUNS&&ltp.degradation>=50,1,nowS)){
    Alert a; alertInit(a,AK_LIFETRACE,ltp.degradation>=75?SEV_WARNING:SEV_WATCH,"GRADUAL DEGRADATION TREND");
    snprintf(a.ai,sizeof a.ai,"LifeTrace %.0f%% drift, worst: %s",ltp.degradation,lt.worst);
    snprintf(a.xcheck,sizeof a.xcheck,"%lu runs vs %u-run healthy reference",(unsigned long)ltp.runs,LT_REF_RUNS);
    a.confidence=(uint8_t)min(95.0f,ltp.degradation);
    for(uint8_t i=1;i<LT_FEAT;i++)
      if(isfinite(lt.last[i])&&ltp.refN[i]>=5)
        alertAddParam(a,ltFeatureName(i),String(lt.last[i],2),"ref "+String(ltp.refMean[i],2),fabsf(lt.lastZ[i])>3);
    alertRaise(a,now,alertOut);
  }
  // ---- 5. Mechanical sound (KY-038 classifier), verified by vibration / current ----
  {
    bool vibAvail=mpuOnline&&trustVib>=50, curAvail=curUsable();
    bool vibEv=vibAvail&&(vibHigh||vibZ>2.0f), curEv=curAvail&&(curHigh||curZ>2.0f);
    bool corr=vibEv||curEv;
    sclsNoteCorroboration(corr);
    static uint32_t cooldownUntil=0; static bool was=false;
    // Corroborated -> WARNING. No vibration/current sensor fitted at all -> WATCH only,
    // and only for a confident, persistent pattern. Sensors fitted but quiet -> no alert.
    bool cond=scls.mechConfirmed&&!settling&&nowS>=cooldownUntil&&(corr||(!vibAvail&&!curAvail&&scls.conf>=80));
    if(was&&!cond) cooldownUntil=nowS+60;                 // cooldown: no re-trigger for 60 s
    was=cond;
    if(condHeld(AK_ACOUSTIC,cond,corr?3:10,nowS)){
      Alert a; alertInit(a,AK_ACOUSTIC,corr?SEV_WARNING:SEV_WATCH,corr?"MECHANICAL SOUND + VIBRATION":"MECHANICAL SOUND (UNVERIFIED)");
      snprintf(a.ai,sizeof a.ai,"sound classifier: MECHANICAL %u%% (%u/6 windows), peak %.0f Hz",scls.conf,scls.mechVotes,snd.peakHz);
      snprintf(a.xcheck,sizeof a.xcheck,"%s",corr?(vibEv&&curEv?"confirmed by vibration and current":vibEv?"confirmed by vibration":"confirmed by motor current")
                                                 :"no vibration/current sensor fitted - not verified");
      a.confidence=corr?scls.conf:(uint8_t)min<int>(scls.conf,60);
      alertAddParam(a,"Sound category",String(sclsName(scls.cat)).substring(0,14),"NORMAL",true);
      alertAddParam(a,"Dominant frequency",String((int)snd.peakHz)+" Hz","no new tone",snd.tonalDelta>=6.0f);
      addParams(a,P_SLVL|P_SHF|P_VIB|P_CUR|P_CREST); tagTest(a);
      alertRaise(a,now,alertOut);
    }
  }
  // ---- Resolve alerts whose condition has been clear for 10 s ----
  uint16_t keys[AK_SLOTS]; uint8_t n=0;
  for(uint16_t k=0;k<AK_SLOTS;k++) if(lastTrueS[k]&&nowS-lastTrueS[k]<=10) keys[n++]=k;
  alertResolveMissing(keys,n,now,alertOut);
}

void recordTrendSample(){
  vibHistory[historyHead]=mpuOnline?vibrationRmsG:NAN;
  tempHistory[historyHead]=(dhtOnline&&isfinite(temperatureC))?temperatureC:NAN;
  healthHistory[historyHead]=healthScore;
  historyHead=(historyHead+1)%TREND_N;
  if(historyCount<TREND_N) historyCount++;
}

void recordCsvSample(){
  bool tOk=dhtOnline&&isfinite(temperatureC);
  csvBuf[csvHead]={millis()/1000UL, vibrationRmsG, temperatureC, humidityPct,
                   (float)acousticIndex, healthScore, fusionConfidence, mpuOnline, tOk};
  csvHead=(csvHead+1)%CSV_ROWS;
  if(csvCount<CSV_ROWS) csvCount++;
}

float temperatureSlopePerMin(){
  const uint8_t span=30;
  if(historyCount<=span) return 0;
  float a=tempHistory[(historyHead+TREND_N-1-span)%TREND_N];
  float b=tempHistory[(historyHead+TREND_N-1)%TREND_N];
  return (isfinite(a)&&isfinite(b))?(b-a)*(60.0f/span):0;
}

// =========================================================
//  Scenario helpers
// =========================================================
const char* scenarioName(uint8_t s){
  switch(s){
    case 1: return "VIBRATION EVENT";
    case 2: return "THERMAL EVENT";
    case 3: return "ACOUSTIC EVENT";
    case 4: return "MULTI-SENSOR EVENT";
    case 5: return "SENSOR FAULT (CM-SSD)";
    default:return "LIVE BASELINE";
  }
}
const char* scenarioDesc(uint8_t s){
  switch(s){
    case 1: return "Elevated vibration signature. Check mounting and balance.";
    case 2: return "Rising thermal stress. Review cooling and mechanical load.";
    case 3: return "Abnormal acoustic activity without vibration support: ambient noise is suspected first.";
    case 4: return "Combined anomaly. Demonstrates escalation workflow.";
    case 5: return "IMU reports vibration but the mic is quiet: the sensor is flagged, not the lift.";
    default:return "No fault injected. Using connected physical sensors.";
  }
}
float displayedHealthScore(){
  static const float demo[SCENARIO_COUNT]={100.0f,58.0f,64.0f,71.0f,29.0f,82.0f};
  return demoScenario?demo[demoScenario]:healthScore;
}
String displayedHealthStatus(){
  if(!demoScenario) return healthStatus;
  if(demoScenario==4) return "CRITICAL";
  if(demoScenario==1) return "WARNING";
  return "WATCH";
}
String displayedHealthMessage(){
  if(!demoScenario) return healthMessage;
  return String("SIMULATION - ")+scenarioDesc(demoScenario);
}
const char* displayedVerdict(){
  static const char* v[SCENARIO_COUNT]={"","SINGLE CHANNEL","THERMAL ONLY","AMBIENT NOISE?","CORROBORATED ANOMALY","SENSOR FAULT"};
  return demoScenario?v[demoScenario]:xcVerdict;
}
String displayedXcDetail(){
  static const char* d[SCENARIO_COUNT]={"",
    "Vibration elevated, acoustic inconclusive. Keep observing the trend.",
    "Temperature rising with no mechanical activity: check ambient heat/placement.",
    "Acoustic rise without vibration: likely external noise, not the machine.",
    "Vibration and acoustic rise together: likely a real mechanical source.",
    "Untrusted: MPU6050 disagrees with acoustic channel. Verify mounting first."};
  return demoScenario?String(d[demoScenario]):xcDetail;
}
uint8_t displayedConfidence(){
  static const uint8_t c[SCENARIO_COUNT]={0,72,80,62,94,35};
  return demoScenario?c[demoScenario]:fusionConfidence;
}
uint16_t statusColor(const String &s){
  if(s=="NORMAL")  return C_GREEN;
  if(s=="WATCH")   return C_AMBER;
  if(s=="WARNING"||s=="CRITICAL") return C_RED;
  return C_MUTED;
}
uint16_t verdictColor(const char* v){
  if(!strcmp(v,"CONSISTENT")) return C_GREEN;
  if(!strcmp(v,"CORROBORATED ANOMALY")) return C_RED;
  if(!strcmp(v,"STARTING")||!strcmp(v,"LOW COVERAGE")) return C_MUTED;
  return C_AMBER;
}
uint16_t trustColor(uint8_t t){ return t>=80?C_GREEN:(t>=50?C_AMBER:C_RED); }

void setPage(uint8_t p){ currentPage=p%PAGE_COUNT; needFullDraw=true; }
void nextScenario(){
  demoScenario=(demoScenario+1)%SCENARIO_COUNT;
  setPage(PG_SCENARIO);
  logMsg(DBG_INFO,"Scenario -> %u %s",demoScenario,scenarioName(demoScenario));
}

// =========================================================
//  Web server helpers
// =========================================================
String jsonBool(bool v){ return v?"true":"false"; }
String jsonFloat(float v, unsigned int dp=2){
  if(!isfinite(v)) return "null";
  return String(v,dp);
}
String jsonStr(const String &s){
  String o; o.reserve(s.length()+2); o+='"';
  for(size_t i=0;i<s.length();i++){
    char c=s[i];
    if(c=='"'||c=='\\'){ o+='\\'; o+=c; }
    else if((uint8_t)c<0x20) o+=' ';
    else o+=c;
  }
  o+='"'; return o;
}
void sendWithCors(int code, const char* type, const String& body){
  server.sendHeader("Access-Control-Allow-Origin","*");
  server.sendHeader("Cache-Control","no-store");
  server.send(code,type,body);
}

// Test-rig motor state (fields shared by /api and /motor)
String motorJson(){
  String j="\"motor_on\":"+jsonBool(motor.on)+",\"motor_speed_pct\":"+String(motor.speedPct)+",\"motor_duty_pct\":"+jsonFloat(motor.dutyPct,1);
  j+=",\"motor_target_duty_pct\":"+jsonFloat(motor.targetDuty,1)+",\"motor_dir\":"+String(motor.reverse?"\"REV\"":"\"FWD\"");
  j+=",\"motor_ramping\":"+jsonBool(motor.ramping)+",\"motor_pwm_hz\":"+String(MOTOR_PWM_HZ)+",\"motor_pwm_ok\":"+jsonBool(motor.pwmOk);
  j+=",\"motor_run_s\":"+String(motor.on?(millis()-motor.onSinceMs)/1000UL:0)+",\"motor_starts\":"+String(motor.starts);
  j+=",\"motor_min_duty\":"+String(MOTOR_MIN_DUTY)+",\"motor_max_run_min\":"+String(MOTOR_MAX_RUN_MS/60000UL)+",\"motor_source\":"+jsonStr(motor.lastSource);
  return j;
}

String buildApiJson(){
  bool tempValid=dhtOnline&&isfinite(temperatureC);
  uint8_t coverage=(uint8_t)roundf((channelsOnline/3.0f)*100.0f);
  String j; j.reserve(6000);
  j="{";
  j+="\"project\":\"AeroShaft AI\",\"mode\":\"PROTOTYPE\",\"firmware\":\"" FW_VERSION "\",";
  j+="\"ip\":"+jsonStr(WiFi.softAPIP().toString())+",";
  j+="\"uptime_s\":"+String(millis()/1000UL)+",";
  j+="\"mpu_online\":"+jsonBool(mpuOnline)+",\"mpu_address\":"+String(mpuAddress)+",";
  j+="\"ax_g\":"+jsonFloat(axG)+",\"ay_g\":"+jsonFloat(ayG)+",\"az_g\":"+jsonFloat(azG)+",";
  j+="\"gravity_g\":"+jsonFloat(gravityMeanG,3)+",\"vibration_rms_g\":"+jsonFloat(vibrationRmsG,4)+",";
  j+="\"temp_online\":"+jsonBool(tempValid)+",\"temperature_c\":"+jsonFloat(temperatureC,1)+",";
  j+="\"humidity_pct\":"+jsonFloat(humidityPct,1)+",\"dew_point_c\":"+jsonFloat(dewPointC,1)+",";
  j+="\"temp_slope_c_per_min\":"+jsonFloat(tempSlopeCpm,2)+",";
  j+="\"sound_peak_to_peak\":"+String(acousticP2P)+",\"sound_index\":"+String(acousticIndex)+",";
  j+="\"sound_rms\":"+jsonFloat(acousticRms,1)+",\"sound_bias\":"+jsonFloat(acousticBias,0)+",\"sound_floor\":"+jsonFloat(acousticFloor,1)+",";
  // current_sim_a keeps its name for dashboard compatibility; it carries the
  // measured value whenever the current sensor is online
  j+="\"current_sim_a\":"+jsonFloat(displayCurrentA())+",\"current_is_simulated\":"+jsonBool(!cur.online)+",";
  j+="\"lift_state\":"+jsonStr(liftState)+",\"lift_position_m\":"+jsonFloat(liftPositionM,1)+",";
  j+="\"floor\":"+String(liftFloor)+",\"lift_phase_pct\":"+jsonFloat(liftPhasePct,1)+",";
  j+="\"health_score\":"+jsonFloat(displayedHealthScore(),1)+",\"health_status\":"+jsonStr(displayedHealthStatus())+",";
  j+="\"measured_health_score\":"+jsonFloat(healthScore,1)+",\"measured_health_status\":"+jsonStr(healthStatus)+",";
  j+="\"health_message\":"+jsonStr(displayedHealthMessage())+",\"coverage_pct\":"+String(coverage)+",";
  j+="\"online_sensors\":"+String(channelsOnline)+",\"leading_risk\":"+jsonStr(leadingRisk)+",";
  j+="\"insight_title\":"+jsonStr(demoScenario?String("DEMO: ")+scenarioName(demoScenario):insightTitle)+",";
  j+="\"insight_text\":"+jsonStr(demoScenario?String(scenarioDesc(demoScenario)):insightText)+",";
  j+="\"xc_verdict\":"+jsonStr(displayedVerdict())+",\"xc_detail\":"+jsonStr(displayedXcDetail())+",";
  j+="\"confidence_pct\":"+String(displayedConfidence())+",";
  j+="\"trust_mpu\":"+String(trustVib)+",\"trust_temp\":"+String(trustTemp)+",\"trust_sound\":"+String(trustSnd)+",";
  j+="\"fault_mpu\":"+jsonStr(mpuFault)+",\"fault_temp\":"+jsonStr(dhtFault)+",\"fault_sound\":"+jsonStr(sndFault)+",";
  j+="\"vib_z\":"+jsonFloat(vibZ,2)+",\"sound_z\":"+jsonFloat(sndZ,2)+",\"temp_z\":"+jsonFloat(tempZ,2)+",";
  j+="\"baseline_ready\":"+jsonBool(blSnd.ready)+",\"baseline_progress_pct\":"+String(min(100,(int)(blSnd.n*100/BASELINE_WARMUP_S)))+",";
  j+="\"demo_scenario\":"+String(demoScenario)+",\"demo_scenario_name\":"+jsonStr(scenarioName(demoScenario))+",";
  j+="\"demo_injection_active\":"+jsonBool(demoScenario!=0)+",";
  j+="\"tft_page\":"+String(currentPage)+",\"tft_page_count\":"+String((int)PAGE_COUNT)+",";
  j+="\"ble_connected\":"+jsonBool(bleConnected)+",\"ble_name\":\"" BLE_NAME "\",";
  j+="\"touch_ok\":"+jsonBool(!touchFault)+",\"touch_taps\":"+String(touchTaps)+",";
  j+="\"error_count\":"+String(errTotal)+",\"last_error\":"+jsonStr(lastErrorText())+",";
  // ---- v3.0 extended sensors ----
  j+="\"current_online\":"+jsonBool(cur.online)+",\"current_a\":"+jsonFloat(cur.ampsAvg,3)+",\"current_peak_a\":"+jsonFloat(cur.peakA,3)+",";
  j+="\"current_ripple_pct\":"+jsonFloat(cur.rippleCv*100,1)+",\"current_z\":"+jsonFloat(curZ,2)+",\"motor_running\":"+jsonBool(cur.running)+",";
  j+="\"current_rated_a\":"+jsonFloat(CUR_RATED_A,2)+",\"trust_current\":"+String(cur.trust)+",\"fault_current\":"+jsonStr(cur.fault)+",\"motor_runs\":"+String(cur.runCount)+",";
  j+="\"ds18_online\":"+jsonBool(ds18.online)+",\"motor_temp_c\":"+jsonFloat(ds18.tempC,2)+",\"motor_temp_slope\":"+jsonFloat(motorSlopeCpm,2)+",";
  j+="\"trust_ds18\":"+String(ds18.trust)+",\"fault_ds18\":"+jsonStr(ds18.fault)+",";
  j+="\"bmp_online\":"+jsonBool(baro.online)+",\"bmp_address\":"+String(baro.addr)+",\"pressure_hpa\":"+jsonFloat(baro.pressurePa/100.0f,2)+",";
  j+="\"bmp_temp_c\":"+jsonFloat(baro.tempC,1)+",\"altitude_rel_m\":"+jsonFloat(baro.altRelM,2)+",\"vertical_speed_ms\":"+jsonFloat(baro.vSpeedMs,2)+",";
  j+="\"trust_bmp\":"+String(trustTempBaro)+",\"fault_bmp\":"+jsonStr(baro.fault)+",\"temp_vote\":"+jsonStr(tempVote)+",";
  // ---- acoustic FFT ----
  j+="\"sound_class\":"+jsonStr(soundClassName(snd.cls))+",\"sound_level_db\":"+jsonFloat(snd.levelDb,1)+",";
  j+="\"sound_peak_hz\":"+jsonFloat(snd.peakHz,0)+",\"sound_tonal_db\":"+jsonFloat(snd.tonalDb,1)+",\"sound_flatness\":"+jsonFloat(snd.flatness,3)+",";
  j+="\"sound_z_hf\":"+jsonFloat(snd.zHF,2)+",\"sound_z_lf\":"+jsonFloat(snd.zLF,2)+",\"sound_persist\":"+String(snd.persist)+",";
  j+="\"sound_impulses_rejected\":"+String(snd.transientsTotal)+",\"sound_impulse_rate\":"+jsonFloat(snd.impulseAvg,2)+",";
  // ---- sound classifier (music / speech / environment / impact vs mechanical) ----
  j+="\"sound_cat\":"+jsonStr(sclsName(scls.cat))+",\"sound_cat_id\":"+String(scls.cat)+",\"sound_cat_conf\":"+String(scls.conf)+",";
  j+="\"sound_raw_cat\":"+jsonStr(sclsName(scls.rawCat))+",\"sound_active\":"+jsonBool(scls.active)+",\"sound_act_db\":"+jsonFloat(snd.actDb,1)+",";
  j+="\"sound_bg_db\":"+jsonFloat(snd.bgDb,1)+",\"sound_mech_confirmed\":"+jsonBool(scls.mechConfirmed)+",\"sound_mech_votes\":"+String(scls.mechVotes)+",";
  j+="\"sound_test_name\":"+jsonStr(sndTestName(sndInject))+",\"sound_cat_probs\":[";
  for(uint8_t c=0;c<6;c++){ if(c) j+=","; j+=jsonFloat(scls.probs[c]*100,1); }
  j+="],\"sound_stats\":{\"secs\":[";
  for(uint8_t c=0;c<SCAT_N;c++){ if(c) j+=","; j+=String(scls.secs[c]); }
  j+="],\"events\":[";
  for(uint8_t c=0;c<SCAT_N;c++){ if(c) j+=","; j+=String(scls.events[c]); }
  j+="],\"active_s\":"+String(scls.activeSecs)+",\"legacy_flagged_s\":"+String(scls.legacyFlagged)+",\"legacy_suppressed_s\":"+String(scls.legacySuppressed);
  j+=",\"mech_confirmed_s\":"+String(scls.mechConfirmedSecs)+",\"mech_corroborated_s\":"+String(scls.mechCorroboratedSecs)+",\"mech_uncorroborated_s\":"+String(scls.mechUncorroboratedSecs)+"},";
  j+="\"sound_model\":"+jsonStr(sclsModelInfo())+",\"sound_infer_us\":"+String(scls.inferUs)+",";
  j+="\"sound_fft_baseline_ready\":"+jsonBool(snd.baselineReady)+",\"adc_dma\":"+jsonBool(adcStreamActive())+",\"spectrum_db\":[";
  for(uint8_t i=0;i<SND_SPEC_BARS;i++){ if(i) j+=","; j+=jsonFloat(snd.specDb[i],1); }
  j+="],";
  // ---- physics / lifetrace / AI ----
  j+="\"phys_vib_ready\":"+jsonBool(phys.vibReady)+",\"phys_vib_resid_z\":"+jsonFloat(phys.vibResidZ,2)+",";
  j+="\"phys_therm_ready\":"+jsonBool(phys.thermReady)+",\"motor_rise_c\":"+jsonFloat(phys.riseC,1)+",\"motor_rise_expected_c\":"+jsonFloat(phys.riseExpC,1)+",\"therm_resid_c\":"+jsonFloat(phys.thermResidC,1)+",";
  j+="\"lifetrace_runs\":"+String(ltp.runs)+",\"lifetrace_ref_runs\":"+String(ltp.refRuns)+",\"degradation_pct\":"+jsonFloat(ltp.degradation,1)+",";
  j+="\"degradation_worst\":"+jsonStr(lt.worst?lt.worst:"-")+",\"runs_to_limit\":"+jsonFloat(lt.runsToLimit,0)+",";
  char ev[32];
  j+="\"ai_class\":"+jsonStr(aiClassName(ai.stableClass))+",\"ai_class_id\":"+String(ai.stableClass)+",\"ai_confidence_pct\":"+String(ai.confidence)+",";
  j+="\"ai_raw_class\":"+jsonStr(aiClassName(ai.rawClass))+",\"ai_votes\":"+String(ai.agree)+",\"ai_corroborated\":"+jsonBool(ai.corroborated)+",";
  j+="\"ai_evidence\":"+jsonStr(aiEvidenceText(ai.evidence,ev,sizeof ev))+",\"ai_novelty\":"+jsonFloat(ai.novelty,1)+",\"ai_unknown\":"+jsonBool(ai.unknown)+",";
  j+="\"ai_infer_us\":"+String(ai.inferUs)+",\"ai_model\":"+jsonStr(AI_MODEL_INFO)+",\"ai_label\":"+String(aiLabel)+",\"ai_probs\":[";
  for(uint8_t c=0;c<AI_N_CLASSES;c++){ if(c) j+=","; j+=jsonFloat(ai.probs[c]*100,1); }
  j+="],\"ai_features\":[";
  for(uint8_t i=0;i<AI_N_FEATURES;i++){ if(i) j+=","; j+=jsonFloat(ai.feat[i],3); }
  j+="],\"sound_band_z\":[";
  for(uint8_t b=0;b<SND_BANDS;b++){ if(b) j+=","; j+=jsonFloat(snd.zBand[b],2); }
  j+="],";
  // learned "normal" ranges (for the dashboard and the assistant)
  uint8_t op=opCtx;
  j+="\"vib_base_g\":"+jsonFloat(blVib.ready?blVib.mean:NAN,4)+",\"vib_base_sd\":"+jsonFloat(blVib.ready?baselineSd(blVib,0.01f):NAN,4)+",";
  j+="\"cur_base_a\":"+jsonFloat(blCur[op].ready?blCur[op].mean:NAN,3)+",\"cur_base_sd\":"+jsonFloat(blCur[op].ready?baselineSd(blCur[op],0.03f):NAN,3)+",";
  j+="\"temp_base_c\":"+jsonFloat(blTemp.ready?blTemp.mean:NAN,1)+",\"sound_level_base_db\":"+jsonFloat(snd.baselineReady?soundBaselineMean(op,SND_BANDS):NAN,1)+",";
  j+="\"sound_baseline_n\":"+String(snd.baselineN)+",\"sound_crest\":"+jsonFloat(snd.crest,1)+",\"vib_crest\":"+jsonFloat(vibCrest,2)+",";
  j+="\"current_fitted\":"+jsonBool(cur.fitted)+",\"current_zero_mv\":"+jsonFloat(cur.zeroMv,0)+",\"current_pin_mv\":"+jsonFloat(cur.rawMeanMv,0)+",";
  j+="\"current_vcc_v\":"+jsonFloat(cur.vccV,2)+",\"current_sens_mv_a\":"+jsonFloat(cur.sensMvPerA,1)+",\"current_noise_a\":"+jsonFloat(cur.noiseA,3)+",";
  j+="\"current_dc_a\":"+jsonFloat(cur.ampsDc,3)+",\"current_start_a\":"+jsonFloat(cur.startPeakA,2)+",\"current_run_a\":"+jsonFloat(cur.runA,2)+",";
  j+="\"current_inrush_x\":"+jsonFloat(cur.inrushX,1)+",\"current_wiring\":"+jsonStr(cur.wiring==CUR_WIRE_DIRECT?"direct":"divider")+",\"current_hint\":"+jsonStr(cur.hint)+",";
  j+="\"current_test\":"+String(curTest)+",\"current_test_name\":"+jsonStr(curTestName(curTest))+",";
  j+="\"ds18_seen\":"+jsonBool(ds18.everSeen)+",\"bmp_seen\":"+jsonBool(baro.everSeen)+",";
  j+="\"heap_kb\":"+String(ESP.getFreeHeap()/1024)+",\"adc_overflows\":"+String(adcStreamOverflows())+",\"adc_restarts\":"+String(adcStreamRestarts())+",";
  j+="\"sound_test\":"+String(sndInject)+",\"fusion_agree\":"+jsonStr(tempVote)+",";
  const Alert* al=alertMostSevere();
  j+=motorJson()+",";
  // ---- predictive maintenance context ----
  uint32_t nowMs=millis();
  j+="\"op_ctx\":"+String(opCtx)+",\"op_ctx_name\":"+jsonStr(ctxName())+",\"test_mode\":"+jsonBool(testCtx())+",";
  j+="\"ctx_settling\":"+jsonBool(ctxSettling(nowMs))+",\"ctx_settle_s\":"+String(ctxSettling(nowMs)?(ctxSettleUntil-nowMs)/1000UL+1:0)+",";
  j+="\"ctx_baseline_ready\":"+jsonBool(blVib.ready&&snd.baselineReady)+",\"ctx_vib_baseline_n\":"+String(blVib.n)+",";
  j+="\"ai_inferences\":"+String(ai.inferences)+",\"forecasts\":[";
  for(uint8_t i=0;i<FC_N;i++){
    const Forecast& f=fc[i]; if(i) j+=",";
    j+="{\"name\":"+jsonStr(f.name)+",\"unit\":"+jsonStr(f.unit)+",\"valid\":"+jsonBool(f.valid)+",\"value\":"+jsonFloat(f.value,3)+",\"slope_per_min\":"+jsonFloat(f.slopePerMin,4);
    j+=",\"limit\":"+jsonFloat(f.limit,2)+",\"eta_min\":"+jsonFloat(f.etaMin,1)+",\"r2\":"+jsonFloat(f.r2,2)+",\"n\":"+String(f.n)+"}";
  }
  j+="],\"time_synced\":"+jsonBool(flogTimeSynced())+",\"epoch\":"+String(flogNow())+",\"boot_count\":"+String(bootCount)+",";
  j+="\"history_records\":"+String(flogCount())+",\"history_ok\":"+jsonBool(flogReady())+",";
  j+="\"alerts_active\":"+String(alertActiveCount())+",\"alerts_total\":"+String(alertTotal)+",";
  j+="\"alert_severity\":"+jsonStr(al?sevName(al->sev):"NONE")+",\"alert_title\":"+jsonStr(al?al->title:"")+",";
  j+="\"alert_action\":"+jsonStr(al?al->action:"")+"}";
  return j;
}
void handleApi(){ sendWithCors(200,"application/json; charset=utf-8",buildApiJson()); }

void handleAlerts(){ sendWithCors(200,"application/json; charset=utf-8",alertsJson()); }

// Static configuration: pins, limits, model description (fetched once by the dashboard)
String buildInfoJson(){
  String j; j.reserve(2200);
  j="{\"firmware\":\"" FW_VERSION "\",\"ap\":"+jsonStr(AP_SSID)+",\"ble\":\"" BLE_NAME "\",";
  j+="\"pins\":{\"mpu6050\":\"I2C SDA 8 / SCL 9 @0x68\",\"bmp280\":\"I2C SDA 8 / SCL 9 @0x76/0x77\",\"dht22\":\"GPIO 5\",";
  j+="\"ds18b20\":\"GPIO 17 (1-Wire, 4.7k pull-up)\",\"ky038\":\"GPIO 2 (ADC1 DMA 8 kHz)\",\"current\":\"GPIO 1 (ADC1 DMA, divider + 100k pull-down)\",";
  j+="\"tft\":\"SPI SCK 12 MOSI 11 MISO 13 CS 10 DC 14 RST 15 BL 6\",\"touch\":\"CS 16\",\"relay\":\"GPIO 4 locked LOW\"},";
  j+="\"limits\":{\"vib_watch_g\":"+String(VIB_WATCH_G,2)+",\"vib_warn_g\":"+String(VIB_WARN_G,2)+",\"vib_crit_g\":0.60,";
  j+="\"air_watch_c\":"+String(TEMP_WATCH_C,0)+",\"air_warn_c\":"+String(TEMP_WARN_C,0)+",\"air_crit_c\":65,";
  j+="\"motor_watch_c\":"+String(MOTOR_T_WATCH_C,0)+",\"motor_warn_c\":"+String(MOTOR_T_WARN_C,0)+",\"motor_crit_c\":"+String(MOTOR_T_CRIT_C,0)+",";
  j+="\"current_rated_a\":"+String(CUR_RATED_A,2)+",\"current_watch_x\":"+String(CUR_WATCH_X,2)+",\"current_warn_x\":"+String(CUR_WARN_X,2)+",\"current_crit_x\":"+String(CUR_CRIT_X,2)+",";
  j+="\"humid_watch_pct\":"+String(HUMID_WATCH_PCT,0)+",\"dew_margin_c\":"+String(DEW_MARGIN_C,0)+",\"temp_slope_watch\":"+String(TEMP_SLOPE_WATCH,1)+",";
  j+="\"therm_resid_watch_c\":"+String(THERM_RESID_WATCH,0)+",\"sound_watch_idx\":55,\"sound_warn_idx\":75,\"sound_crit_idx\":90,\"z_anom\":"+String(Z_ANOM,1)+"},";
  j+="\"ai\":{\"model\":"+jsonStr(AI_MODEL_INFO)+",\"val_accuracy\":"+String(AI_VAL_ACCURACY,3)+",\"hidden\":"+String(AI_N_HIDDEN)+",\"vote_min\":"+String(AI_VOTE_MIN)+",\"history\":"+String(AI_HISTORY)+",";
  j+="\"classes\":[";
  for(uint8_t c=0;c<AI_N_CLASSES;c++){ if(c) j+=","; j+=jsonStr(AI_CLASS_NAMES[c]); }
  j+="],\"features\":[";
  for(uint8_t i=0;i<AI_N_FEATURES;i++){ if(i) j+=","; j+=jsonStr(AI_FEATURE_NAMES[i]); }
  j+="],\"normal_mean\":[";
  for(uint8_t i=0;i<AI_N_FEATURES;i++){ if(i) j+=","; j+=String(AI_NORMAL_MEAN[i],3); }
  j+="],\"normal_std\":[";
  for(uint8_t i=0;i<AI_N_FEATURES;i++){ if(i) j+=","; j+=String(AI_NORMAL_STD[i],3); }
  j+="]}}";
  return j;
}
void handleInfo(){ sendWithCors(200,"application/json; charset=utf-8",buildInfoJson()); }

// Test-rig motor from the dashboard:  /motor?on=1&speed=60&dir=fwd   /motor?stop=1
// Every parameter is optional; the reply is the motor state after the command.
void handleMotor(){
  if(server.hasArg("stop")) motorEmergencyStop("web");
  else{
    int on=server.hasArg("on")?(server.arg("on").toInt()?1:0):-1;
    int sp=server.hasArg("speed")?constrain(server.arg("speed").toInt(),0,100):-1;
    int rv=-1;
    if(server.hasArg("dir")){ String d=server.arg("dir"); d.toLowerCase(); rv=(d=="rev"||d=="reverse"||d=="1")?1:0; }
    if(on>=0||sp>=0||rv>=0) motorCommand(on,sp,rv,"web");
  }
  sendWithCors(200,"application/json; charset=utf-8","{"+motorJson()+"}");
}

// ---- Persistent fault history / maintenance log ----
static void sendChunk(const String& s){ server.sendContent(s); }
void handleHistory(){            // /history?n=50&filter=all|real|test|maint|alerts
  uint16_t n=server.hasArg("n")?constrain(server.arg("n").toInt(),1,200):60;
  String filter=server.hasArg("filter")?server.arg("filter"):"all";
  server.sendHeader("Access-Control-Allow-Origin","*"); server.sendHeader("Cache-Control","no-store");
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200,"application/json; charset=utf-8","");
  flogStreamJson(n,filter,sendChunk);
  server.sendContent("");
}
void handleHistoryCsv(){
  server.sendHeader("Access-Control-Allow-Origin","*");
  server.sendHeader("Content-Disposition","attachment; filename=\"aeroshaft_fault_history.csv\"");
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200,"text/csv","");
  flogStreamCsv(sendChunk);
  server.sendContent("");
}
void handleMaint(){              // /maint?note=Replaced bearing&alert=12&by=Tech A
  String note=server.arg("note"); note.trim();
  if(!note.length()){ sendWithCors(400,"application/json","{\"ok\":false,\"error\":\"note required\"}"); return; }
  bool ok=flogMaintenance(note,server.arg("alert").toInt(),server.arg("by"));
  if(ok) logMsg(DBG_INFO,"Maintenance logged: %s",note.c_str());
  sendWithCors(ok?200:500,"application/json",ok?"{\"ok\":true}":"{\"ok\":false,\"error\":\"storage unavailable\"}");
}
void handleTime(){               // the dashboard sends the browser clock so logs get real timestamps
  uint32_t e=strtoul(server.arg("epoch").c_str(),nullptr,10);
  bool was=flogTimeSynced();
  flogSetTime(e);
  if(!was&&flogTimeSynced()) logMsg(DBG_INFO,"Clock set from dashboard: epoch %lu",(unsigned long)e);
  sendWithCors(200,"application/json","{\"ok\":"+String(flogTimeSynced()?"true":"false")+",\"epoch\":"+String(flogNow())+"}");
}

void handleCommand(char* line);
// Safe remote commands for the dashboard / assistant (whitelist only: no reboot,
// no relay, nothing that touches the lift).
void handleCmd(){
  String c=server.arg("c"); c.trim(); c.toLowerCase();
  static const char* allow[]={"page ","scenario ","sndtest ","label ","save","bzero","czero","baseline","motor ","motor","history clear"};
  bool ok=false;
  for(const char* a:allow){ size_t n=strlen(a); if(c.length()<=60&&(c==a||(a[n-1]==' '&&c.startsWith(a)))) ok=true; }
  if(!ok){ sendWithCors(403,"application/json","{\"ok\":false,\"error\":\"command not allowed\"}"); return; }
  char buf[64]; strncpy(buf,c.c_str(),sizeof buf-1); buf[sizeof buf-1]=0;
  logMsg(DBG_INFO,"Web command: %s",buf);
  handleCommand(buf);
  sendWithCors(200,"application/json","{\"ok\":true,\"cmd\":"+jsonStr(c)+"}");
}

// Labelled AI feature rows for training (tools/train_model.py --csv)
void handleFeatures(){
  server.sendHeader("Access-Control-Allow-Origin","*");
  server.sendHeader("Content-Disposition","attachment; filename=\"aeroshaft_features.csv\"");
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200,"text/csv","");
  String h="t_s,label";
  for(uint8_t i=0;i<AI_N_FEATURES;i++){ h+=","; h+=AI_FEATURE_NAMES[i]; }
  server.sendContent(h+"\r\n");
  for(uint16_t i=0;i<featCount;i++){
    const FeatRow &r=featBuf[(featHead+FEAT_ROWS-featCount+i)%FEAT_ROWS];
    String l=String(r.t)+","+String(r.label);
    for(uint8_t k=0;k<AI_N_FEATURES;k++){ l+=","; l+=String(r.f[k],4); }
    server.sendContent(l+"\r\n");
  }
  server.sendContent("");
}

void handleCsv(){
  // Stream CSV of the ring buffer (oldest first)
  server.sendHeader("Access-Control-Allow-Origin","*");
  server.sendHeader("Content-Disposition","attachment; filename=\"aeroshaft_log.csv\"");
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200,"text/csv","");
  server.sendContent("timestamp_s,vibration_rms_g,temperature_c,humidity_pct,sound_index,health_score,confidence_pct,mpu_ok,temp_ok\r\n");
  uint8_t total=csvCount<CSV_ROWS?csvCount:CSV_ROWS;
  for(uint8_t i=0;i<total;i++){
    uint8_t idx=(csvHead+CSV_ROWS-total+i)%CSV_ROWS;
    CsvRow &r=csvBuf[idx];
    String line=String(r.ts)+",";
    line+=(r.mpuOk?String(r.vib,4):"null")+",";
    line+=(r.tempOk?String(r.temp,2):"null")+",";
    line+=(r.tempOk&&isfinite(r.hum)?String(r.hum,1):"null")+",";
    line+=String((int)r.sound)+",";
    line+=String(r.health,1)+",";
    line+=String(r.conf)+",";
    line+=String(r.mpuOk?1:0)+",";
    line+=String(r.tempOk?1:0)+"\r\n";
    server.sendContent(line);
  }
  server.sendContent("");
}

void setupWeb(){
  server.on("/",HTTP_GET,[]{server.send_P(200,"text/html; charset=utf-8",INDEX_HTML);});
  server.on("/api",HTTP_GET,handleApi);
  server.on("/csv",HTTP_GET,handleCsv);
  server.on("/alerts",HTTP_GET,handleAlerts);
  server.on("/info",HTTP_GET,handleInfo);
  server.on("/cmd",HTTP_GET,handleCmd);
  server.on("/motor",HTTP_GET,handleMotor);
  server.on("/history",HTTP_GET,handleHistory);
  server.on("/history.csv",HTTP_GET,handleHistoryCsv);
  server.on("/maint",HTTP_GET,handleMaint);
  server.on("/time",HTTP_GET,handleTime);
  server.on("/features.csv",HTTP_GET,handleFeatures);
  server.on("/healthz",HTTP_GET,[]{sendWithCors(200,"text/plain","AeroShaft AI online");});
  server.onNotFound([](){sendWithCors(404,"text/plain","Not found. Try / /api /alerts /csv /features.csv");});
  server.begin();
}

// =========================================================
//  TFT drawing helpers
// =========================================================
void tftText(int16_t x,int16_t y,uint16_t col,uint8_t sz,const String &s){
  tft.setTextColor(col); tft.setTextSize(sz);
  tft.setCursor(x,y); tft.print(s);
}

// Fixed-width text drawn with a solid background (no clear/redraw flicker).
// Fields are cached per position so unchanged text is not re-sent over SPI.
struct FieldCache { int16_t x,y; uint32_t h; };
const uint8_t FIELD_CACHE_N=64;
FieldCache fieldCache[FIELD_CACHE_N];
uint8_t fieldCacheN=0;

bool fieldUnchanged(int16_t x,int16_t y,uint32_t h){
  for(uint8_t i=0;i<fieldCacheN;i++){
    if(fieldCache[i].x==x&&fieldCache[i].y==y){
      if(fieldCache[i].h==h) return true;
      fieldCache[i].h=h; return false;
    }
  }
  if(fieldCacheN<FIELD_CACHE_N) fieldCache[fieldCacheN++]={x,y,h};
  return false;
}

void tftFieldBg(int16_t x,int16_t y,uint16_t col,uint8_t sz,const String &s,uint8_t w,uint16_t bg){
  String t=s;
  if(t.length()>w) t=t.substring(0,w);
  while(t.length()<w) t+=' ';
  uint32_t h=2166136261UL^col^((uint32_t)sz<<16);
  for(size_t i=0;i<t.length();i++){ h^=(uint8_t)t[i]; h*=16777619UL; }
  if(fieldUnchanged(x,y,h)) return;
  tft.setTextColor(col,bg); tft.setTextSize(sz);
  tft.setCursor(x,y); tft.print(t);
}
void tftField(int16_t x,int16_t y,uint16_t col,uint8_t sz,const String &s,uint8_t w){
  tftFieldBg(x,y,col,sz,s,w,C_BG);
}

// Word-wrap into `lines` rows of `w` characters (text size 1)
void tftWrapped(int16_t x,int16_t y,uint16_t col,const String &s,uint8_t w,uint8_t lines){
  int start=0, len=s.length();
  for(uint8_t l=0;l<lines;l++){
    String row="";
    if(start<len){
      int end=start+w;
      if(end>=len) end=len;
      else{ int sp=s.lastIndexOf(' ',end); if(sp>start) end=sp; }
      row=s.substring(start,end);
      start=end; while(start<len&&s[start]==' ') start++;
    }
    tftField(x,y+l*12,col,1,row,w);
  }
}

// Horizontal bar: draws filled and empty parts, so no clearing is needed
void drawBar(int16_t x,int16_t y,int16_t w,int16_t h,float val,float maxVal,uint16_t col){
  if(!isfinite(val)) val=0;
  int16_t span=w-4;
  int16_t inner=(int16_t)(span*clampf(val/maxVal,0,1));
  // Skip unchanged bars: SPI bursts couple into the unamplified KY-038 line
  if(fieldUnchanged(x,y+1000,((uint32_t)inner<<16)^col^((uint32_t)w<<8)^h)) return;
  tft.drawRoundRect(x,y,w,h,3,C_BORDER);
  if(inner>0)    tft.fillRect(x+2,y+2,inner,h-4,col);
  if(inner<span) tft.fillRect(x+2+inner,y+2,span-inner,h-4,C_BG);
}

// Segmented ring gauge  cx,cy = centre  r = outer radius  val 0-100
void drawRingGauge(int16_t cx, int16_t cy, int16_t r, float val, uint16_t col){
  static int16_t lastAngle=999; static uint16_t lastCol=0;
  int16_t angleDeg=(int16_t)(-120+240*(clampf(val,0,100)/100.0f));
  if(!pageFresh&&angleDeg==lastAngle&&col==lastCol) return;
  lastAngle=angleDeg; lastCol=col;
  int16_t ri=r-7;
  for(int16_t a=-120; a<=120; a+=4){
    float rad=a*0.01745329f;
    int16_t x0=cx+(int16_t)(ri*sinf(rad)), y0=cy-(int16_t)(ri*cosf(rad));
    int16_t x1=cx+(int16_t)(r*sinf(rad)),  y1=cy-(int16_t)(r*cosf(rad));
    tft.drawLine(x0,y0,x1,y1,a<=angleDeg?col:C_BORDER);
  }
}

// Sparkline  (values array, historyCount entries, newest at historyHead-1)
void drawSparkline(int16_t x,int16_t y,int16_t w,int16_t h,
                   float *vals,uint16_t col,float minV,float maxV){
  tft.fillRect(x+1,y+1,w-2,h-2,C_BG);
  tft.drawRect(x,y,w,h,C_BORDER);
  if(historyCount<2){tftText(x+4,y+4,C_MUTED,1,"...");return;}
  int prevX=0,prevY=0; bool havePrev=false;
  float range=(maxV-minV);
  if(range<0.001f) range=1.0f;
  for(uint8_t i=0;i<historyCount;i++){
    uint8_t idx=(historyHead+TREND_N-historyCount+i)%TREND_N;
    float v=vals[idx]; if(!isfinite(v)){havePrev=false;continue;}
    float n=clampf((v-minV)/range,0,1);
    int16_t px=x+2+(int16_t)(i*(w-5)/(float)(historyCount>1?historyCount-1:1));
    int16_t py=y+h-3-(int16_t)(n*(h-6));
    if(havePrev) tft.drawLine(prevX,prevY,px,py,col);
    tft.fillCircle(px,py,1,col);
    prevX=px; prevY=py; havePrev=true;
  }
}

// Rotor (motor page): erases only the previous spokes instead of the whole disc
float rotorAngle=0, rotorDrawnAngle=0;
bool  rotorDrawn=false;
uint32_t rotorLastMs=0;
void drawRotorSpokes(int16_t cx,int16_t cy,int16_t r,float a,uint16_t col){
  for(int i=0;i<4;i++){
    float ang=a+i*1.5707963f;
    tft.drawLine(cx+(int16_t)(sinf(ang)*8),cy+(int16_t)(cosf(ang)*8),
                 cx+(int16_t)(sinf(ang)*(r-8)),cy+(int16_t)(cosf(ang)*(r-8)),col);
  }
}
void drawRotorAnim(int16_t cx,int16_t cy,int16_t r,uint32_t now){
  if(pageFresh){
    tft.fillCircle(cx,cy,r,C_DARK);
    tft.drawCircle(cx,cy,r,C_CYAN);
    tft.drawCircle(cx,cy,r-6,C_BORDER);
    rotorDrawn=false;
  }
  float dir=(liftState=="ASCENDING")?1.0f:(liftState=="DESCENDING")?-1.0f:0.0f;
  rotorAngle=fmodf(rotorAngle+dir*(now-rotorLastMs)*0.00209440f,6.2831853f);  // 1 turn / 3 s while moving
  rotorLastMs=now;
  if(rotorDrawn&&rotorAngle==rotorDrawnAngle) return;
  if(rotorDrawn) drawRotorSpokes(cx,cy,r,rotorDrawnAngle,C_DARK);
  drawRotorSpokes(cx,cy,r,rotorAngle,C_AMBER);
  tft.fillCircle(cx,cy,6,C_WHITE);
  tft.fillCircle(cx,cy,3,C_BG);
  rotorDrawnAngle=rotorAngle; rotorDrawn=true;
}

void drawButton(int16_t x,int16_t y,int16_t w,int16_t h,const char* label){
  tft.fillRoundRect(x,y,w,h,4,C_PANEL);
  tft.drawRoundRect(x,y,w,h,4,C_BORDER);
  int16_t tx=x+(w-(int16_t)strlen(label)*6)/2;
  tftText(tx,y+(h-8)/2,C_WHITE,1,label);
}

// Page chrome (header + title bar + touch footer, full repaint)
void drawPageChrome(const char* title){
  fieldCacheN=0;
  tft.fillScreen(C_BG);
  tft.fillRect(0,0,320,29,C_PANEL);
  tft.fillRect(0,29,320,2,C_BLUE);
  tftText(8,7,C_WHITE,2,"AEROSHAFT");
  tftText(122,7,C_CYAN,2,"AI");
  tftText(152,11,C_MUTED,1,"EDGE MONITOR");
  tft.fillRect(0,31,320,16,C_DARK);
  tftText(8,35,C_CYAN,1,title);
  tftText(290,35,C_MUTED,1,String(currentPage+1)+"/"+String((int)PAGE_COUNT));
  tft.drawFastHLine(0,47,320,C_BORDER);
  // Touch footer: PREV | SCENARIO | NEXT
  drawButton(2,219,104,20,"< PREV");
  drawButton(108,219,104,20,"SCENARIO");
  drawButton(214,219,104,20,"NEXT >");
  pageFresh=true;
}

void drawHeaderStatus(){
  tftFieldBg(250,11,bleConnected?C_CYAN:C_MUTED,1,"BT",2,C_PANEL);
  tftFieldBg(274,11,C_MUTED,1,"AP "+String(apClients),5,C_PANEL);
}

// =========================================================
//  Page 1  ·  Command Overview (animated health gauge)
// =========================================================
int16_t lastLiftX=-1;
void drawPage0Static(){
  drawPageChrome("01  COMMAND OVERVIEW");
  tft.drawRoundRect(6,50,153,104,6,C_BORDER);
  tft.drawRoundRect(165,50,148,104,6,C_BORDER);
  tft.drawRoundRect(6,158,307,58,6,C_BORDER);
  tftText(14,56,C_CYAN,1,"EQUIPMENT HEALTH");
  tftText(172,56,C_CYAN,1,"SENSOR FUSION");
  tftText(14,164,C_CYAN,1,"LIFT CYCLE - VISUAL SIMULATION");
  tftText(14,140,C_MUTED,1,"RULE-BASED INDEX");
  tft.drawFastHLine(14,194,244,C_GRID);
  lastLiftX=-1;
}
void drawPage0Dynamic(uint32_t now){
  String st=displayedHealthStatus(); uint16_t hc=statusColor(st);
  int hs=(int)displayedHealthScore();
  // Health panel
  drawRingGauge(44,102,30,hs,hc);
  tftField(84,70,hc,2,String(hs)+"%",4);
  tftField(84,92,hc,1,st,12);
  tftField(84,106,C_MUTED,1,demoScenario?"DEMO MODE":"LIVE",9);
  tftField(84,120,C_MUTED,1,"CONF "+String(displayedConfidence())+"%",9);
  // Sensor fusion panel
  tftField(172,68,C_CYAN,1,"VIB   "+(mpuOnline?String(vibrationRmsG,3)+" g":String("OFFLINE")),22);
  tftField(172,82,C_AMBER,1,"TEMP  "+(dhtOnline?String(temperatureC,1)+" " DEG "C":String("OFFLINE")),22);
  tftField(172,96,C_CYAN,1,"RH    "+(dhtOnline&&isfinite(humidityPct)?String(humidityPct,1)+" %":String("--")),22);
  tftField(172,110,C_PURPLE,1,"SOUND "+String(acousticIndex)+"/100"+(trustSnd<40?" CHECK":""),22);
  tftField(172,124,C_AMBER,1,"LOAD  "+currentLabel(),22);
  drawBar(172,138,134,8,displayedHealthScore(),100,hc);
  // Lift strip
  int16_t liftX=14+(int16_t)(liftFloor*44);
  if(liftX!=lastLiftX){ tft.fillRect(14,174,250,18,C_BG); lastLiftX=liftX; }
  tft.drawRoundRect(liftX,175,22,14,3,C_CYAN);
  tft.fillRect(liftX+2,177,18,10,C_DARK);
  int gap=(now/120)%5;   // animated door shimmer
  tft.drawFastVLine(liftX+10-gap/2,177,10,C_WHITE);
  tft.drawFastVLine(liftX+11+gap/2,177,10,C_WHITE);
  tftField(272,178,C_MUTED,1,liftFloor==0?String("F G"):"F "+String(liftFloor),3);
  tftField(14,200,C_MUTED,1,liftState+"  "+String(liftPositionM,1)+" m",30);
}

// =========================================================
//  Page 2  ·  Sensor Suite
// =========================================================
void drawPage1Static(){
  drawPageChrome("02  SENSOR SUITE");
  for(int y=51;y<=165;y+=57)
    tft.drawRoundRect(7,y,305,52,6,C_BORDER);
  tftText(16,57,C_CYAN,1,"MPU6050 / VIBRATION   I2C GPIO 8/9");
  tftText(16,114,C_AMBER,1,"DHT22 / TEMPERATURE + HUMIDITY   GPIO 5");
  tftText(16,171,C_PURPLE,1,"KY-038 / ACOUSTIC   ADC1 GPIO 2");
}
void drawPage1Dynamic(){
  // Row 1
  tftField(16,69,mpuOnline?C_WHITE:C_RED,2,mpuOnline?String(vibrationRmsG,3)+" g":String("OFFLINE"),9);
  tftField(160,69,C_MUTED,1,"X "+String(axG,2)+" Y "+String(ayG,2),24);
  tftField(160,80,mpuFrozen?C_RED:C_MUTED,1,"Z "+String(azG,2)+" |A| "+String(gravityMeanG,2)+(mpuFrozen?" FROZEN":""),24);
  drawBar(16,91,285,7,vibrationRmsG,0.6f,C_CYAN);
  // Row 2
  tftField(16,126,dhtOnline?C_WHITE:C_RED,2,dhtOnline?String(temperatureC,1)+" " DEG "C":String("OFFLINE"),8);
  tftField(160,126,C_MUTED,1,"RH  "+(dhtOnline?String(humidityPct,1)+" %":String("--")),24);
  tftField(160,137,C_MUTED,1,"DEW "+(dhtOnline?String(dewPointC,1)+" " DEG "C":String("--"))+"  "+dhtFault,24);
  drawBar(16,148,285,7,dhtOnline?temperatureC:0,80.0f,C_AMBER);
  // Row 3
  uint16_t sc=trustSnd>=50?C_WHITE:C_RED;
  tftField(16,183,sc,2,String(acousticIndex)+"/100",7);
  tftField(130,183,C_MUTED,1,"RMS "+String(acousticRms,1)+"  P-P "+String(acousticP2P),29);
  tftField(130,194,trustSnd>=50?C_MUTED:C_RED,1,"BIAS "+String((int)acousticBias)+"  "+sndFault,29);
  drawBar(16,205,285,7,acousticIndex,100,C_PURPLE);
}

// =========================================================
//  Page 3  ·  Lift Simulator (animated cabin)
// =========================================================
int16_t lastCabinY=-1;
int16_t floorLineY(int i){ return 206-i*26; }
void drawFloorLines(){
  for(int i=0;i<6;i++) tft.drawFastHLine(131,floorLineY(i),59,C_GRID);
}
void drawPage2Static(){
  drawPageChrome("03  LIFT TRAVEL SIMULATOR");
  tft.drawRoundRect(118,50,82,164,6,C_BORDER);
  tft.drawFastVLine(130,56,152,C_BORDER);   // guide rails
  tft.drawFastVLine(190,56,152,C_BORDER);
  drawFloorLines();
  for(int i=0;i<6;i++) tftText(104,floorLineY(i)-4,C_MUTED,1,i==0?String("G"):String(i));
  tftText(14,58,C_CYAN,1,"CABIN STATUS");
  tftText(14,74,C_MUTED,1,"FLOOR");
  tftText(208,58,C_CYAN,1,"CYCLE PHASE");
  tftText(208,150,C_MUTED,1,"0-5 FLOORS");
  tftText(208,164,C_MUTED,1,"VISUAL ONLY");
  tftText(208,178,C_MUTED,1,"NO POSITION");
  tftText(208,190,C_MUTED,1,"SENSOR FITTED");
  lastCabinY=-1;
}
void drawPage2Dynamic(uint32_t now){
  float norm=clampf(liftPositionM/15.0f,0,1);
  int16_t cabinY=186-(int16_t)(norm*130.0f);
  uint16_t cabinCol=(liftState=="ASCENDING")?C_CYAN:(liftState=="DESCENDING")?C_AMBER:C_GREEN;
  if(cabinY!=lastCabinY){
    if(lastCabinY>=0){ tft.fillRect(137,lastCabinY,44,21,C_BG); drawFloorLines(); }
    lastCabinY=cabinY;
  }
  tft.fillRoundRect(137,cabinY,44,20,4,C_DARK);
  tft.drawRoundRect(137,cabinY,44,20,4,cabinCol);
  int doorGap=(now/200)%9;   // animated door seam
  tft.drawFastVLine(158-doorGap/2,cabinY+4,12,C_WHITE);
  tft.drawFastVLine(159+doorGap/2,cabinY+4,12,C_WHITE);
  // Left info
  tftField(14,86,cabinCol,2,liftFloor==0?String("G"):String(liftFloor),2);
  tftField(14,112,cabinCol,1,liftState,16);
  tftField(14,126,C_MUTED,1,String(liftPositionM,1)+" m (SIM)",16);
  tftField(14,140,C_AMBER,1,"LOAD "+currentLabel(),16);
  // Right info
  drawBar(208,74,100,10,liftPhasePct,100,C_CYAN);
  tftField(208,90,C_WHITE,2,String((int)liftPhasePct)+"%",4);
}

// =========================================================
//  Page 4  ·  Motor Monitor (animated rotor)
// =========================================================
void drawPage3Static(){
  drawPageChrome("04  TRACTION MOTOR MONITOR");
  tft.drawRoundRect(6,50,148,164,6,C_BORDER);
  tft.drawRoundRect(160,50,153,164,6,C_BORDER);
  tftText(14,56,C_CYAN,1,"MEASURED INPUTS");
  tftText(168,56,C_CYAN,1,"MOTOR LOAD MODEL");
  tftText(14,88,C_MUTED,1,"VIBRATION RMS g");
  tftText(14,136,C_MUTED,1,"DHT22 AIR TEMP");
  tftText(170,198,C_MUTED,1,"ROTOR = ANIMATION");
}
void drawPage3Dynamic(uint32_t now){
  tftField(14,68,C_WHITE,2,mpuOnline?String(vibrationRmsG,3):String("--"),6);
  drawBar(14,100,132,7,vibrationRmsG,0.6f,C_CYAN);
  tftField(14,116,C_WHITE,2,dhtOnline?String(temperatureC,1)+DEG "C":String("-- " DEG "C"),7);
  drawBar(14,148,132,7,dhtOnline?temperatureC:0,80,C_AMBER);
  tftField(14,164,C_CYAN,1,"RH "+(dhtOnline?String(humidityPct,1)+" %":String("--")),22);
  tftField(14,178,C_AMBER,1,currentLabel()+(cur.running?" RUN":""),22);
  tftField(170,184,C_AMBER,1,cur.online?"LOAD: MEASURED":"LOAD PROFILE: DEMO",18);
  tftField(14,192,C_MUTED,1,blVib.ready?"VIB z "+String(vibZ,1):String("LEARNING BASELINE"),22);
  drawRotorAnim(237,122,40,now);
}

// =========================================================
//  Page 5  ·  Trend Analytics (sparklines)
// =========================================================
uint8_t lastSparkHead=255;
void drawPage4Static(){
  drawPageChrome("05  CONDITION & TREND ANALYTICS");
  tft.drawRoundRect(6,50,307,60,6,C_BORDER);
  tft.drawRoundRect(6,114,307,100,6,C_BORDER);
  tftText(14,56,C_CYAN,1,"RULE-BASED CONDITION INDEX");
  tftText(14,120,C_CYAN,1,"MEASURED HISTORY / NOT A FORECAST");
  tftText(14,134,C_CYAN,1,"VIB g");
  tftText(114,134,C_AMBER,1,"TEMP " DEG "C");
  tftText(214,134,C_GREEN,1,"HEALTH");
}
void drawPage4Dynamic(){
  String st=displayedHealthStatus(); uint16_t hc=statusColor(st);
  int hs=(int)displayedHealthScore();
  tftField(14,70,hc,2,String(hs)+" / 100",9);
  tftField(140,74,hc,1,st,12);
  tftField(220,74,C_MUTED,1,"CONF "+String(displayedConfidence())+"%",9);
  drawBar(14,94,290,8,hs,100,hc);
  if(pageFresh||historyHead!=lastSparkHead){
    lastSparkHead=historyHead;
    drawSparkline(14,146,92,60,vibHistory,C_CYAN,0,0.8f);
    drawSparkline(114,146,92,60,tempHistory,C_AMBER,15,60);
    drawSparkline(214,146,92,60,healthHistory,C_GREEN,0,100);
  }
}

// =========================================================
//  Page 6  ·  CrossSense / CM-SSD sensor self-diagnostics
// =========================================================
void drawPage5Static(){
  drawPageChrome("06  CROSS-SENSOR SELF-DIAGNOSTICS");
  tft.drawRoundRect(6,50,307,164,6,C_BORDER);
  tftText(14,56,C_CYAN,1,"SENSOR TRUST   (CROSSSENSE / CM-SSD)");
  tftText(14,70,C_WHITE,1,"MPU6050");
  tftText(14,84,C_WHITE,1,"DHT22");
  tftText(14,98,C_WHITE,1,"KY-038");
}
void drawTrustRow(int16_t y,uint8_t t,const char* fault){
  uint16_t c=trustColor(t);
  drawBar(70,y-1,90,9,t,100,c);
  tftField(166,y,c,1,String(t),3);
  tftField(190,y,c,1,fault,19);
}
void drawPage5Dynamic(){
  drawTrustRow(70,trustVib,mpuFault);
  drawTrustRow(84,trustTemp,dhtFault);
  drawTrustRow(98,trustSnd,sndFault);
  const char* v=displayedVerdict();
  tftField(14,114,verdictColor(v),2,v,24);
  tftWrapped(14,136,C_MUTED,displayedXcDetail(),49,2);
  uint8_t c=displayedConfidence();
  tftField(14,164,C_WHITE,1,"FUSION CONFIDENCE "+String(c)+"%",24);
  drawBar(170,163,136,9,c,100,c>=75?C_GREEN:(c>=50?C_AMBER:C_RED));
  if(blSnd.ready)
    tftField(14,180,C_MUTED,1,"BASELINE z  VIB "+String(vibZ,1)+"  SND "+String(sndZ,1)+"  TMP "+String(tempZ,1),49);
  else
    tftField(14,180,C_MUTED,1,"LEARNING BASELINE "+String(blSnd.n)+"/"+String(BASELINE_WARMUP_S)+" s",49);
  String dew=(dhtOnline&&isfinite(dewPointC))?String(temperatureC-dewPointC,1)+DEG "C":String("--");
  tftField(14,194,C_MUTED,1,"DEW MARGIN "+dew+"  TEMP SLOPE "+String(tempSlopeCpm,1)+DEG "C/min",49);
}

// =========================================================
//  Page 7  ·  Fault Scenario Lab
// =========================================================
void drawPage6Static(){
  drawPageChrome("07  FAULT SCENARIO LAB");
  tft.drawRoundRect(6,50,307,164,7,C_BORDER);
  tftText(16,58,C_AMBER,1,"CONTROLLED SOFTWARE DEMONSTRATION");
}
void drawPage6Dynamic(){
  uint16_t color=demoScenario==0?C_GREEN:(demoScenario==4?C_RED:C_AMBER);
  int hs=(int)displayedHealthScore();
  tftField(16,74,color,2,scenarioName(demoScenario),24);
  tftField(16,96,C_WHITE,1,demoScenario==0?"LIVE SENSOR MODE":"SYNTHETIC FAULT INJECTION",48);
  tftWrapped(16,110,C_MUTED,scenarioDesc(demoScenario),48,3);
  tftField(16,150,color,2,"HEALTH  "+String(hs)+"%",14);
  drawBar(16,172,290,9,100-hs,100,color);
  tftField(16,186,C_MUTED,1,String("SEVERITY BAR | XCHK: ")+displayedVerdict(),48);
  tftField(16,200,C_MUTED,1,"Tap SCENARIO or hold BOOT to cycle",48);
}

// =========================================================
//  Page 8  ·  Device & Sensor Status
// =========================================================
void drawPage7Static(){
  drawPageChrome("08  DEVICE & SENSOR STATUS");
  tft.drawRoundRect(6,50,307,164,6,C_BORDER);
  tftText(14,56,C_CYAN,1,"EDGE DEVICE STATUS");
}
void drawPage7Dynamic(){
  int16_t y=66; const int16_t dy=12;
  tftField(14,y,mpuOnline?C_GREEN:C_RED,1,mpuOnline?"MPU6050  ONLINE I2C 0x"+String(mpuAddress,HEX)+" WHO 0x"+String(mpuWhoAmI,HEX)+" "+mpuFault:String("MPU6050  OFFLINE - CHECK SDA8/SCL9"),48); y+=dy;
  tftField(14,y,baro.online?C_GREEN:(baro.everSeen?C_RED:C_MUTED),1,baro.online?"BMP280   ONLINE I2C 0x"+String(baro.addr,HEX)+" ID 0x"+String(baro.chipId,HEX)+" "+baro.fault:String("BMP280   ")+baro.fault+" (0x76/0x77)",48); y+=dy;
  tftField(14,y,dhtOnline?C_GREEN:C_RED,1,(dhtOnline?String("DHT22    ONLINE GPIO5 "):String("DHT22    OFFLINE GPIO5 "))+"OK "+String(dhtReadsOk)+" FAIL "+String(dhtReadsFail),48); y+=dy;
  tftField(14,y,ds18.online?C_GREEN:(ds18.everSeen?C_RED:C_MUTED),1,"DS18B20  GPIO17 "+String(ds18.fault)+" OK "+String(ds18.readsOk)+" CRC "+String(ds18.crcErrors),48); y+=dy;
  tftField(14,y,trustSnd>=50?C_CYAN:C_RED,1,"KY-038   ADC1 GPIO2 BIAS "+String((int)acousticBias)+" "+sndFault+(adcStreamActive()?" DMA":" POLL"),48); y+=dy;
  tftField(14,y,cur.online?C_GREEN:(cur.fitted?C_RED:C_AMBER),1,cur.fitted?"CURRENT  ADC1 GPIO1 ZERO "+String((int)cur.zeroMv)+"mV "+cur.fault:"CURRENT  GPIO1 "+String((int)cur.rawMeanMv)+"mV "+cur.fault,48); y+=dy;
  tftField(14,y,touchFault?C_RED:C_GREEN,1,"TOUCH    XPT2046 CS"+String(TOUCH_CS)+(touchFault?" STUCK PRESS":" OK")+" TAPS "+String(touchTaps),48); y+=dy;
  tftField(14,y,bleConnected?C_CYAN:C_MUTED,1,String("BLE      " BLE_NAME " ")+(bleConnected?"LINKED":"ADVERT"),48); y+=dy;
  tftField(14,y,C_WHITE,1,"WIFI AP  "+String(AP_SSID)+"  CLIENTS "+String(apClients),48); y+=dy;
  tftField(14,y,C_MUTED,1,"IP "+WiFi.softAPIP().toString()+"  UP "+String(millis()/1000UL)+"s  HEAP "+String(ESP.getFreeHeap()/1024)+"K",48); y+=dy;
  tftField(14,y,C_GREEN,1,"RELAY GPIO4 LOCKED LOW / DISABLED",48); y+=dy;
  tftField(14,y,errCount?C_AMBER:C_MUTED,1,"ERR "+String(errTotal)+(errCount?String(" ")+lastErrorText():String("  none")),48);
}

// =========================================================
//  Page 9  ·  Extended sensors (current, DS18B20, BMP280)
// =========================================================
void drawPage8Static(){
  drawPageChrome("09  EXTENDED SENSORS");
  for(int y=51;y<=165;y+=57)
    tft.drawRoundRect(7,y,305,52,6,C_BORDER);
  tftText(16,57,C_AMBER,1,"CURRENT SENSOR / MOTOR LOAD   ADC1 GPIO1");
  tftText(16,114,C_RED,1,"DS18B20 / MOTOR TEMPERATURE   GPIO17");
  tftText(16,171,C_CYAN,1,"BMP280 / PRESSURE + ENCLOSURE   I2C");
}
void drawPage8Dynamic(){
  uint16_t cc=cur.online?(curHigh?C_RED:C_WHITE):C_MUTED;
  tftField(16,69,cc,2,cur.online?String(cur.ampsAvg,2)+" A":String("--"),8);
  if(cur.online){
    tftField(124,69,C_MUTED,1,"PK "+String(cur.peakA,2)+" RIP "+String(cur.rippleCv*100,0)+"% START "+(isfinite(cur.startPeakA)?String(cur.startPeakA,2):String("--")),30);
    tftField(124,81,cur.trust>=50?C_MUTED:C_RED,1,String(curTest?"TEST ":"")+(cur.running?"RUN ":"IDLE ")+"z "+String(curZ,1)+" "+cur.fault,30);
  }else tftWrapped(124,69,C_AMBER,cur.hint[0]?String(cur.hint):"GPIO1 "+String((int)cur.rawMeanMv)+" mV "+cur.fault,30,2);
  drawBar(16,91,285,7,cur.ampsAvg,CUR_RATED_A*1.5f,curHigh?C_RED:C_AMBER);
  uint16_t dc=ds18.online?(motorTHigh?C_RED:C_WHITE):C_MUTED;
  tftField(16,126,dc,2,ds18.online?String(ds18.tempC,1)+" " DEG "C":String("--"),8);
  String rise=isfinite(phys.riseC)?"RISE "+String(phys.riseC,1)+(phys.thermReady?" EXP "+String(phys.riseExpC,1):String(" LEARN")):String("RISE --");
  tftField(124,126,C_MUTED,1,rise,30);
  tftField(124,137,ds18.trust>=50?C_MUTED:C_RED,1,"SLOPE "+String(motorSlopeCpm,1)+"/min "+ds18.fault,30);
  drawBar(16,148,285,7,ds18.online?ds18.tempC:0,100.0f,motorTHigh?C_RED:C_AMBER);
  uint16_t bc=baro.online?C_WHITE:C_MUTED;
  tftField(16,183,bc,2,baro.online?String(baro.pressurePa/100.0f,1):String("--"),8);
  tftField(124,183,C_MUTED,1,"hPa  T "+(baro.online?String(baro.tempC,1)+" " DEG "C":String("--"))+" ALT "+String(baro.altRelM,1)+"m",30);
  tftField(124,194,trustTempBaro>=50?C_MUTED:C_RED,1,"VS "+String(baro.vSpeedMs,2)+"m/s "+tempVote,30);
  drawBar(16,205,285,7,fabsf(baro.vSpeedMs),2.0f,C_CYAN);
}

// =========================================================
//  Page 10  ·  Acoustic FFT spectrum
// =========================================================
const int16_t SPX=12, SPY=52, SPW=296, SPH=86;
void drawPage9Static(){
  drawPageChrome("10  ACOUSTIC FFT ANALYSIS");
  tft.drawRect(SPX-2,SPY-1,SPW+4,SPH+2,C_BORDER);
  tftText(SPX,SPY+SPH+3,C_MUTED,1,"0");
  tftText(SPX+SPW/4-6,SPY+SPH+3,C_MUTED,1,"1k");
  tftText(SPX+SPW/2-6,SPY+SPH+3,C_MUTED,1,"2k");
  tftText(SPX+3*SPW/4-6,SPY+SPH+3,C_MUTED,1,"3k");
  tftText(SPX+SPW-24,SPY+SPH+3,C_MUTED,1,"4kHz");
}
uint32_t lastSpecSec=0;
void drawPage9Dynamic(){
  uint32_t sec=millis()/1000UL;
  if(pageFresh||sec!=lastSpecSec){
    lastSpecSec=sec;
    float lo=1e9f; for(uint8_t i=0;i<SND_SPEC_BARS;i++) if(snd.specDb[i]<lo) lo=snd.specDb[i];
    lo-=2; const float span=40.0f;
    const int16_t bw=SPW/SND_SPEC_BARS;
    for(uint8_t i=0;i<SND_SPEC_BARS;i++){
      int16_t h=(int16_t)(clampf((snd.specDb[i]-lo)/span,0,1)*SPH);
      uint8_t band=i<2?0:i<4?1:i<8?2:i<16?3:4;
      uint16_t col=(snd.baselineReady&&snd.zBand[band]>SND_Z_ANOM)?C_RED:(i>=8?C_PURPLE:C_CYAN);
      int16_t x=SPX+i*bw;
      tft.fillRect(x,SPY,bw-1,SPH-h,C_BG);
      tft.fillRect(x,SPY+SPH-h,bw-1,h,col);
    }
  }
  SoundClass c=snd.cls;
  uint16_t cc=(c==SC_GRINDING||c==SC_SQUEAL||c==SC_RATTLE||c==SC_HUM)?C_RED:(c==SC_AMBIENT||c==SC_SENSOR)?C_AMBER:C_GREEN;
  uint16_t sc2=scls.mechConfirmed?C_RED:(scls.cat==SCAT_NORMAL?C_GREEN:scls.cat==SCAT_UNCERTAIN?C_MUTED:C_AMBER);
  (void)cc;
  tftField(12,152,sc2,2,String(sclsName(scls.cat)).substring(0,15)+" "+String(scls.conf)+"%",24);
  tftField(12,172,C_MUTED,1,"PEAK "+String((int)snd.peakHz)+"Hz TONE "+String(snd.tonalDb,0)+"dB FLAT "+String(snd.flatness,2)+" LVL "+String(snd.levelDb,0)+"dB",50);
  tftField(12,184,C_MUTED,1,snd.baselineReady?"z LVL "+String(snd.zLevel,1)+" HF "+String(snd.zHF,1)+" LF "+String(snd.zLF,1)+"  PERSIST "+String(snd.persist)+"/5"
                                             :"LEARNING "+String(cur.running?"RUN":"IDLE")+" BASELINE "+String(snd.baselineN)+"/"+String(BASELINE_WARMUP_S)+" s",50);
  tftField(12,196,snd.impulseAvg>=1.5f?C_AMBER:C_MUTED,1,"TAPS/IMPULSES REJECTED "+String(snd.transientsTotal)+" ("+String(snd.impulseAvg,1)+"/s)  CLEAN "+String(snd.framesClean),50);
  tftField(12,208,C_MUTED,1,String(adcStreamActive()?"ADC DMA 8kHz":"ADC POLLED")+"  FFT256 HANN WELCH OVF "+String(adcStreamOverflows())+" RST "+String(adcStreamRestarts()),50);
}

// =========================================================
//  Page 11  ·  AI fault diagnosis + active alert
// =========================================================
void drawPage10Static(){
  drawPageChrome("11  AI FAULT DIAGNOSIS");
  tft.drawFastHLine(8,118,304,C_GRID);
}
void drawPage10Dynamic(){
  uint8_t c=ai.stableClass;
  uint16_t col=c==AI_NORMAL?C_GREEN:(c==AI_EXTERNAL?C_AMBER:(ai.corroborated?C_RED:C_AMBER));
  tftField(10,52,col,2,ai.unknown?String("UNCLASSIFIED"):String(aiClassName(c)),25);
  tftField(10,72,C_WHITE,1,"CONF "+String(ai.confidence)+"%  VOTES "+String(ai.agree)+"/8  "+(c==AI_NORMAL?"":ai.corroborated?"CONFIRMED":"UNCONFIRMED"),50);
  drawBar(10,82,300,7,ai.confidence,100,col);
  char ev[32];
  tftField(10,93,C_MUTED,1,"EVIDENCE "+String(aiEvidenceText(ai.evidence,ev,sizeof ev))+"  NOVELTY "+String(ai.novelty,1)+"  "+String(ai.inferUs)+"us",50);
  // the two most likely classes
  uint8_t a=0,b=1; if(ai.probs[b]>ai.probs[a]){a=1;b=0;}
  for(uint8_t k=2;k<AI_N_CLASSES;k++){ if(ai.probs[k]>ai.probs[a]){b=a;a=k;} else if(ai.probs[k]>ai.probs[b]) b=k; }
  tftField(10,105,C_MUTED,1,String(AI_CLASS_NAMES[a]).substring(0,16)+" "+String(ai.probs[a]*100,0)+"%  "+String(AI_CLASS_NAMES[b]).substring(0,16)+" "+String(ai.probs[b]*100,0)+"%",50);
  const Alert* al=alertMostSevere();
  if(al){
    uint16_t sc=al->sev>=SEV_WARNING?C_RED:al->sev==SEV_WATCH?C_AMBER:C_CYAN;
    tftField(10,123,sc,1,"ALERT #"+String(al->id)+" "+sevName(al->sev)+": "+al->title,50);
    uint8_t row=0;
    for(uint8_t i=0;i<al->nParams&&row<4;i++){
      const AlertParam& p=al->p[i];
      if(!p.abnormal&&row>=2) continue;
      tftField(10,135+row*11,p.abnormal?C_RED:C_MUTED,1,String(p.abnormal?">":" ")+p.name+" "+p.value+" ("+p.normal+")",50);
      row++;
    }
    for(;row<4;row++) tftField(10,135+row*11,C_MUTED,1,"",50);
    tftWrapped(10,181,C_WHITE,al->action,50,2);
  }else{
    tftField(10,123,C_GREEN,1,"NO ACTIVE ALERTS  (total "+String(alertTotal)+")",50);
    for(uint8_t row=0;row<4;row++) tftField(10,135+row*11,C_MUTED,1,"",50);
    tftWrapped(10,181,C_MUTED,"Multi-sensor AI is watching vibration, sound spectrum, current and temperature.",50,2);
  }
  tftField(10,207,C_MUTED,1,lt.active?"LIFETRACE RUNS "+String(ltp.runs)+" REF "+String(ltp.refRuns)+"/"+String(LT_REF_RUNS)+" DEGRAD "+String(ltp.degradation,0)+"%"
                                     :String("LIFETRACE NEEDS THE CURRENT SENSOR"),50);
}

// =========================================================
//  Page 12  ·  Test-rig vibration motor status (L298N)
// =========================================================
void drawPage11Static(){
  drawPageChrome("12  MOTOR STATUS");
  tft.drawRoundRect(6,50,307,164,6,C_BORDER);
  tftText(14,56,C_CYAN,1,"TEST-RIG VIBRATION MOTOR  L298N  6 V DC");
  tft.drawFastHLine(14,170,290,C_GRID);
}
void drawPage11Dynamic(){
  uint16_t sc=motor.on?C_GREEN:C_MUTED;
  tftField(14,72,sc,2,String("MOTOR: ")+(motor.on?"ON":"OFF"),13);
  tftField(186,76,motor.ramping?C_AMBER:C_MUTED,1,motor.ramping?"RAMPING":(motor.on?"STEADY":"STOPPED"),10);
  tftField(14,96,C_WHITE,2,"SPEED: "+String(motor.speedPct)+"%",13);
  tftField(14,120,C_WHITE,2,"PWM DUTY: "+String(motor.dutyPct,0)+"%",15);
  drawBar(14,142,290,8,motor.dutyPct,100,motor.on?C_GREEN:C_BORDER);
  tftField(14,156,cur.online?C_AMBER:C_MUTED,1,cur.online?"CURRENT: "+String(cur.ampsAvg,2)+" A":String("CURRENT: N/A (current sensor not fitted)"),48);
  tftField(14,178,C_MUTED,1,String("DIR ")+(motor.reverse?"REV":"FWD")+"  PWM "+String(MOTOR_PWM_HZ/1000)+" kHz  RUN "+
           String(motor.on?(millis()-motor.onSinceMs)/1000UL:0UL)+" s  STARTS "+String(motor.starts),48);
  tftField(14,190,C_CYAN,1,mpuOnline?"VIBRATION SEEN BY MPU6050: "+String(vibrationRmsG,3)+" g":String("MPU6050 OFFLINE"),48);
  bool st=ctxSettling(millis());
  tftField(14,202,st?C_AMBER:C_MUTED,1,String("ANALYTICS: ")+ctxName()+(st?" SETTLING":!blVib.ready?" LEARNING":" READY"),48);
}

// =========================================================
//  Top-level TFT dispatch
// =========================================================
void drawStaticTft(){
  switch(currentPage){
    case PG_OVERVIEW: drawPage0Static(); break;
    case PG_SENSORS:  drawPage1Static(); break;
    case PG_LIFT:     drawPage2Static(); break;
    case PG_MOTOR:    drawPage3Static(); break;
    case PG_TRENDS:   drawPage4Static(); break;
    case PG_XCHECK:   drawPage5Static(); break;
    case PG_SCENARIO: drawPage6Static(); break;
    case PG_EXTSENS:  drawPage8Static(); break;
    case PG_SPECTRUM: drawPage9Static(); break;
    case PG_AI:       drawPage10Static(); break;
    case PG_MOTORCTL: drawPage11Static(); break;
    default:          drawPage7Static(); break;
  }
}
void drawTftDynamic(uint32_t now){
  drawHeaderStatus();
  switch(currentPage){
    case PG_OVERVIEW: drawPage0Dynamic(now); break;
    case PG_SENSORS:  drawPage1Dynamic(); break;
    case PG_LIFT:     drawPage2Dynamic(now); break;
    case PG_MOTOR:    drawPage3Dynamic(now); break;
    case PG_TRENDS:   drawPage4Dynamic(); break;
    case PG_XCHECK:   drawPage5Dynamic(); break;
    case PG_SCENARIO: drawPage6Dynamic(); break;
    case PG_EXTSENS:  drawPage8Dynamic(); break;
    case PG_SPECTRUM: drawPage9Dynamic(); break;
    case PG_AI:       drawPage10Dynamic(); break;
    case PG_MOTORCTL: drawPage11Dynamic(); break;
    default:          drawPage7Dynamic(); break;
  }
  pageFresh=false;
}

// =========================================================
//  BOOT button  (tap = next page  |  hold ≥1.1 s = next scenario)
// =========================================================
void handleBootButton(){
  const uint32_t now=millis();
  bool down=(digitalRead(BOOT_BTN_PIN)==LOW);
  if(down && !bootButtonDown){
    bootButtonDown=true; bootPressedAt=now; bootLongHandled=false;
  }
  if(down && bootButtonDown && !bootLongHandled && now-bootPressedAt>=1100UL){
    nextScenario();
    bootLongHandled=true;
  }
  if(!down && bootButtonDown){
    uint32_t held=now-bootPressedAt;
    bootButtonDown=false;
    if(!bootLongHandled && held>=35UL){
      setPage(currentPage+1);
      logMsg(DBG_INFO,"BOOT tap -> page %u",currentPage+1);
    }
  }
}

// =========================================================
//  Touch  (footer: PREV | SCENARIO | NEXT, elsewhere = next page)
// =========================================================
void mapTouch(const TS_Point &p,int16_t &sx,int16_t &sy){
  int16_t rx=p.x, ry=p.y;
  if(touchSwapXY){ int16_t t=rx; rx=ry; ry=t; }
  int32_t x=map(rx,touchCal[0],touchCal[1],0,319);
  int32_t y=map(ry,touchCal[2],touchCal[3],0,239);
  if(touchInvX) x=319-x;
  if(touchInvY) y=239-y;
  sx=(int16_t)constrain(x,0,319); sy=(int16_t)constrain(y,0,239);
}

void onTap(int16_t x,int16_t y){
  touchTaps++;
  if(y>=212){
    if(x<107)      setPage(currentPage+PAGE_COUNT-1);
    else if(x<213) nextScenario();
    else           setPage(currentPage+1);
  }else setPage(currentPage+1);
}

void handleTouch(uint32_t now){
  if(now-lastTouchPollMs<25) return;
  lastTouchPollMs=now;
  bool pressed=false; TS_Point p;
  if(TOUCH_IRQ<0||digitalRead(TOUCH_IRQ)==LOW){
    if(ts.touched()){ p=ts.getPoint(); pressed=true; }
  }
  if(pressed){
    touchLastPressMs=now;
    if(!touchDown){
      touchDown=true; touchDownAt=now;
      int16_t sx,sy; mapTouch(p,sx,sy);
      if(touchDebug){
        logMsg(DBG_DATA,"touch raw x=%d y=%d z=%d -> screen %d,%d",p.x,p.y,p.z,sx,sy);
        tft.fillCircle(sx,sy,3,C_RED);
      }
      if(!touchFault) onTap(sx,sy);
    }else if(!touchFault&&now-touchDownAt>8000){
      touchFault=true;
      logMsg(DBG_ERR,"Touch reads a constant press - check T_CS (GPIO%d) wiring; disconnect display SDO if MISO is shared",TOUCH_CS);
    }
  }else if(touchDown&&now-touchLastPressMs>120){
    touchDown=false;
    if(touchFault){ touchFault=false; logMsg(DBG_INFO,"Touch released, controller responding normally"); }
  }
}

// =========================================================
//  BLE UART terminal
// =========================================================
class BleServerCb: public BLEServerCallbacks {
  void onConnect(BLEServer*) override    { bleConnected=true;  bleConnectEvent=true; }
  void onDisconnect(BLEServer*) override { bleConnected=false; bleDisconnectEvent=true; }
};
class BleRxCb: public BLECharacteristicCallbacks {
  char line[96]; size_t len=0;
  void onWrite(BLECharacteristic* c) override {
    auto v=c->getValue();                 // std::string (core 2.x) or String (core 3.x)
    const char* d=v.c_str(); size_t n=v.length();
    for(size_t i=0;i<=n;i++){
      char ch=i<n?d[i]:'\n';              // the end of a write also ends the command
      if(ch=='\r'||ch=='\n'){
        if(len&&!rxCmdReady){ memcpy(rxCmd,line,len); rxCmd[len]=0; rxCmdReady=true; }
        len=0;
      }else if(len<sizeof(line)-1) line[len++]=ch;
    }
  }
};

void setupBle(){
  BLEDevice::init(BLE_NAME);
  bleServer=BLEDevice::createServer();
  bleServer->setCallbacks(new BleServerCb());
  BLEService* svc=bleServer->createService(NUS_SERVICE_UUID);
  bleTx=svc->createCharacteristic(NUS_TX_UUID,BLECharacteristic::PROPERTY_NOTIFY);
#if defined(CONFIG_BLUEDROID_ENABLED)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
  bleTx->addDescriptor(new BLE2902());   // CCCD so terminals can enable notifications
#pragma GCC diagnostic pop
#endif
  BLECharacteristic* rx=svc->createCharacteristic(NUS_RX_UUID,
      BLECharacteristic::PROPERTY_WRITE|BLECharacteristic::PROPERTY_WRITE_NR);
  rx->setCallbacks(new BleRxCb());
  svc->start();
  BLEAdvertising* adv=BLEDevice::getAdvertising();
  adv->addServiceUUID(NUS_SERVICE_UUID);
  adv->setScanResponse(true);
  BLEDevice::startAdvertising();
}

void bleService(uint32_t now){
  if(bleConnectEvent){
    bleConnectEvent=false;
    bleTxHead=bleTxTail=0;
    logMsg(DBG_INFO,"BLE terminal connected");
    logMsg(DBG_DATA,"AeroShaft AI v" FW_VERSION " debug console. Type 'help'.");
  }
  if(bleDisconnectEvent){
    bleDisconnectEvent=false;
    bleAdvertiseAt=now+300;               // Bluedroid needs a moment before re-advertising
    logMsg(DBG_INFO,"BLE terminal disconnected");
  }
  if(bleAdvertiseAt&&(int32_t)(now-bleAdvertiseAt)>=0){ bleAdvertiseAt=0; BLEDevice::startAdvertising(); }
  if(!bleConnected||bleTxHead==bleTxTail||now-lastBleTxMs<12) return;
  lastBleTxMs=now;
  for(uint8_t k=0;k<2&&bleTxHead!=bleTxTail;k++){
    uint8_t chunk[20]; size_t n=0;   // 20 B fits the default ATT MTU of every client
    while(n<sizeof chunk&&bleTxTail!=bleTxHead){ chunk[n++]=bleTxq[bleTxTail]; bleTxTail=(bleTxTail+1)%BLE_TXQ_SIZE; }
    bleTx->setValue(chunk,n);
    bleTx->notify();
  }
}

// =========================================================
//  Debug console commands (USB Serial + BLE)
// =========================================================
void printStreamLine(){
  logMsg(DBG_DATA,"T+%lus VIB %.4fg z%+.1f | %s RH %s dp %s | SND %u rms %.1f b%.0f | HLT %.0f %s | XC %s %u%%",
    (unsigned long)(millis()/1000UL), vibrationRmsG, vibZ,
    dhtOnline?(String(temperatureC,1)+"C").c_str():"--",
    dhtOnline?(String(humidityPct,1)+"%").c_str():"--",
    dhtOnline?String(dewPointC,1).c_str():"--",
    acousticIndex, acousticRms, acousticBias,
    healthScore, healthStatus.c_str(), xcVerdict, fusionConfidence);
  logMsg(DBG_DATA,"       I %s %s | Tm %s | P %s | FFT %s z%+.1f imp %.1f/s | AI %s %u%% %s",
    cur.online?(String(cur.ampsAvg,2)+"A").c_str():"--", cur.running?"RUN":"IDLE",
    ds18.online?(String(ds18.tempC,1)+"C").c_str():"--",
    baro.online?(String(baro.pressurePa/100.0f,1)+"hPa").c_str():"--",
    soundClassName(snd.cls), snd.score, snd.impulseAvg,
    aiClassName(ai.stableClass), ai.confidence, ai.stableClass?(ai.corroborated?"CONFIRMED":"UNCONFIRMED"):"");
}

void printAi(){
  char ev[32];
  logMsg(DBG_DATA,"AI model: %s",AI_MODEL_INFO);
  logMsg(DBG_DATA,"Stable %s conf %u%% votes %u/%u %s | raw %s %.0f%% | %luus",aiClassName(ai.stableClass),ai.confidence,
         ai.agree,AI_HISTORY,ai.corroborated?"CONFIRMED":"UNCONFIRMED",aiClassName(ai.rawClass),ai.rawProb*100,(unsigned long)ai.inferUs);
  logMsg(DBG_DATA,"Evidence %s  novelty %.1f%s  label %d",aiEvidenceText(ai.evidence,ev,sizeof ev),ai.novelty,ai.unknown?" UNKNOWN":"",aiLabel);
  for(uint8_t c=0;c<AI_N_CLASSES;c++) logMsg(DBG_DATA,"  %u %-26s %5.1f%%",c,AI_CLASS_NAMES[c],ai.probs[c]*100);
  String f="Features:";
  for(uint8_t i=0;i<AI_N_FEATURES;i++){ f+=" "; f+=AI_FEATURE_NAMES[i]; f+="="; f+=String(ai.feat[i],2); if(f.length()>150){ logMsg(DBG_DATA,"%s",f.c_str()); f=" "; } }
  logMsg(DBG_DATA,"%s",f.c_str());
}

void printSound(){
  logMsg(DBG_DATA,"FFT %s  valid %d clean %u trans %u clip %u  (DMA %d ovf %lu restarts %lu frames %lu)",soundClassName(snd.cls),snd.valid,snd.framesClean,
         snd.framesTransient,snd.framesClipped,adcStreamActive(),(unsigned long)adcStreamOverflows(),(unsigned long)adcStreamRestarts(),(unsigned long)snd.framesTotal);
  logMsg(DBG_DATA,"Level %.1f dB  HF %.1f  LF %.1f  bands %.1f %.1f %.1f %.1f %.1f",snd.levelDb,snd.hfDb,snd.lfDb,
         snd.bandDb[0],snd.bandDb[1],snd.bandDb[2],snd.bandDb[3],snd.bandDb[4]);
  logMsg(DBG_DATA,"Peak %.0f Hz tonal %.1f dB (d %+.1f)  flat %.2f (d %+.2f)  centroid %.0f Hz  crest %.1f",snd.peakHz,snd.tonalDb,
         snd.tonalDelta,snd.flatness,snd.flatDelta,snd.centroidHz,snd.crest);
  logMsg(DBG_DATA,"z level %+.1f HF %+.1f LF %+.1f  persist %u/5  anomalous %d  impulses %.1f/s (total %lu)  baseline %s n=%u",
         snd.zLevel,snd.zHF,snd.zLF,snd.persist,snd.anomalous,snd.impulseAvg,(unsigned long)snd.transientsTotal,
         snd.baselineReady?"ready":"learning",snd.baselineN);
}

void printAlerts(){
  if(!alertCount){ logMsg(DBG_DATA,"No alerts raised since boot."); return; }
  for(uint8_t i=0;i<alertCount;i++){
    const Alert& a=alertHist[(alertHead+ALERT_HIST-1-i)%ALERT_HIST];
    logMsg(DBG_DATA,"#%lu %s %-8s %s (%u%%) t+%lus",(unsigned long)a.id,a.active?"ACTIVE  ":"resolved",sevName(a.sev),a.title,a.confidence,(unsigned long)a.tStart);
  }
  const Alert* m=alertMostSevere();
  if(m) alertPrint(*m,alertOut);
}

void printLifeTrace(){
  logMsg(DBG_DATA,"LifeTrace %s  runs %lu  reference %u/%u  degradation %.0f%%  trend %+.2f/run  worst %s",
         lt.active?"active":"needs current sensor",(unsigned long)ltp.runs,ltp.refRuns,LT_REF_RUNS,ltp.degradation,ltp.trendPerRun,lt.worst?lt.worst:"-");
  for(uint8_t i=0;i<LT_FEAT;i++)
    logMsg(DBG_DATA,"  %-16s last %8.3f  ref %8.3f  z %+.1f  drift %+.2f",ltFeatureName(i),lt.last[i],ltp.refMean[i],lt.lastZ[i],ltp.drift[i]);
  logMsg(DBG_DATA,"Physics: vib model %s resid z %+.1f | thermal %s rise %.1f exp %.1f resid %+.1f C",
         phys.vibReady?"ready":"learning",phys.vibResidZ,phys.thermReady?"ready":"learning",phys.riseC,phys.riseExpC,phys.thermResidC);
}

void printHelp(){
  logMsg(DBG_DATA,"Commands:");
  logMsg(DBG_DATA,"  status | sensors | xcheck | errors");
  logMsg(DBG_DATA,"  stream on|off   rate <ms>");
  logMsg(DBG_DATA,"  page <1-%u>   scenario <0-%u>",(unsigned)PAGE_COUNT,(unsigned)(SCENARIO_COUNT-1));
  logMsg(DBG_DATA,"  touch (raw debug)  tswap  tinvx  tinvy");
  logMsg(DBG_DATA,"  tcal <minx> <maxx> <miny> <maxy>");
  logMsg(DBG_DATA,"  sfs <counts>  (acoustic full scale, now %u)",acousticFullScale);
  logMsg(DBG_DATA,"  ai | alerts | sound | lifetrace       (v3.0 analytics)");
  logMsg(DBG_DATA,"  label <0-%u|-1>  feat on|off   (AI training data, see /features.csv)",(unsigned)(AI_N_CLASSES-1));
  logMsg(DBG_DATA,"  current | czero (current zero, motor OFF) | cwire divider|direct | cprobe (GPIO1 test)");
  logMsg(DBG_DATA,"  ctest <0-5> current self-test: 1 healthy 2 binding 3 unplugged 4 no divider 5 ACS712 on 3.3 V");
  logMsg(DBG_DATA,"  bzero (baro altitude zero) | save");
  logMsg(DBG_DATA,"  sndtest <0-10> acoustic self-test: 1 tap 2 grind 3 squeal 4 hum 5 rattle 6 music 7 speech 8 clap 9 env 10 bearing");
  logMsg(DBG_DATA,"  soundai        sound classifier: category, probabilities, false-positive statistics");
  logMsg(DBG_DATA,"  motor [on|off|stop|fwd|rev|<0-100>]  test-rig vibration motor (L298N)");
  logMsg(DBG_DATA,"  forecast | history [clear] | maint <note> | time <epoch>   predictive trends, fault/maintenance log");
  logMsg(DBG_DATA,"  i2c | baseline (reset all learning) | reboot");
}

void printStatus(){
  logMsg(DBG_DATA,"==== AeroShaft v" FW_VERSION " @ %lus ====",(unsigned long)(millis()/1000UL));
  logMsg(DBG_DATA,"Health  : %.1f %s (shown %.0f %s, scenario %u)",healthScore,healthStatus.c_str(),
         displayedHealthScore(),displayedHealthStatus().c_str(),demoScenario);
  logMsg(DBG_DATA,"Message : %s",healthMessage.c_str());
  logMsg(DBG_DATA,"MPU6050 : %s addr 0x%02X who 0x%02X |a| %.3fg trust %u %s",mpuOnline?"ONLINE":"OFFLINE",
         mpuAddress,mpuWhoAmI,gravityMeanG,trustVib,mpuFault);
  logMsg(DBG_DATA,"DHT22   : %s ok %lu fail %lu trust %u %s",dhtOnline?"ONLINE":"OFFLINE",
         (unsigned long)dhtReadsOk,(unsigned long)dhtReadsFail,trustTemp,dhtFault);
  logMsg(DBG_DATA,"KY-038  : bias %.0f floor %.1f fs %u trust %u %s  FFT %s (%s)",acousticBias,acousticFloor,acousticFullScale,trustSnd,sndFault,
         soundClassName(snd.cls),adcStreamActive()?"DMA":"polled");
  logMsg(DBG_DATA,"Current : %s %.2f A zero %.0f mV (VCC %.2f V, %.1f mV/A) noise %.3f A trust %u %s",cur.fitted?"FITTED":"absent",cur.ampsAvg,
         cur.zeroMv,cur.vccV,cur.sensMvPerA,cur.noiseA,cur.trust,cur.fault);
  if(cur.hint[0]) logMsg(DBG_DATA,"          %s",cur.hint);
  logMsg(DBG_DATA,"DS18B20 : %s %.2f C ok %lu fail %lu crc %lu trust %u %s",ds18.online?"ONLINE":"OFFLINE",ds18.tempC,
         (unsigned long)ds18.readsOk,(unsigned long)ds18.readsFail,(unsigned long)ds18.crcErrors,ds18.trust,ds18.fault);
  logMsg(DBG_DATA,"BMP280  : %s addr 0x%02X id 0x%02X %.2f hPa %.1f C trust %u %s vote %s",baro.online?"ONLINE":"OFFLINE",baro.addr,
         baro.chipId,baro.pressurePa/100.0f,baro.tempC,trustTempBaro,baro.fault,tempVote);
  logMsg(DBG_DATA,"X-check : %s conf %u%%",xcVerdict,fusionConfidence);
  logMsg(DBG_DATA,"AI      : %s %u%% %s  alerts active %u total %lu",aiClassName(ai.stableClass),ai.confidence,
         ai.corroborated?"confirmed":"unconfirmed",alertActiveCount(),(unsigned long)alertTotal);
  logMsg(DBG_DATA,"Touch   : %s taps %lu cal %d %d %d %d swap %d invx %d invy %d",touchFault?"STUCK":"OK",
         (unsigned long)touchTaps,touchCal[0],touchCal[1],touchCal[2],touchCal[3],touchSwapXY,touchInvX,touchInvY);
  logMsg(DBG_DATA,"Network : AP %s clients %u  BLE %s  heap %luK",AP_SSID,apClients,
         bleConnected?"linked":"advertising",(unsigned long)(ESP.getFreeHeap()/1024));
  logMsg(DBG_DATA,"Display : page %u/%u  errors %lu (type 'errors')",currentPage+1,(unsigned)PAGE_COUNT,(unsigned long)errTotal);
}

void printSensors(){
  logMsg(DBG_DATA,"MPU  ax %.3f ay %.3f az %.3f g  rms %.4f g  |a| %.3f",axG,ayG,azG,vibrationRmsG,gravityMeanG);
  logMsg(DBG_DATA,"DHT  T %.1f C  RH %.1f %%  dew %.1f C  slope %.2f C/min",temperatureC,humidityPct,dewPointC,tempSlopeCpm);
  logMsg(DBG_DATA,"SND  idx %u  rms %.1f  p2p %u  bias %.0f  floor %.1f",acousticIndex,acousticRms,acousticP2P,acousticBias,acousticFloor);
  logMsg(DBG_DATA,"CUR  %.3f A avg %.3f peak %.3f ripple %.0f%% dc %+.3f  raw %.0f mV (%.0f counts) sd %.1f  %s",cur.amps,cur.ampsAvg,cur.peakA,
         cur.rippleCv*100,cur.ampsDc,cur.rawMeanMv,cur.rawCounts,cur.rawSdMv,cur.running?"RUNNING":"IDLE");
  logMsg(DBG_DATA,"DS18 %.2f C  slope %.2f C/min  rise %.1f C  |  BMP %.2f hPa %.1f C alt %.2f m vs %.2f m/s",ds18.tempC,motorSlopeCpm,
         phys.riseC,baro.pressurePa/100.0f,baro.tempC,baro.altRelM,baro.vSpeedMs);
  logMsg(DBG_DATA,"SIM  lift %s F%u %.1f m  demo load %.2f A",liftState.c_str(),liftFloor,liftPositionM,currentSimA);
}

void printCurrent(){
  logMsg(DBG_DATA,"ACS712-20A on GPIO%d: %s, trust %u, %s",CUR_ADC_PIN,cur.online?"ONLINE":cur.fitted?"OFFLINE":"NOT FITTED",cur.trust,cur.fault);
  if(cur.hint[0]) logMsg(DBG_DATA,"  diagnosis: %s",cur.hint);
  logMsg(DBG_DATA,"  pin %.1f mV (%.1f counts) sd %.1f mV | wiring %s k %.3f",cur.rawMeanMv,cur.rawCounts,cur.rawSdMv,
         cur.wiring==CUR_WIRE_DIRECT?"direct":"divider",cur.divRatio);
  logMsg(DBG_DATA,"  zero %.1f mV -> VCC %.2f V, gain %.1f mV/A at the pin, noise %.3f A",cur.zeroMv,cur.vccV,cur.sensMvPerA,cur.noiseA);
  logMsg(DBG_DATA,"  now %.3f A rms, %+.3f A dc, avg %.3f A, peak(20 ms) %.3f A, ripple %.0f%%, %s, runs %lu",cur.amps,cur.ampsDc,cur.ampsAvg,
         cur.peakA,cur.rippleCv*100,cur.running?"RUNNING":"IDLE",(unsigned long)cur.runCount);
  logMsg(DBG_DATA,"  last start: starting %.2f A, running %.2f A, ratio %.1f | motor duty %.0f%%%s",cur.startPeakA,cur.runA,cur.inrushX,
         motor.dutyPct,motor.ramping?" ramping":"");
  if(isfinite(cur.probeMv)) logMsg(DBG_DATA,"  last pin probe: %.0f mV with pull-up -> source ~%.0f kOhm",cur.probeMv,cur.probeRsrcK);
}

void printCrossCheck(){
  logMsg(DBG_DATA,"Verdict %s  confidence %u%%",xcVerdict,fusionConfidence);
  logMsg(DBG_DATA,"  %s",xcDetail.c_str());
  logMsg(DBG_DATA,"Trust  MPU %u (%s)  DHT %u (%s)  SND %u (%s)",trustVib,mpuFault,trustTemp,dhtFault,trustSnd,sndFault);
  logMsg(DBG_DATA,"Trust  CUR %u (%s)  DS18 %u (%s)  BMP %u (%s)  temp vote %s",cur.trust,cur.fault,ds18.trust,ds18.fault,
         trustTempBaro,baro.fault,tempVote);
  logMsg(DBG_DATA,"High   cur %d (z %+.1f) motorT %d  phys vib z %+.1f therm %+.1f C",curHigh,curZ,motorTHigh,phys.vibResidZ,phys.thermResidC);
  logMsg(DBG_DATA,"Baseline %s  vib %.4f g  snd %.1f  temp %.1f C",blSnd.ready?"ready":"learning",blVib.mean,blSnd.mean,blTemp.mean);
  logMsg(DBG_DATA,"z-score  vib %+.2f  snd %+.2f  temp %+.2f  high: vib %d snd %d temp %d",vibZ,sndZ,tempZ,vibHigh,sndHigh,tempHigh);
}

void printErrors(){
  if(!errCount){ logMsg(DBG_DATA,"No warnings or errors logged."); return; }
  logMsg(DBG_DATA,"Last %u of %lu warnings/errors:",errCount,(unsigned long)errTotal);
  for(uint8_t i=0;i<errCount;i++){
    ErrEntry &e=errLog[(errHead+ERR_N-errCount+i)%ERR_N];
    logMsg(DBG_DATA,"  [%6lus] %c %s",(unsigned long)e.t,e.lvl,e.msg);
  }
}

void i2cScan(){
  uint8_t found=0;
  for(uint8_t a=1;a<127;a++){
    Wire.beginTransmission(a);
    if(Wire.endTransmission()==0){ logMsg(DBG_DATA,"  I2C device at 0x%02X",a); found++; }
  }
  logMsg(DBG_DATA,"I2C scan done: %u device(s) on SDA %d / SCL %d",found,I2C_SDA,I2C_SCL);
}

void handleCommand(char* line){
  while(*line==' ') line++;
  size_t n=strlen(line);
  while(n&&(line[n-1]==' '||line[n-1]=='\r'||line[n-1]=='\n')) line[--n]=0;
  if(!n) return;
  for(char* p=line;*p;p++) *p=tolower(*p);
  logMsg(DBG_DATA,"> %s",line);
  char* arg=strchr(line,' ');
  if(arg){ *arg++=0; while(*arg==' ') arg++; }
  if(!strcmp(line,"help")||!strcmp(line,"?")) printHelp();
  else if(!strcmp(line,"status"))  printStatus();
  else if(!strcmp(line,"sensors")) printSensors();
  else if(!strcmp(line,"xcheck"))  printCrossCheck();
  else if(!strcmp(line,"errors"))  printErrors();
  else if(!strcmp(line,"stream")){
    streamOn=!(arg&&!strcmp(arg,"off"));
    logMsg(DBG_DATA,"Stream %s every %lu ms",streamOn?"ON":"OFF",(unsigned long)streamPeriodMs);
  }else if(!strcmp(line,"rate")&&arg){
    streamPeriodMs=constrain(strtoul(arg,nullptr,10),500UL,60000UL);
    logMsg(DBG_DATA,"Stream period %lu ms",(unsigned long)streamPeriodMs);
  }else if(!strcmp(line,"page")&&arg){
    int v=atoi(arg);
    if(v>=1&&v<=PAGE_COUNT){ setPage(v-1); logMsg(DBG_DATA,"Page %d",v); }
    else logMsg(DBG_DATA,"Page must be 1-%u",(unsigned)PAGE_COUNT);
  }else if(!strcmp(line,"scenario")&&arg){
    int v=atoi(arg);
    if(v>=0&&v<SCENARIO_COUNT){ demoScenario=v; setPage(PG_SCENARIO); logMsg(DBG_DATA,"Scenario %d %s",v,scenarioName(v)); }
    else logMsg(DBG_DATA,"Scenario must be 0-%u",(unsigned)(SCENARIO_COUNT-1));
  }else if(!strcmp(line,"touch")){
    touchDebug=!touchDebug;
    logMsg(DBG_DATA,"Touch debug %s - tap the 4 corners and note raw x/y",touchDebug?"ON":"OFF");
  }else if(!strcmp(line,"tswap")){ touchSwapXY=!touchSwapXY; logMsg(DBG_DATA,"Touch swap XY %d",touchSwapXY); }
  else if(!strcmp(line,"tinvx")){ touchInvX=!touchInvX; logMsg(DBG_DATA,"Touch invert X %d",touchInvX); }
  else if(!strcmp(line,"tinvy")){ touchInvY=!touchInvY; logMsg(DBG_DATA,"Touch invert Y %d",touchInvY); }
  else if(!strcmp(line,"tcal")&&arg){
    int a,b,c,d;
    if(sscanf(arg,"%d %d %d %d",&a,&b,&c,&d)==4&&a!=b&&c!=d){
      touchCal[0]=a; touchCal[1]=b; touchCal[2]=c; touchCal[3]=d;
      logMsg(DBG_DATA,"Touch cal set %d %d %d %d (copy into touchCal[] to keep)",a,b,c,d);
    }else logMsg(DBG_DATA,"Usage: tcal <minx> <maxx> <miny> <maxy>");
  }else if(!strcmp(line,"sfs")&&arg){
    acousticFullScale=constrain(atoi(arg),5,2000);
    logMsg(DBG_DATA,"Acoustic full scale %u RMS counts",acousticFullScale);
  }else if(!strcmp(line,"i2c")) i2cScan();
  else if(!strcmp(line,"baseline")){ resetBaselines(); saveLearned(); logMsg(DBG_DATA,"Baselines, physics models and LifeTrace reset - learning for %u s",BASELINE_WARMUP_S); }
  else if(!strcmp(line,"ai"))        printAi();
  else if(!strcmp(line,"alerts"))    printAlerts();
  else if(!strcmp(line,"sound"))     printSound();
  else if(!strcmp(line,"soundai")){
    logMsg(DBG_DATA,"Sound: %s %u%% (raw %s %.0f%%) active %d act %+.1f dB bg %.1f dB | mech %s votes %u/6 | %luus",sclsName(scls.cat),scls.conf,
           sclsName(scls.rawCat),scls.rawProb*100,scls.active,snd.actDb,snd.bgDb,scls.mechConfirmed?"CONFIRMED":"no",scls.mechVotes,(unsigned long)scls.inferUs);
    logMsg(DBG_DATA,"  p: normal %.0f mech %.0f music %.0f speech %.0f env %.0f impact %.0f",scls.probs[0]*100,scls.probs[1]*100,
           scls.probs[2]*100,scls.probs[3]*100,scls.probs[4]*100,scls.probs[5]*100);
    logMsg(DBG_DATA,"  seconds: normal %lu mech %lu music %lu speech %lu env %lu impact %lu uncertain %lu",(unsigned long)scls.secs[0],(unsigned long)scls.secs[1],
           (unsigned long)scls.secs[2],(unsigned long)scls.secs[3],(unsigned long)scls.secs[4],(unsigned long)scls.secs[5],(unsigned long)scls.secs[6]);
    logMsg(DBG_DATA,"  old spectral rule flagged %lu s, %lu s suppressed as non-mechanical; mech confirmed %lu s (corroborated %lu, not %lu)",
           (unsigned long)scls.legacyFlagged,(unsigned long)scls.legacySuppressed,(unsigned long)scls.mechConfirmedSecs,
           (unsigned long)scls.mechCorroboratedSecs,(unsigned long)scls.mechUncorroboratedSecs);
    logMsg(DBG_DATA,"  model: %s",sclsModelInfo());
  }
  else if(!strcmp(line,"lifetrace")||!strcmp(line,"lt")) printLifeTrace();
  else if(!strcmp(line,"label")&&arg){
    int v=atoi(arg);
    if(v>=-1&&v<AI_N_CLASSES){ aiLabel=v; logMsg(DBG_DATA,"Training label %d (%s)",v,v<0?"unlabelled":AI_CLASS_NAMES[v]); }
    else logMsg(DBG_DATA,"Label must be -1..%u",(unsigned)(AI_N_CLASSES-1));
  }else if(!strcmp(line,"feat")){
    featStream=!(arg&&!strcmp(arg,"off"));
    logMsg(DBG_DATA,"Feature CSV stream on USB %s (label %d)",featStream?"ON":"OFF",aiLabel);
  }else if(!strcmp(line,"czero")){
    currentStartZeroCal();
    logMsg(DBG_DATA,motor.dutyPct>0.5f?"Current zero calibration starts 2 s after the motor stops":"Current zero calibration (2 s, motor off)");
  }
  else if(!strcmp(line,"cwire")){
    if(arg&&(!strcmp(arg,"divider")||!strcmp(arg,"direct"))){
      uint8_t w=!strcmp(arg,"direct")?CUR_WIRE_DIRECT:CUR_WIRE_DIVIDER;
      currentSetWiring(w); prefs.putUChar("cwire",w); prefs.remove("czero");
      logMsg(DBG_DATA,"Current sensor wiring %s (k %.3f) - zero calibration restarted",arg,cur.divRatio);
    }else logMsg(DBG_DATA,"Usage: cwire divider|direct  (now %s, k %.3f)",cur.wiring==CUR_WIRE_DIRECT?"direct":"divider",cur.divRatio);
  }
  else if(!strcmp(line,"cprobe")){ currentStartProbe(); logMsg(DBG_DATA,"GPIO1 pull-up probe requested (runs only while the sensor is not fitted)"); }
  else if(!strcmp(line,"current")||!strcmp(line,"cur")) printCurrent();
  else if(!strcmp(line,"ctest")){
    if(arg&&isdigit((unsigned char)arg[0])){
      int v=atoi(arg);
      if(v>=0&&v<CURTEST_N){ curTestSet(v); logMsg(DBG_DATA,"Current self-test: %s%s",curTestName(v),v?" (synthetic ACS712 signal replaces GPIO1; learning restored afterwards)":""); }
      else logMsg(DBG_DATA,"ctest 0-%u",(unsigned)(CURTEST_N-1));
    }
    if(curTest) logMsg(DBG_DATA,"TEST %s %lus | true: mean %+.3f rms %.3f start %.3f A | measured: rms %.3f avg %.3f dc %+.3f peak %.3f, start %.2f run %.2f A",
                       curTestName(curTest),(unsigned long)((millis()-curTestStartMs)/1000UL),ctTrueMean,ctTrueRms,ctTrueStart,
                       cur.amps,cur.ampsAvg,cur.ampsDc,cur.peakA,cur.startPeakA,cur.runA);
    else logMsg(DBG_DATA,"ctest <n>: 0 off 1 healthy 2 binding 3 unplugged 4 no divider 5 ACS712 on 3.3 V");
  }
  else if(!strcmp(line,"bzero")){ baroRezero(); logMsg(DBG_DATA,"Barometric altitude re-zeroed"); }
  else if(!strcmp(line,"save")){ saveLearned(); logMsg(DBG_DATA,"Learned models saved to NVS"); }
  else if(!strcmp(line,"api")||!strcmp(line,"alertsjson")||!strcmp(line,"infojson")){   // same JSON as /api /alerts /info (USB only)
    String j=!strcmp(line,"api")?buildApiJson():!strcmp(line,"infojson")?buildInfoJson():alertsJson();
    Serial.print("JSON "); Serial.print(j); Serial.println();
  }
  else if(!strcmp(line,"history")){
    if(arg&&!strcmp(arg,"clear")){ flogClear(); logMsg(DBG_DATA,"Fault history cleared"); }
    else{
      logMsg(DBG_DATA,"Fault history: %lu records, %lu bytes, clock %s, boot #%lu (newest 15):",(unsigned long)flogCount(),
             (unsigned long)flogBytes(),flogTimeSynced()?"synced":"not synced (uptime only)",(unsigned long)bootCount);
      flogStreamJson(15,"all",[](const String& s){ Serial.print(s); });
      Serial.println();
    }
  }
  else if(!strcmp(line,"maint")&&arg){
    logMsg(DBG_DATA,flogMaintenance(String(arg),0,"console")?"Maintenance note logged":"History storage unavailable");
  }
  else if(!strcmp(line,"time")&&arg){
    flogSetTime(strtoul(arg,nullptr,10));
    logMsg(DBG_DATA,"Clock %s (epoch %lu)",flogTimeSynced()?"set":"NOT set - epoch must be > 1600000000",(unsigned long)flogNow());
  }
  else if(!strcmp(line,"forecast")){
    for(uint8_t i=0;i<FC_N;i++){ const Forecast& f=fc[i];
      logMsg(DBG_DATA,"%-18s %s now %.3f %s  trend %+.4f/min  limit %.2f  ETA %s min  R2 %.2f  n %u",f.name,f.valid?"TREND":"-    ",
             f.value,f.unit,f.slopePerMin,f.limit,isfinite(f.etaMin)?String(f.etaMin,1).c_str():"--",f.r2,f.n); }
    logMsg(DBG_DATA,"Context %u %s%s",opCtx,ctxName(),ctxSettling(millis())?" (settling)":"");
  }
  else if(!strcmp(line,"motor")){
    // motor | motor on | motor off | motor stop | motor <0-100> | motor fwd | motor rev
    if(!arg||!*arg){}
    else if(!strcmp(arg,"on"))   motorCommand(1,-1,-1,"console");
    else if(!strcmp(arg,"off"))  motorCommand(0,-1,-1,"console");
    else if(!strcmp(arg,"stop")) motorEmergencyStop("console");
    else if(!strcmp(arg,"fwd"))  motorCommand(-1,-1,0,"console");
    else if(!strcmp(arg,"rev"))  motorCommand(-1,-1,1,"console");
    else if(isdigit((unsigned char)arg[0])) motorCommand(-1,atoi(arg),-1,"console");
    else logMsg(DBG_DATA,"Usage: motor [on|off|stop|fwd|rev|<0-100>]");
    logMsg(DBG_DATA,"Motor %s speed %u%% duty %.1f%% (target %.1f%%) %s%s PWM %lu Hz %s, run %lus, starts %lu",
           motor.on?"ON":"OFF",motor.speedPct,motor.dutyPct,motor.targetDuty,motor.reverse?"REV":"FWD",motor.ramping?" ramping":"",
           (unsigned long)MOTOR_PWM_HZ,motor.pwmOk?"ok":"FAILED",motor.on?(unsigned long)((millis()-motor.onSinceMs)/1000UL):0UL,(unsigned long)motor.starts);
    logMsg(DBG_DATA,"  LEDC duty register %lu/%u (%lu Hz)  IN1=%d IN2=%d",(unsigned long)ledcRead(MOTOR_ENA_PIN),(1u<<MOTOR_PWM_BITS)-1,
           (unsigned long)ledcReadFreq(MOTOR_ENA_PIN),digitalRead(MOTOR_IN1_PIN),digitalRead(MOTOR_IN2_PIN));
  }
  else if(!strcmp(line,"sndtest")&&arg){
    int v=atoi(arg);
    if(v>=0&&v<SNDTEST_N){ sndInject=v; injLp=injLp2=0; injN=0; logMsg(DBG_DATA,"Acoustic self-test: %s%s",sndTestName(v),v?" (added to live mic; learning paused)":""); }
    else logMsg(DBG_DATA,"sndtest 0-10: 0 off 1 tap 2 grinding 3 squeal 4 hum 5 rattle 6 music 7 speech 8 clapping 9 environment 10 bearing");
  }
  else if(!strcmp(line,"reboot")){
    logMsg(DBG_DATA,"Rebooting...");
    for(uint32_t t=millis();millis()-t<400;) bleService(millis());
    ESP.restart();
  }
  else logMsg(DBG_DATA,"Unknown command '%s' - type help",line);
}

void pollSerialCommands(){
  static char buf[96]; static uint8_t n=0;
  while(Serial.available()){
    char c=(char)Serial.read();
    if(c=='\r'||c=='\n'){ if(n){ buf[n]=0; handleCommand(buf); n=0; } }
    else if(n<sizeof(buf)-1) buf[n++]=c;
  }
  if(rxCmdReady){
    char cmd[sizeof rxCmd];
    memcpy(cmd,rxCmd,sizeof cmd);
    rxCmdReady=false;
    handleCommand(cmd);
  }
}

// =========================================================
//  1 s analytics tick
// =========================================================
void oneSecondTick(uint32_t now){
  if(vibrationSamples>0) vibrationRmsG=sqrtf(vibrationSqSum/vibrationSamples);
  else if(!mpuOnline) vibrationRmsG=0;
  if(gravityN>0) gravityMeanG=gravitySum/gravityN;
  vibPeakG=vibPeakAcc;
  vibCrest=(vibrationSamples>0&&vibrationRmsG>0.002f)?vibPeakG/vibrationRmsG:2.7f;
  vibrationSqSum=0; vibrationSamples=0; gravitySum=0; gravityN=0; vibPeakAcc=0;

  // ---- Acoustic FFT + current: close the 1 s analysis window ----
  updateOpContext(now);
  const bool settling=ctxSettling(now);
  uint8_t op=opCtx;
  soundFinishSecond(op);
  updateAcousticIndex();
  sclsStep(snd.anomalous);              // sound category: mechanical vs music/speech/noise/impact
  currentFinishSecond();

  emaUpdate(vibShort,mpuOnline?vibrationRmsG:NAN,0.3f);
  emaUpdate(sndShort,(float)acousticIndex,0.3f);
  emaUpdate(tempShort,dhtOnline?temperatureC:NAN,0.3f);
  tempSlopeCpm=temperatureSlopePerMin();
  motorSlopeCpm=ds18.online?ds18.slopeCpm:tempSlopeCpm;

  // ---- PAE-AD physics models (learn only while everything is normal) ----
  bool ambOk; float amb=ambientC(ambOk);
  PhysicsInputs pin={vibrationRmsG,mpuOnline&&trustVib>=50, cur.ampsAvg,curUsable(),cur.running,
                     ds18.tempC,ds18Usable(), amb,ambOk, analyticsNormal&&!settling};
  physicsUpdate(pin);

  const char* prevVerdict=xcVerdict;
  String prevStatus=healthStatus;
  runCrossCheck(now);
  calculateHealth();

  // ---- Time-to-limit forecasts (predictive part) ----
  fcPush(FC_MOTOR_T,ds18.tempC,ds18Usable()&&!phys.probeDecoupled,MOTOR_T_WARN_C);
  fcPush(FC_CURRENT,cur.ampsAvg,curUsable(),CUR_WARN_X*CUR_RATED_A);
  fcPush(FC_VIB,vibAbs(),mpuOnline&&trustVib>=50&&!settling,VIB_WARN_G);
  fcPush(FC_AIR_T,temperatureC,dhtOnline&&isfinite(temperatureC)&&trustTemp>=50,TEMP_WARN_C);

  // ---- On-device AI ----
  float feat[AI_N_FEATURES], trustF;
  assembleFeatures(feat,trustF);
  uint8_t prevAi=ai.stableClass;
  aiStep(feat,trustF);
  recordFeatures(feat);
  if(prevAi!=ai.stableClass)
    logMsg(ai.stableClass==AI_NORMAL?DBG_INFO:DBG_WARN,"AI diagnosis %s -> %s (%u%%, %s)",aiClassName(prevAi),
           aiClassName(ai.stableClass),ai.confidence,ai.corroborated?"confirmed":"unconfirmed");

  analyticsNormal=!vibHigh&&!sndHigh&&!curHigh&&!motorTHigh&&!tempHigh&&
                  (ai.stableClass==AI_NORMAL||ai.stableClass==AI_EXTERNAL)&&!ai.unknown&&
                  strcmp(xcVerdict,"SENSOR FAULT")!=0;

  // Learn "normal" only from samples that are trusted and not anomalous,
  // so a developing fault stays visible as drift instead of being absorbed.
  if(trustVib>=50&&!vibHigh&&!settling) baselineLearn(blVib,vibShort);
  const bool sndQuietOrNormal=!scls.active||scls.cat==SCAT_NORMAL;
  if(trustSnd>=50&&!sndHigh&&!sndInject&&!testCtx()&&sndQuietOrNormal) baselineLearn(blSnd,sndShort);
  if(trustTemp>=50&&!tempHigh) baselineLearn(blTemp,tempShort);
  if(trustSnd>=50&&!sndHigh&&analyticsNormal&&!sndInject&&!settling&&sndQuietOrNormal) soundLearn(op);
  if(curUsable()&&analyticsNormal&&!settling) baselineLearn(blCur[op],cur.ampsAvg);
  if(dhtOnline&&isfinite(temperatureC)&&baro.online&&baro.trust>=50&&
     (!blTOff.ready||fabsf(baro.tempC-temperatureC-blTOff.mean)<TEMP_DISAGREE_C))
    baselineLearn(blTOff,baro.tempC-temperatureC);

  // ---- LifeTrace run fingerprints ----
  ltUpdate(cur.online&&!curTest,cur.running,cur.ampsAvg,vibrationRmsG,mpuOnline&&trustVib>=50,
           snd.levelDb,snd.valid&&trustSnd>=50&&!sclsExternal(),phys.riseC,isfinite(phys.riseC),analyticsNormal);

  evaluateAlerts(now);
  recordTrendSample(); recordCsvSample();

  // ---- Sensor presence changes ----
  static bool pCur=false, pDs=false, pBaro=false;
  if(cur.online!=pCur){
    pCur=cur.online;
    if(pCur) logMsg(DBG_INFO,"Current sensor online (zero %.0f mV)",cur.zeroMv);
    else     logMsg(DBG_ERR,"Current sensor offline: %s",cur.fault);
  }
  if(ds18.online!=pDs){ pDs=ds18.online; logMsg(pDs?DBG_INFO:DBG_ERR,pDs?"DS18B20 online on GPIO%d: %.2f C":"DS18B20 offline on GPIO%d",DS18B20_PIN,ds18.tempC); }
  if(baro.online!=pBaro){ pBaro=baro.online; logMsg(pBaro?DBG_INFO:DBG_ERR,pBaro?"BMP280 online at 0x%02X":"BMP280 offline (last 0x%02X)",baro.addr); }
  float zmv;
  if(currentTakeZeroSaved(zmv)&&!curTest){ prefs.putFloat("czero",zmv); logMsg(DBG_INFO,"Current zero %.0f mV stored",zmv); }

  // ---- Persist learned models ----
  if(now-lastNvsSaveMs>NVS_SAVE_MS){ lastNvsSaveMs=now; saveLearned(); }
  else if(lt.dirty&&now-lastLtSaveMs>60000UL){ lastLtSaveMs=now; prefs.putBytes("lt",&ltp,sizeof ltp); lt.dirty=false; }

  if(strcmp(prevVerdict,xcVerdict)){
    bool serious=!strcmp(xcVerdict,"SENSOR FAULT")||!strcmp(xcVerdict,"CORROBORATED ANOMALY");
    logMsg(serious?DBG_WARN:DBG_INFO,"Cross-check %s -> %s: %s",prevVerdict,xcVerdict,xcDetail.c_str());
  }
  if(prevStatus!=healthStatus)
    logMsg((healthStatus=="WARNING"||healthStatus=="CRITICAL")?DBG_ERR:DBG_INFO,"Health %s -> %s (%.0f)",prevStatus.c_str(),healthStatus.c_str(),healthScore);

  uint8_t cl=WiFi.softAPgetStationNum();
  if(cl!=apClients){ logMsg(DBG_INFO,"Wi-Fi AP clients: %u",cl); apClients=cl; }
}

// =========================================================
//  setup / loop
// =========================================================
void setup(){
  // Test-rig motor: driver disabled before anything else (never starts after a reboot)
  motorBegin();
  // Deselect both SPI devices before anything touches the shared bus
  pinMode(TFT_CS,OUTPUT);   digitalWrite(TFT_CS,HIGH);
  pinMode(TOUCH_CS,OUTPUT); digitalWrite(TOUCH_CS,HIGH);
  pinMode(RELAY_PIN,OUTPUT); digitalWrite(RELAY_PIN,LOW);
  pinMode(BOOT_BTN_PIN,INPUT_PULLUP);
  if(TOUCH_IRQ>=0) pinMode(TOUCH_IRQ,INPUT_PULLUP);
  Serial.begin(115200);
#if ARDUINO_USB_CDC_ON_BOOT
  Serial.setTxTimeoutMs(0);   // never stall the loop when no USB host is reading
#endif
  delay(200);

  analogReadResolution(12);

  // TFT init (library performs the hardware reset on TFT_RST)
  pinMode(TFT_BL,OUTPUT); digitalWrite(TFT_BL,HIGH);
  displaySpi.begin(TFT_SCK,TFT_MISO,TFT_MOSI,-1);
  tft.begin(TFT_SPI_HZ); tft.setRotation(1); tft.setTextWrap(false);
  tft.cp437(true);
  uint8_t madctl=tft.readcommand8(ILI9341_RDMADCTL);   // needs MISO; 0x00/0xFF = no readback
  // Touch init on the same bus (or its own bus)
#if TOUCH_SHARED_SPI
  ts.begin(displaySpi);
#else
  touchSpi.begin(TOUCH_SCK,TOUCH_MISO,TOUCH_MOSI,-1);
  ts.begin(touchSpi);
#endif
  ts.setRotation(1);

  // Boot splash (1 s)
  tft.fillScreen(C_BG);
  tft.fillRect(0,0,320,29,C_PANEL);
  tft.fillRect(0,29,320,2,C_BLUE);
  tftText(8,7,C_WHITE,2,"AEROSHAFT"); tftText(122,7,C_CYAN,2,"AI");
  tftText(52,90,C_CYAN,2,"KONE ELEVATOR");
  tftText(52,118,C_MUTED,1,"PREDICTIVE MAINTENANCE v" FW_VERSION);
  tftText(52,136,C_MUTED,1,"Initialising sensors...");
  delay(1000);

  logMsg(DBG_INFO,"AeroShaft AI v" FW_VERSION " booting");
  motorSetLogger([](const char* m){ logMsg(DBG_INFO,"%s",m); });
  logMsg(motor.pwmOk?DBG_INFO:DBG_ERR,"Test motor: L298N ENA GPIO%d (%lu Hz PWM %s) IN1 GPIO%d IN2 GPIO%d - OFF",
         MOTOR_ENA_PIN,(unsigned long)MOTOR_PWM_HZ,motor.pwmOk?"ok":"FAILED",MOTOR_IN1_PIN,MOTOR_IN2_PIN);
  logMsg(DBG_INFO,"TFT MADCTL readback 0x%02X%s",madctl,(madctl==0x00||madctl==0xFF)?" (no MISO readback - OK if display SDO is unconnected)":"");

  // Sensors
  Wire.begin(I2C_SDA,I2C_SCL); Wire.setClock(100000); Wire.setTimeOut(20);
  mpuOnline=detectMpu();
  if(mpuOnline) logMsg(DBG_INFO,"MPU6050 at 0x%02X (WHO_AM_I 0x%02X)",mpuAddress,mpuWhoAmI);
  else          logMsg(DBG_ERR,"MPU6050 not found on SDA %d / SCL %d",I2C_SDA,I2C_SCL);
  if(baroBegin()) logMsg(DBG_INFO,"BMP280 at 0x%02X (chip id 0x%02X%s) - no conflict with MPU6050 0x68/0x69",baro.addr,baro.chipId,baro.isBme?", BME280":"");
  else            logMsg(DBG_WARN,"BMP280 not found at 0x76/0x77 (optional)");
  dht.begin();
  lastDhtReadMs=millis();   // first DHT22 read after one full period (sensor warm-up)
  ds18Begin(DS18B20_PIN);

  // Learned models from flash, then the analog DMA stream
  prefs.begin("aeroshaft",false);
  bootCount=prefs.getUInt("boots",0)+1; prefs.putUInt("boots",bootCount);
  fcInit();
  if(flogBegin(bootCount)) logMsg(DBG_INFO,"Fault history: %lu records (%lu bytes), boot #%lu",(unsigned long)flogCount(),(unsigned long)flogBytes(),(unsigned long)bootCount);
  else                     logMsg(DBG_ERR,"Fault history storage (LittleFS) unavailable - history kept in RAM only");
  alertSetHook(flogAlertEvent);
  physicsReset();
  loadLearned();
  currentBegin(CUR_ADC_PIN,prefs.getFloat("czero",NAN),prefs.getUChar("cwire",CUR_WIRE_DIVIDER));
  logMsg(DBG_INFO,"AI: %s",AI_MODEL_INFO);

  // Wi-Fi AP
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID,AP_PASS);
  delay(150);
  setupWeb();

  // BLE debug terminal
  setupBle();

  logMsg(DBG_INFO,"SSID %s | Dashboard http://%s",AP_SSID,WiFi.softAPIP().toString().c_str());
  logMsg(DBG_INFO,"BLE terminal '%s' (Nordic UART) - type 'help'",BLE_NAME);

  // Start the analog DMA last: Wi-Fi/BLE start-up would otherwise overflow its pool
  if(adcStreamBegin(KY038_AO,CUR_ADC_PIN))
    logMsg(DBG_INFO,"ADC DMA: KY-038 GPIO%d + current GPIO%d at %lu Hz each",KY038_AO,CUR_ADC_PIN,(unsigned long)ADC_PER_CH_HZ);
  else{
    analogSetPinAttenuation(KY038_AO,ADC_11db);     // ~0-3.1 V; no pinMode() on ADC pins
    analogSetPinAttenuation(CUR_ADC_PIN,ADC_11db);
    logMsg(DBG_WARN,"ADC DMA unavailable - using polled 32 ms frames");
  }

  updateLiftSimulation(millis());
  serviceAnalog(millis());
  oneSecondTick(millis());
  drawStaticTft(); drawTftDynamic(millis());
  lastTickMs=millis();
}

void loop(){
  const uint32_t now=millis();
  motorService(now);            // non-blocking soft start/stop of the test-rig motor
  server.handleClient();
  handleBootButton();
  handleTouch(now);
  pollSerialCommands();

  // Full static redraw when page changes
  if(needFullDraw){ needFullDraw=false; drawStaticTft(); drawTftDynamic(now); lastTftMs=now; }

  updateLiftSimulation(now);

  // MPU6050 sampling @ 50 Hz
  if(now-lastMpuSampleMs>=20){
    lastMpuSampleMs=now;
    if(mpuOnline){
      if(!readMpu()){
        if(++mpuReadFailures>=5){
          mpuOnline=false; mpuReadFailures=0;
          logMsg(DBG_ERR,"MPU6050 offline (5 I2C read failures) - check SDA %d / SCL %d",I2C_SDA,I2C_SCL);
        }
      }else{
        mpuReadFailures=0;
        if(mpuSameCount>=50&&mpuSameCount%250==50){
          if(!mpuFrozen) logMsg(DBG_ERR,"MPU6050 output frozen (identical samples) - re-initialising");
          mpuFrozen=true; detectMpu();
        }else if(mpuFrozen&&mpuSameCount==0){
          mpuFrozen=false; logMsg(DBG_INFO,"MPU6050 output live again");
        }
      }
    }else if(now-mpuLastSuccessMs>4000){
      if(detectMpu()){ mpuOnline=true; mpuFrozen=false; logMsg(DBG_INFO,"MPU6050 reconnected at 0x%02X",mpuAddress); }
      mpuLastSuccessMs=now;
    }
  }
  // KY-038 + current: drain the ADC DMA (analysis happens per frame)
  serviceAnalog(now);
  ds18Service(now);
  baroService(now);

  // DHT22 @ 2.5 s
  // An absent DHT22 makes the library spin with interrupts masked, so retry it
  // every 10 s instead of 2.5 s while it is offline
  uint32_t dhtPeriod=(!dhtOnline&&dhtFailStreak>=3)?10000UL:DHT_PERIOD_MS;
  if(now-lastDhtReadMs>=dhtPeriod){ lastDhtReadMs=now; readDht(now); }

  // RMS, cross-check, health, trend @ 1 s
  if(now-lastTickMs>=1000){ lastTickMs=now; oneSecondTick(now); }

  if(streamOn&&now-lastStreamMs>=streamPeriodMs){ lastStreamMs=now; printStreamLine(); }

  if(now-lastTftMs>=160){ lastTftMs=now; drawTftDynamic(now); }

  bleService(now);
}
