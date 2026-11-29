#pragma once
// On-device fault classifier (no cloud): MLP from ai_model.h plus three guards
// so that one noisy sensor cannot raise an alert on its own:
//   1. temporal voting  - a class must win >= AI_VOTE_MIN of the last 8 seconds
//   2. corroboration    - each fault class needs evidence from >= 2 modalities
//                         (vibration / acoustic / current / thermal)
//   3. sensor trust     - confidence is scaled by the CM-SSD trust of the inputs
// A novelty score flags patterns far from "normal" that match no trained class.
#include <Arduino.h>
#include "ai_model.h"

const uint8_t AI_HISTORY  = 8;
const uint8_t AI_VOTE_MIN = 5;

enum AiClass : uint8_t { AI_NORMAL=0, AI_IMBALANCE, AI_BEARING, AI_FRICTION, AI_ELECTRICAL,
                         AI_OVERHEAT, AI_RATTLE, AI_EXTERNAL };
enum AiEvidence : uint8_t { EV_VIB=1, EV_SND=2, EV_CUR=4, EV_THERM=8 };

struct AiState {
  float feat[AI_N_FEATURES];
  float probs[AI_N_CLASSES];
  uint8_t rawClass;  float rawProb;
  uint8_t stableClass; float stableProb; uint8_t agree;
  float novelty; bool unknown;
  uint8_t evidence, evidenceCount;
  bool corroborated;
  uint8_t confidence;          // final %, after voting, corroboration and trust
  uint32_t inferUs, inferences;
};
extern AiState ai;

void aiStep(const float* feat, float trustFactor);
const char* aiClassName(uint8_t c);
const char* aiEvidenceText(uint8_t mask, char* buf, size_t n);
uint8_t aiRequiredEvidence(uint8_t cls);
