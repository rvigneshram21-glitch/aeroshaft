#include "ds18b20_sensor.h"
#include "driver/gpio.h"
#include "esp_rom_sys.h"

Ds18State ds18={};

static gpio_num_t owPin=GPIO_NUM_NC;
static portMUX_TYPE owMux=portMUX_INITIALIZER_UNLOCKED;
enum Ds18Phase : uint8_t { DS_PROBE, DS_CONVERTING };
static Ds18Phase phase=DS_PROBE;
static uint32_t phaseAt=0;
static uint8_t  failStreak=0;
static float    pendingT=NAN;
static float    hist[7]; static uint8_t histN=0, histHead=0; static uint32_t lastHistMs=0;

const uint32_t DS_CONV_MS   = 800;     // 12-bit conversion is 750 ms max
const uint32_t DS_PERIOD_MS = 1000;
const float    DS_MAX_STEP  = 4.0f;    // degC between two 1 s reads = glitch

// ---------------- 1-Wire primitives (Maxim AN126 standard timing) ----------------
static inline void owLow(){ gpio_set_level(owPin,0); }
static inline void owRelease(){ gpio_set_level(owPin,1); }
static inline int  owRead(){ return gpio_get_level(owPin); }

static bool owReset(){
  owLow(); esp_rom_delay_us(480);
  portENTER_CRITICAL(&owMux);
  owRelease(); esp_rom_delay_us(70);
  bool presence=(owRead()==0);
  portEXIT_CRITICAL(&owMux);
  esp_rom_delay_us(410);
  return presence;
}
static void owWriteBit(uint8_t b){
  portENTER_CRITICAL(&owMux);
  owLow();
  if(b){ esp_rom_delay_us(6);  owRelease(); esp_rom_delay_us(64); }
  else { esp_rom_delay_us(60); owRelease(); esp_rom_delay_us(10); }
  portEXIT_CRITICAL(&owMux);
}
static uint8_t owReadBit(){
  portENTER_CRITICAL(&owMux);
  owLow(); esp_rom_delay_us(3); owRelease(); esp_rom_delay_us(10);
  uint8_t b=owRead();
  portEXIT_CRITICAL(&owMux);
  esp_rom_delay_us(53);
  return b;
}
static void owWrite(uint8_t v){ for(uint8_t i=0;i<8;i++){ owWriteBit(v&1); v>>=1; } }
static uint8_t owReadByte(){ uint8_t v=0; for(uint8_t i=0;i<8;i++) v|=owReadBit()<<i; return v; }

static uint8_t crc8(const uint8_t* d, uint8_t n){
  uint8_t c=0;
  while(n--){
    uint8_t in=*d++;
    for(uint8_t i=0;i<8;i++){ uint8_t mix=(c^in)&1; c>>=1; if(mix) c^=0x8C; in>>=1; }
  }
  return c;
}

// ---------------- DS18B20 ----------------
static bool readRom(){
  if(!owReset()) return false;
  owWrite(0x33);                                   // READ ROM (single device on the bus)
  for(uint8_t i=0;i<8;i++) ds18.rom[i]=owReadByte();
  return crc8(ds18.rom,7)==ds18.rom[7]&&(ds18.rom[0]==0x28);
}
static void configure12bit(){
  if(!owReset()) return;
  owWrite(0xCC); owWrite(0x4E);                    // WRITE SCRATCHPAD: TH, TL, config
  owWrite(0x4B); owWrite(0x46); owWrite(0x7F);     // 12-bit resolution
}
static bool startConversion(){
  if(!owReset()) return false;
  owWrite(0xCC); owWrite(0x44);
  return true;
}
static bool readScratchpad(float &t, bool &powerOnValue){
  if(!owReset()) return false;
  owWrite(0xCC); owWrite(0xBE);
  uint8_t s[9];
  for(uint8_t i=0;i<9;i++) s[i]=owReadByte();
  bool allFF=true; for(uint8_t i=0;i<9;i++) if(s[i]!=0xFF) allFF=false;
  if(allFF) return false;
  if(crc8(s,8)!=s[8]){ ds18.crcErrors++; return false; }
  int16_t raw=(int16_t)((s[1]<<8)|s[0]);
  t=raw/16.0f;
  powerOnValue=(raw==0x0550);                      // 85.0 C = conversion never ran
  return true;
}

static void markFail(const char* why){
  ds18.readsFail++;
  if(failStreak<255) failStreak++;
  if(failStreak>=3&&ds18.online){ ds18.online=false; ds18.tempC=NAN; }
  if(!ds18.online){ ds18.trust=0; ds18.fault=ds18.everSeen?"OFFLINE":"NOT FITTED"; }
  else { ds18.trust=70; ds18.fault=why; }
}

void ds18Begin(uint8_t pin){
  owPin=(gpio_num_t)pin;
  gpio_reset_pin(owPin);
  gpio_set_direction(owPin,GPIO_MODE_INPUT_OUTPUT_OD);
  gpio_set_pull_mode(owPin,GPIO_PULLUP_ONLY);      // weak; the 4.7k external pull-up is required
  gpio_set_level(owPin,1);
  ds18.tempC=NAN; ds18.fault="NOT FITTED"; ds18.trust=0;
  phase=DS_PROBE; phaseAt=0;
}

void ds18Service(uint32_t now){
  if(owPin==GPIO_NUM_NC) return;
  if(phase==DS_PROBE){
    if(now-phaseAt<(ds18.online?DS_PERIOD_MS-DS_CONV_MS:2000)) return;
    phaseAt=now;
    if(!ds18.online&&!ds18.everSeen){
      if(!readRom()){ markFail("NO PRESENCE"); return; }
      configure12bit();
    }
    if(startConversion()) phase=DS_CONVERTING;
    else markFail("NO PRESENCE");
    return;
  }
  // DS_CONVERTING
  if(now-phaseAt<DS_CONV_MS) return;
  phase=DS_PROBE; phaseAt=now;
  float t; bool por=false;
  if(!readScratchpad(t,por)){ markFail("CRC / READ ERROR"); return; }
  if(por){ markFail("POWER-ON 85C VALUE"); return; }
  if(t<-55.0f||t>125.0f){ markFail("OUT OF RANGE"); return; }
  // Physical plausibility: reject a single implausible jump, accept if confirmed
  if(isfinite(ds18.tempC)&&fabsf(t-ds18.tempC)>DS_MAX_STEP){
    if(!(isfinite(pendingT)&&fabsf(t-pendingT)<1.0f)){ pendingT=t; ds18.trust=60; ds18.fault="IMPLAUSIBLE STEP"; return; }
  }
  pendingT=NAN;
  ds18.tempC=t; ds18.readsOk++; failStreak=0;
  ds18.online=true; ds18.everSeen=true; ds18.trust=100; ds18.fault="OK";
  if(now-lastHistMs>=10000||!histN){
    lastHistMs=now;
    hist[histHead]=t; histHead=(histHead+1)%7; if(histN<7) histN++;
    if(histN>=2){
      float oldest=hist[(histHead+7-histN)%7];
      ds18.slopeCpm=(t-oldest)*6.0f/(histN-1);
    }
  }
}
