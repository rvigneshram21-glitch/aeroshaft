#pragma once
// PAE-AD (Physics-Augmented Anomaly Detection), MVP form from the PDFs:
// physics-based expectations learned on-line, compared with measurements.
//  1) Load-normalised vibration: vib ~ a + b*I  (more load = more vibration is
//     expected; vibration above what the load explains is the anomaly).
//  2) First-order I^2R thermal model: motor rise above ambient
//     dT ~ c + k*F, where F = I^2 low-pass filtered with the thermal time constant.
//     Heat that the current does not explain = friction / bearing / cooling fault.
#include <Arduino.h>
#include "analytics_common.h"

const float THERM_TAU_S = 600.0f;     // motor thermal time constant (small rig motor)

struct PhysicsInputs {
  float vibRms;  bool vibOk;
  float amps;    bool curOk;  bool running;
  float motorC;  bool motorOk;
  float ambientC; bool ambOk;
  bool  learn;   // only normal, trusted samples train the models
};

struct PhysicsState {
  bool  vibReady;
  float vibPred, vibResid, vibResidZ;
  bool  thermReady;
  float heatF;                          // filtered I^2 (A^2)
  float riseC, riseExpC, thermResidC;
  bool  probeDecoupled;                 // DS18B20 likely not touching the motor
};
extern PhysicsState phys;

void physicsUpdate(const PhysicsInputs& in);   // 1 Hz
void physicsReset();
Rls2* physicsModels(size_t &bytes);            // NVS persistence (2 models)
