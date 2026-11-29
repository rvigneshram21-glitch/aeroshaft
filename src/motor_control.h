#pragma once
// Test-rig vibration motor: 6 V DC motor through an L298N (channel A).
// Independent module: it only drives three output pins and never reads or
// changes any sensor, analytics, AI or alert state. The vibration it creates
// is picked up by the monitoring system exactly like a real machine fault.
//
// Wiring (see README): ENA -> GPIO21 (PWM, ENA jumper removed, 10k pull-down),
//                      IN1 -> GPIO18, IN2 -> GPIO7, L298N GND <-> ESP32 GND.
#include <Arduino.h>

#define MOTOR_ENA_PIN   21     // LEDC PWM output
#define MOTOR_IN1_PIN   18
#define MOTOR_IN2_PIN    7

// 24 kHz = 3 x the 8 kHz ADC sample rate: PWM ripple that couples into the
// KY-038 / current-sensor lines aliases to ~0 Hz, below the lowest FFT band
// (62.5 Hz), so it cannot appear as a false tone. Also above hearing range.
const uint32_t MOTOR_PWM_HZ      = 24000;
const uint8_t  MOTOR_PWM_BITS    = 10;
const uint8_t  MOTOR_MIN_DUTY    = 25;    // % - below this a small DC motor stalls
const uint8_t  MOTOR_MAX_DUTY    = 100;   // % - lower it if the supply exceeds ~8 V
const float    MOTOR_RAMP_PCT_S  = 80.0f; // soft start / stop slew (% duty per second)
const uint32_t MOTOR_MAX_RUN_MS  = 30UL*60UL*1000UL;   // auto-stop after 30 min (0 = off)

struct MotorState {
  bool     on;           // commanded state
  uint8_t  speedPct;     // user set-point 0-100 %
  bool     reverse;      // direction (IN1/IN2)
  float    dutyPct;      // actual PWM duty now (after ramp / min-duty mapping)
  float    targetDuty;   // duty the ramp is heading for
  bool     ramping;
  bool     pwmOk;        // LEDC channel attached
  uint32_t onSinceMs, starts, autoStops;
  const char* lastSource;
};
extern MotorState motor;

void motorBegin();                                    // first thing in setup(): pins LOW, motor OFF
void motorSetLogger(void (*fn)(const char* msg));
// on: 0/1 or -1 keep; speed: 0-100 or -1 keep; reverse: 0/1 or -1 keep
void motorCommand(int on, int speedPct, int reverse, const char* source);
void motorEmergencyStop(const char* source);          // duty 0 immediately, coast
void motorService(uint32_t now);                      // non-blocking ramp, call from loop()
float motorDutyForSpeed(uint8_t speedPct);
