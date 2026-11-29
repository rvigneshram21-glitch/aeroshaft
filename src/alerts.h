#pragma once
// Text alerts: what was detected, the evidence (measured vs normal range with
// abnormal values flagged), the AI prediction + confidence, probable cause and
// the recommended inspection. Deduplicated by key, escalated, auto-resolved.
#include <Arduino.h>

enum AlertSeverity : uint8_t { SEV_INFO, SEV_WATCH, SEV_WARNING, SEV_CRITICAL };

// Alert keys (one active alert per key)
enum AlertKey : uint16_t {
  AK_AI_BASE=0,            // + AI class (1..7)
  AK_UNKNOWN=8,
  AK_TH_VIB=10, AK_TH_AIRT, AK_TH_SOUND, AK_TH_CURRENT, AK_TH_MOTORT, AK_TH_DEW,
  AK_SF_MPU=20, AK_SF_DHT, AK_SF_SND, AK_SF_CUR, AK_SF_DS18, AK_SF_BARO,
  AK_SF_DS18_DECOUPLED, AK_SF_TEMP_DISAGREE, AK_SF_CUR_DISAGREE,
  AK_LIFETRACE=30,
  AK_PREDICT_BASE=32,       // + forecast index: predicted limit crossings
  AK_ACOUSTIC=36            // mechanical sound pattern (sound classifier)
};

const uint8_t ALERT_MAX_PARAMS = 8;
const uint8_t ALERT_HIST       = 8;

struct AlertParam { char name[20]; char value[16]; char normal[24]; bool abnormal; };

struct Alert {
  uint32_t id, tStart, tLast;
  uint16_t key;
  AlertSeverity sev;
  bool active;
  bool test;            // raised while the test-rig motor was exciting the rig
  char title[36];
  char ai[84];          // AI prediction line
  char xcheck[72];      // cross-sensor evidence line
  uint8_t confidence;
  uint8_t nParams;
  AlertParam p[ALERT_MAX_PARAMS];
  char cause[180];
  char action[180];
};

typedef void (*AlertPrintFn)(const char* line);
enum AlertEvent : uint8_t { AE_RAISED, AE_ESCALATED, AE_RESOLVED };
// Called on every raise / escalation / resolution (persistent fault history)
void alertSetHook(void (*fn)(const Alert& a, AlertEvent ev));

extern Alert    alertHist[ALERT_HIST];
extern uint8_t  alertCount, alertHead;
extern uint32_t alertTotal;

void alertInit(Alert& a, uint16_t key, AlertSeverity sev, const char* title);
void alertAddParam(Alert& a, const char* name, const String& value, const String& normal, bool abnormal);
void alertKnowledge(uint16_t key, const char*& cause, const char*& action);
// Raise or refresh; prints the full alert when new or when severity rises.
void alertRaise(Alert& a, uint32_t now, AlertPrintFn out);
// Mark every active alert whose key is not in `keys` as resolved.
void alertResolveMissing(const uint16_t* keys, uint8_t n, uint32_t now, AlertPrintFn out);
const Alert* alertMostSevere();
uint8_t alertActiveCount();
const char* sevName(AlertSeverity s);
void alertPrint(const Alert& a, AlertPrintFn out);
String alertsJson();
