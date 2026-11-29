#pragma once
// BMP280 (or BME280) on the shared I2C bus (GPIO8/9) next to the MPU6050.
// Addresses: MPU6050 = 0x68 (AD0 low) / 0x69, BMP280 = 0x76 (SDO low) / 0x77.
// The two ranges never overlap, so both live on one bus without conflict.
#include <Arduino.h>

struct BaroState {
  bool  online, everSeen, isBme;
  uint8_t addr, chipId;
  float pressurePa, tempC;
  float altRelM;            // height change since boot (barometric)
  float vSpeedMs;           // vertical speed from the pressure derivative
  uint8_t trust;
  const char* fault;
  uint32_t readsOk, readsFail;
};
extern BaroState baro;

bool baroBegin();                 // probe 0x76 then 0x77
void baroService(uint32_t now);   // 5 Hz read, reconnect every 5 s when offline
void baroRezero();
