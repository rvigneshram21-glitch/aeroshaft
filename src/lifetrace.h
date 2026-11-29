#pragma once
// LifeTrace (operational degradation fingerprinting, from the PDF).
// Each motor run (detected from the current sensor) becomes a fingerprint:
// duration, mean/peak current, mean vibration, mean sound level, motor rise.
// The first LT_REF_RUNS healthy runs form a FROZEN reference; later runs are
// compared with it, so slow wear stays visible instead of being absorbed by the
// fast-adapting baselines.
#include <Arduino.h>

const uint8_t  LT_FEAT     = 6;
const uint16_t LT_REF_RUNS = 20;

struct LtPersist {
  float refMean[LT_FEAT], refM2[LT_FEAT];
  float drift[LT_FEAT];           // EWMA of per-run z-scores vs reference
  uint16_t refRuns, refN[LT_FEAT];
  uint32_t runs;
  float degradation, trendPerRun;
};

struct LifeTraceState {
  bool  active;                   // current sensor present -> runs can be segmented
  bool  inRun;
  float last[LT_FEAT];            // fingerprint of the last completed run
  float lastZ[LT_FEAT];
  float runsToLimit;              // NAN when no rising trend
  const char* worst;              // feature drifting the most
  bool  dirty;                    // needs saving to NVS
};
extern LifeTraceState lt;
extern LtPersist ltp;

void ltUpdate(bool active, bool running, float amps, float vib, bool vibOk,
              float sndDb, bool sndOk, float riseC, bool riseOk, bool normal);   // 1 Hz
void ltReset();
const char* ltFeatureName(uint8_t i);
