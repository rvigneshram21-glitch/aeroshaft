#pragma once
// KY-038 sound classifier: tells abnormal MECHANICAL sound apart from music,
// speech, environmental noise and impacts (claps, taps), so that only
// mechanical-sounding patterns can feed fault detection. Model: 22-32-6 MLP
// trained by tools/train_sound_model.py (src/sound_model.h).
//
// Decision chain (all on the ESP32):
//   activity gate (adaptive background) -> MLP every 1 s -> UNCERTAIN if p < 0.55
//   -> category must win 4 of the last 6 windows -> mechanical CONFIRMED with
//   hysteresis (enter 4/6 with p >= 0.60, leave at <= 1/6) -> main.cpp then also
//   requires vibration or motor-current evidence before raising a fault alert.
#include <Arduino.h>

enum SoundCat : uint8_t { SCAT_NORMAL=0, SCAT_MECH, SCAT_MUSIC, SCAT_SPEECH, SCAT_ENV, SCAT_IMPACT, SCAT_UNCERTAIN, SCAT_N };

struct SoundClsState {
  bool    active;              // enough acoustic activity to classify this second
  uint8_t rawCat; float rawProb;
  float   probs[6];
  uint8_t cat;                 // stable category (after voting) - SCAT_UNCERTAIN possible
  uint8_t conf;                // %
  bool    mechConfirmed;
  uint8_t mechVotes;           // of the last 6 windows
  uint32_t inferUs;
  // statistics since boot (false-positive accounting)
  uint32_t secs[SCAT_N];       // seconds per stable category
  uint32_t events[SCAT_N];     // episodes per category
  uint32_t activeSecs;
  uint32_t legacyFlagged;      // seconds the old spectral-anomaly rule flagged
  uint32_t legacySuppressed;   // ... of which were not mechanical (false positives avoided)
  uint32_t mechConfirmedSecs, mechCorroboratedSecs, mechUncorroboratedSecs;
};
extern SoundClsState scls;

// legacyAnomalous: the existing FFT anomaly flag (snd.anomalous) for statistics and gating
void sclsStep(bool legacyAnomalous);
void sclsNoteCorroboration(bool corroborated);        // called by main.cpp while confirmed
const char* sclsName(uint8_t c);
bool sclsExternal();                                   // music / speech / environment / impact now
bool sclsMechanical();                                 // confirmed mechanical sound (4 of 6 windows, hysteresis)
const char* sclsModelInfo();
