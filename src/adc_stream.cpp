#include "adc_stream.h"
#include "esp_adc/adc_continuous.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"

static adc_continuous_handle_t adcHandle=nullptr;
static adc_cali_handle_t       caliHandle=nullptr;
static adc_channel_t micCh, curCh;
static int  micGpio=-1, curGpio=-1;
static bool active=false;
static volatile bool     ovfFlag=false;
static volatile uint32_t ovfCount=0;
static uint32_t lastDataMs=0, restarts=0;
static uint32_t skipConv=0;                    // conversions to drop after a restart

static bool IRAM_ATTR onPoolOvf(adc_continuous_handle_t, const adc_continuous_evt_data_t*, void*){
  ovfFlag=true; ovfCount++;
  return false;
}

static void initCalibration(){
  adc_cali_curve_fitting_config_t cc={};
  cc.unit_id=ADC_UNIT_1; cc.atten=ADC_ATTEN_DB_12; cc.bitwidth=ADC_BITWIDTH_12;
  if(adc_cali_create_scheme_curve_fitting(&cc,&caliHandle)!=ESP_OK) caliHandle=nullptr;
}

float adcRawToMv(float raw){
  if(caliHandle){
    int r=(int)raw; if(r<0) r=0; if(r>4095) r=4095;
    int mv0=0, mv1=0;
    adc_cali_raw_to_voltage(caliHandle,r,&mv0);
    adc_cali_raw_to_voltage(caliHandle,r<4095?r+1:r,&mv1);
    return mv0+(raw-r)*(float)(mv1-mv0);       // keep sub-LSB resolution of averaged values
  }
  return raw*3100.0f/4095.0f;                  // uncalibrated 12 dB span
}

bool adcStreamBegin(int micPin, int curPin){
  micGpio=micPin; curGpio=curPin;
  initCalibration();
  adc_unit_t u1, u2;
  if(adc_continuous_io_to_channel(micPin,&u1,&micCh)!=ESP_OK||
     adc_continuous_io_to_channel(curPin,&u2,&curCh)!=ESP_OK||u1!=ADC_UNIT_1||u2!=ADC_UNIT_1) return false;

  adc_continuous_handle_cfg_t hc={};
  hc.max_store_buf_size=16384;                 // 256 ms of results + 320 ms DMA ring: survives slow TFT/web work
  hc.conv_frame_size=4096;                     // 1024 conversions (64 ms) per DMA frame: the
                                               // DMA ring then rides through ~300 ms of masked IRQs
  hc.flags.flush_pool=0;                       // on overflow drop new data (flush mode stalls)
  if(adc_continuous_new_handle(&hc,&adcHandle)!=ESP_OK){ adcHandle=nullptr; return false; }

  static adc_digi_pattern_config_t pat[2];
  pat[0]={ADC_ATTEN_DB_12,(uint8_t)micCh,ADC_UNIT_1,ADC_BITWIDTH_12};
  pat[1]={ADC_ATTEN_DB_12,(uint8_t)curCh,ADC_UNIT_1,ADC_BITWIDTH_12};
  adc_continuous_config_t dc={};
  dc.pattern_num=2; dc.adc_pattern=pat;
  dc.sample_freq_hz=ADC_PER_CH_HZ*2;           // pattern alternates mic/current
  dc.conv_mode=ADC_CONV_SINGLE_UNIT_1;
  dc.format=ADC_DIGI_OUTPUT_FORMAT_TYPE2;
  if(adc_continuous_config(adcHandle,&dc)!=ESP_OK){ adc_continuous_deinit(adcHandle); adcHandle=nullptr; return false; }

  adc_continuous_evt_cbs_t cbs={};
  cbs.on_pool_ovf=onPoolOvf;
  adc_continuous_register_event_callbacks(adcHandle,&cbs,nullptr);
  if(adc_continuous_start(adcHandle)!=ESP_OK){ adc_continuous_deinit(adcHandle); adcHandle=nullptr; return false; }
  active=true;
  return true;
}

bool adcStreamActive(){ return active; }
uint32_t adcStreamRestarts(){ return restarts; }
uint32_t adcStreamOverflows(){ return ovfCount; }

bool adcStreamTakeOverflow(){
  if(!ovfFlag) return false;
  ovfFlag=false; return true;
}

void adcStreamPoll(AdcSampleFn onMic, AdcSampleFn onCur){
  if(!active) return;
  static uint8_t buf[1024];
  uint32_t now=millis();
  for(uint8_t k=0;k<16;k++){                   // at most ~256 ms of data per call
    uint32_t got=0;
    if(adc_continuous_read(adcHandle,buf,sizeof buf,&got,0)!=ESP_OK||!got) break;
    lastDataMs=now;
    for(uint32_t i=0;i+SOC_ADC_DIGI_RESULT_BYTES<=got;i+=SOC_ADC_DIGI_RESULT_BYTES){
      if(skipConv){ skipConv--; continue; }
      const adc_digi_output_data_t* p=(const adc_digi_output_data_t*)&buf[i];
      if(p->type2.unit!=0) continue;
      if(p->type2.channel==micCh)      onMic((uint16_t)p->type2.data);
      else if(p->type2.channel==curCh) onCur((uint16_t)p->type2.data);
    }
  }
  // Watchdog: if the DMA delivered nothing for 1 s, restart the converter
  if(!lastDataMs) lastDataMs=now;
  if(now-lastDataMs>1000){
    adc_continuous_stop(adcHandle);
    adc_continuous_flush_pool(adcHandle);
    adc_continuous_start(adcHandle);
    lastDataMs=now; restarts++; ovfFlag=true;
    skipConv=2048;                             // first ~128 ms after a restart are unsettled
  }
}

void adcStreamCaptureBlocking(uint16_t n, AdcSampleFn onMic, AdcSampleFn onCur){
  const uint32_t periodUs=1000000UL/ADC_PER_CH_HZ;
  uint32_t t=micros();
  for(uint16_t i=0;i<n;i++){
    onMic((uint16_t)analogRead(micGpio));
    onCur((uint16_t)analogRead(curGpio));
    t+=periodUs;
    while((int32_t)(micros()-t)<0){}
  }
}
