#pragma once
// KY-038 acoustic analysis: framing -> transient (tap) rejection -> Hann + FFT
// -> Welch-averaged spectrum -> band energies -> per-operating-state baseline
// -> persistent anomaly -> sound class.
#include <Arduino.h>
#include "analytics_common.h"

const uint16_t SND_N         = 256;   // 32 ms frame at 8 kHz, 31.25 Hz/bin
const uint8_t  SND_BANDS     = 5;     // 60-250, 250-500, 500-1k, 1-2k, 2-4k Hz
const uint8_t  SND_SPEC_BARS = 32;    // 125 Hz per bar for the TFT spectrum
const uint8_t  SND_FEAT      = SND_BANDS+6;   // bands + level + HF + LF + flatness + tonality + impulse rate
const float    SND_Z_ANOM    = 3.0f;
const uint8_t  SND_CTX       = 5;     // operating contexts (idle + 4 test-motor speed bands)
const uint8_t  SND_CF_N      = 22;    // sound-classifier features per 1 s window (tools/sound_dsp.py)

enum SoundClass : uint8_t {
  SC_LEARNING, SC_QUIET, SC_NORMAL_RUN, SC_IMPULSE_REJECTED,
  SC_GRINDING, SC_SQUEAL, SC_HUM, SC_RATTLE, SC_AMBIENT, SC_SENSOR, SC_COUNT
};

struct SoundState {
  // 1 s aggregates over clean (non-transient) frames
  bool  valid;                       // at least one clean frame this second
  float bias, rms, p2p, crest;       // ADC counts
  float bandDb[SND_BANDS];           // 10*log10(power, counts^2)
  float levelDb, hfDb, lfDb;         // 60 Hz-4 kHz, 1-4 kHz, 60-500 Hz
  float centroidHz, flatness, peakHz, tonalDb;
  float specDb[SND_SPEC_BARS];
  float impulseRate, impulseAvg;     // rejected impulsive onsets per second
  uint8_t framesClean, framesTransient, framesClipped;
  uint32_t framesTotal, transientsTotal;
  // Comparison with the learned baseline of the current operating state
  bool  baselineReady;
  uint16_t baselineN;
  float zBand[SND_BANDS], zLevel, zHF, zLF, score;
  float flatDelta, tonalDelta;       // vs baseline (rig-independent AI features)
  float impulseDelta;                // impulses/s above the learned normal rate (EMI, ambient)
  uint8_t persist;                   // seconds of the last 5 above SND_Z_ANOM
  bool  anomalous;                   // persistent spectral anomaly
  SoundClass cls;
  // Sound-classifier features (music / speech / environment / impact / mechanical)
  float cf[SND_CF_N];                // see SND_CF_NAMES in sound_classifier.cpp
  bool  cfValid;                     // enough clean frames for spectral features
  float bgDb, actDb;                 // adaptive background level and activity above it
  uint8_t cfOnsets;
  // Sensor self-check
  bool railed, flat, saturated;
  uint8_t trust;
  const char* fault;
};
extern SoundState snd;

void soundPushSample(uint16_t raw);      // called by the ADC stream (8 kHz)
void soundDiscontinuity();               // drop the partial frame after lost samples
void soundFinishSecond(uint8_t opState); // operating context 0..SND_CTX-1 (0 = idle)
void soundLearn(uint8_t opState);        // feed "normal" spectrum into the baseline
void soundResetBaselines();
Baseline* soundBaselines(size_t &bytes); // for NVS persistence
const char* soundClassName(SoundClass c);
float soundBaselineMean(uint8_t opState, uint8_t feat);
float soundBaselineSd(uint8_t opState, uint8_t feat);
