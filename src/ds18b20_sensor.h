#pragma once
// DS18B20 on GPIO17 (1-Wire, external 4.7k pull-up to 3.3 V, VDD powered).
// Minimal open-drain 1-Wire driver: no OneWire/DallasTemperature libraries.
// Non-blocking: start conversion, come back 800 ms later for the result.
#include <Arduino.h>

struct Ds18State {
  bool  online, everSeen;
  float tempC;
  float slopeCpm;            // degC per minute over the last ~60 s
  uint8_t trust;
  const char* fault;
  uint32_t readsOk, readsFail, crcErrors;
  uint8_t rom[8];
};
extern Ds18State ds18;

void ds18Begin(uint8_t pin);
void ds18Service(uint32_t now);
