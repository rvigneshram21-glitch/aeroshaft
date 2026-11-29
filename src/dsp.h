#pragma once
// Small DSP toolkit: radix-2 FFT, Hann window, median.
#include <stdint.h>

// In-place iterative radix-2 complex FFT. n must be a power of two <= DSP_MAX_N.
const uint16_t DSP_MAX_N = 256;
void fftComplex(float* re, float* im, uint16_t n);

// Hann window coefficient table for n points (computed once).
const float* hannWindow(uint16_t n);

// Median of n values; sorts a scratch copy (n <= 64).
float medianOf(const float* v, uint8_t n);
