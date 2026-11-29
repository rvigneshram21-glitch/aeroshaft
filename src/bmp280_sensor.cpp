#include "bmp280_sensor.h"
#include <Wire.h>

BaroState baro={};

static uint16_t dig_T1, dig_P1;
static int16_t  dig_T2, dig_T3, dig_P2, dig_P3, dig_P4, dig_P5, dig_P6, dig_P7, dig_P8, dig_P9;
static int32_t  tFine=0;
static uint32_t lastReadMs=0, lastProbeMs=0;
static uint8_t  failStreak=0;
static int32_t  lastAdcP=0; static uint16_t sameCount=0;
static double   p0Sum=0; static uint8_t p0N=0; static float p0=NAN;
static float    lastAlt=NAN; static uint32_t lastAltMs=0;

static bool wr(uint8_t reg, uint8_t v){
  Wire.beginTransmission(baro.addr); Wire.write(reg); Wire.write(v);
  return Wire.endTransmission()==0;
}
static bool rd(uint8_t reg, uint8_t* buf, uint8_t n){
  Wire.beginTransmission(baro.addr); Wire.write(reg);
  if(Wire.endTransmission(false)!=0) return false;
  if(Wire.requestFrom(baro.addr,(size_t)n,true)!=n) return false;
  for(uint8_t i=0;i<n;i++) buf[i]=Wire.read();
  return true;
}

static bool probe(uint8_t a){
  baro.addr=a;
  uint8_t id=0;
  if(!rd(0xD0,&id,1)) return false;
  if(id!=0x58&&id!=0x56&&id!=0x57&&id!=0x60) return false;
  baro.chipId=id; baro.isBme=(id==0x60);
  wr(0xE0,0xB6); delay(5);                        // soft reset
  uint8_t c[24];
  if(!rd(0x88,c,24)) return false;
  dig_T1=c[0]|(c[1]<<8);  dig_T2=c[2]|(c[3]<<8);  dig_T3=c[4]|(c[5]<<8);
  dig_P1=c[6]|(c[7]<<8);  dig_P2=c[8]|(c[9]<<8);  dig_P3=c[10]|(c[11]<<8);
  dig_P4=c[12]|(c[13]<<8);dig_P5=c[14]|(c[15]<<8);dig_P6=c[16]|(c[17]<<8);
  dig_P7=c[18]|(c[19]<<8);dig_P8=c[20]|(c[21]<<8);dig_P9=c[22]|(c[23]<<8);
  if(dig_T1==0||dig_P1==0) return false;
  if(baro.isBme) wr(0xF2,0x00);                   // humidity off (not needed)
  wr(0xF5,0x30);                                  // standby 62.5 ms, IIR filter x16
  wr(0xF4,0x57);                                  // temp x2, pressure x16, normal mode
  return true;
}

bool baroBegin(){
  const uint8_t addrs[2]={0x76,0x77};
  for(uint8_t i=0;i<2;i++){
    if(probe(addrs[i])){
      baro.online=true; baro.everSeen=true; baro.trust=100; baro.fault="OK"; failStreak=0;
      return true;
    }
  }
  baro.addr=0; baro.online=false; baro.trust=0;
  baro.fault=baro.everSeen?"OFFLINE":"NOT FITTED";
  return false;
}

void baroRezero(){ p0Sum=0; p0N=0; p0=NAN; lastAlt=NAN; baro.altRelM=0; baro.vSpeedMs=0; }

// Bosch datasheet integer compensation
static int32_t compT(int32_t adc){
  int32_t v1=((((adc>>3)-((int32_t)dig_T1<<1)))*((int32_t)dig_T2))>>11;
  int32_t v2=(((((adc>>4)-((int32_t)dig_T1))*((adc>>4)-((int32_t)dig_T1)))>>12)*((int32_t)dig_T3))>>14;
  tFine=v1+v2;
  return (tFine*5+128)>>8;                        // 0.01 C
}
static uint32_t compP(int32_t adc){
  int64_t v1=((int64_t)tFine)-128000;
  int64_t v2=v1*v1*(int64_t)dig_P6;
  v2=v2+((v1*(int64_t)dig_P5)<<17);
  v2=v2+(((int64_t)dig_P4)<<35);
  v1=((v1*v1*(int64_t)dig_P3)>>8)+((v1*(int64_t)dig_P2)<<12);
  v1=(((((int64_t)1)<<47)+v1))*((int64_t)dig_P1)>>33;
  if(v1==0) return 0;
  int64_t p=1048576-adc;
  p=(((p<<31)-v2)*3125)/v1;
  v1=(((int64_t)dig_P9)*(p>>13)*(p>>13))>>25;
  v2=(((int64_t)dig_P8)*p)>>19;
  p=((p+v1+v2)>>8)+(((int64_t)dig_P7)<<4);
  return (uint32_t)p;                             // Q24.8 Pa
}

static void fail(const char* why){
  baro.readsFail++;
  if(++failStreak>=5){ baro.online=false; baro.trust=0; baro.fault="OFFLINE"; }
  else { baro.trust=60; baro.fault=why; }
}

void baroService(uint32_t now){
  if(!baro.online){
    if(now-lastProbeMs>5000){ lastProbeMs=now; baroBegin(); }
    return;
  }
  if(now-lastReadMs<200) return;
  lastReadMs=now;
  uint8_t d[6];
  if(!rd(0xF7,d,6)){ fail("I2C READ ERROR"); return; }
  int32_t adcP=((int32_t)d[0]<<12)|((int32_t)d[1]<<4)|(d[2]>>4);
  int32_t adcT=((int32_t)d[3]<<12)|((int32_t)d[4]<<4)|(d[5]>>4);
  if(adcP==0x80000||adcT==0x80000){ fail("NO MEASUREMENT"); return; }   // skipped/reset value
  float t=compT(adcT)/100.0f;
  float p=compP(adcP)/256.0f;
  if(t<-40.0f||t>85.0f||p<30000.0f||p>110000.0f){ fail("OUT OF RANGE"); return; }
  sameCount=(adcP==lastAdcP)?min(sameCount+1,1000):0;
  lastAdcP=adcP;
  failStreak=0; baro.readsOk++;
  baro.tempC=t; baro.pressurePa=p;
  if(sameCount>=50){ baro.trust=20; baro.fault="FROZEN OUTPUT"; }
  else             { baro.trust=100; baro.fault="OK"; }

  // Relative altitude and vertical speed (lift travel ~12 Pa per metre)
  if(!isfinite(p0)){
    p0Sum+=p; if(++p0N>=10){ p0=(float)(p0Sum/p0N); }
    return;
  }
  float alt=44330.0f*(1.0f-powf(p/p0,0.190295f));
  baro.altRelM+=0.3f*(alt-baro.altRelM);
  if(isfinite(lastAlt)&&now>lastAltMs){
    float vs=(baro.altRelM-lastAlt)*1000.0f/(now-lastAltMs);
    baro.vSpeedMs+=0.3f*(vs-baro.vSpeedMs);
  }
  lastAlt=baro.altRelM; lastAltMs=now;
}
