#pragma once
// Time-to-limit forecasting: least-squares trend over the last few minutes of
// each key signal, extrapolated to its WARNING limit. This is what makes the
// system predictive: it warns *before* a limit is crossed, with an ETA.
// Not a remaining-useful-life model (that needs run-to-failure history).
#include <Arduino.h>

enum ForecastId : uint8_t { FC_MOTOR_T, FC_CURRENT, FC_VIB, FC_AIR_T, FC_N };

const uint16_t FC_WINDOW = 300;      // seconds of 1 Hz history
const uint16_t FC_MIN_PTS = 90;      // need 1.5 min of valid data before forecasting

struct Forecast {
  const char* name; const char* unit;
  bool  valid;          // enough data and a meaningful rising trend
  float value;          // current (fitted) value
  float slopePerMin;
  float limit;          // WARNING limit it is heading for
  float etaMin;         // minutes until the limit (NAN if not rising)
  float r2;             // fit quality 0..1
  uint16_t n;
};
extern Forecast fc[FC_N];

void fcInit();
void fcPush(uint8_t id, float v, bool ok, float limit);   // once per second
void fcReset(uint8_t id);                                  // e.g. operating context changed
