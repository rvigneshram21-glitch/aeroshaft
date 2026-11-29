#pragma once
// ACS712-20A Hall-effect current sensor on ADC1 GPIO1 (sampled by the ADC DMA at 8 kHz).
//
// Signal chain:
//   I -> ACS712, ratiometric: Vout = VCC/2 + I * 100 mV/A * (VCC / 5 V)
//     -> divider k (README: 10k top, 20k || 100k pull-down bottom = 0.625) -> GPIO1
//     -> ADC1 12 dB + eFuse curve-fitting calibration -> mV
// Zero and sensitivity both scale with VCC and with k, so the gain at the pin is
//   S_pin = 100 mV/A * 2 * V_zero,pin / 5 V
// whatever the actual supply or divider: the gain comes from the measured zero.
// The divider ratio is only used to check that VCC = 2 * V_zero / k is in spec.
//
// Every 250 ms window gives the noise-compensated true RMS, the signed DC mean
// and the largest 20 ms block mean (starting current).
#include <Arduino.h>

// ---- Sensor and wiring (edit for your module) ----
const float CUR_SENS_MV_PER_A = 100.0f;  // ACS712-20A at VCC = 5 V (05B: 185, 30A: 66)
const float CUR_SENS_AT_VCC_V = 5.0f;    // supply the datasheet sensitivity refers to
const float CUR_RANGE_A       = 20.0f;   // +-full scale of the part: a larger reading is not a current
const float CUR_VCC_MIN_V     = 4.5f;    // ACS712 operating supply (datasheet)
const float CUR_VCC_MAX_V     = 5.5f;
// OUT -> GPIO1 divider (README). The 100k pull-down is in parallel with the bottom resistor.
const float CUR_R_TOP_K = 10.0f, CUR_R_BOT_K = 20.0f, CUR_R_PD_K = 100.0f;
enum CurWiring : uint8_t { CUR_WIRE_DIVIDER=0, CUR_WIRE_DIRECT=1 };   // console: cwire divider|direct

const float CUR_RATED_A   = 2.0f;   // nominal motor current of the rig
// A small 6 V DC motor draws ~0.1-0.3 A unloaded, so "running" must sit well below that.
// The window mean of 2000 samples resolves a few mA, so 0.10 A is far above the noise.
const float CUR_RUN_ON_A  = 0.10f;
const float CUR_RUN_OFF_A = 0.06f;

struct CurrentState {
  bool  fitted;          // a sensor answered with a zero level that implies VCC 4.5-5.5 V
  bool  online;
  uint8_t wiring;        // CurWiring
  float divRatio;        // k used for the VCC check
  float zeroMv, noiseA;
  float sensMvPerA;      // gain at GPIO1, from the measured zero (ratiometric)
  float vccV;            // ACS712 supply implied by the zero
  float amps;            // true RMS, noise-compensated, 250 ms window
  float ampsAvg;         // 2 s EMA, used for thresholds (ignores inrush)
  float ampsDc;          // signed mean (direction for DC motors)
  float peakA;           // largest 20 ms block |mean| in the last second
  float rippleCv;        // window-to-window variation over the last second
  float lastSecMax, lastSecMin;
  bool  running;
  uint32_t runStartMs, runCount;
  float startPeakA;      // last motor start: largest 20 ms block in the first 1.5 s
  float runA;            // last motor start: steady running current after the ramp
  float inrushX;         // startPeakA / runA
  uint8_t trust;
  const char* fault;
  const char* hint;      // wiring diagnosis while not fitted ("" when fine)
  float rawMeanMv, rawSdMv, rawCounts;
  float probeMv, probeRsrcK;   // last GPIO1 pull-up probe (NAN = not run)
};
extern CurrentState cur;

void currentBegin(int pin, float storedZeroMv, uint8_t wiring);   // NAN = no stored zero
void currentPushSample(uint16_t raw);     // called by the ADC stream
void currentSetDrive(bool active, bool ramping);   // L298N state: zero-cal needs the bridge off
void currentService(uint32_t now);        // evaluates finished windows
void currentFinishSecond();
void currentStartZeroCal();               // 'czero': runs once the motor has been off for 2 s
void currentSetWiring(uint8_t wiring);    // 'cwire': changes k and re-calibrates
void currentStartProbe();                 // 'cprobe': GPIO1 pull-up test (only while not fitted)
bool currentTakeZeroSaved(float &mv);     // true once after a successful zero-cal
bool currentTakeEvent(char* buf, size_t n);   // one log line (start capture, zero result)
