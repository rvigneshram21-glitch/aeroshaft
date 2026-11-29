#pragma once
// ADC1 DMA ("continuous mode") sampler for the two analog inputs:
// KY-038 microphone and the current sensor. The hardware samples both pins at a
// fixed rate with no CPU involvement, which the FFT needs (uniform sampling)
// and which keeps loop() free of busy-wait analogRead() bursts.
#include <Arduino.h>

const uint32_t ADC_PER_CH_HZ = 8000;     // per channel -> 4 kHz audio bandwidth

typedef void (*AdcSampleFn)(uint16_t raw);

// Returns false if the DMA driver cannot start; the blocking fallback is used then.
bool adcStreamBegin(int micPin, int curPin);
bool adcStreamActive();
// Drain finished DMA frames and hand every sample to the per-channel callback.
void adcStreamPoll(AdcSampleFn onMic, AdcSampleFn onCur);
// True once after the DMA pool overflowed (samples were lost -> discontinuity).
bool adcStreamTakeOverflow();
// Fallback when DMA is unavailable: capture n interleaved samples per channel
// paced with micros() (~32 ms block for n=256).
void adcStreamCaptureBlocking(uint16_t n, AdcSampleFn onMic, AdcSampleFn onCur);
// Calibrated millivolts for a 12-bit raw reading (eFuse curve fitting).
float adcRawToMv(float raw);
uint32_t adcStreamOverflows();
uint32_t adcStreamRestarts();      // watchdog restarts of a stalled DMA stream
