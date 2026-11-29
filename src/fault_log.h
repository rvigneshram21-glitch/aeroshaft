#pragma once
// Persistent fault history and maintenance log (LittleFS on the 1 MB data
// partition). One JSON object per line; survives reboots and power loss.
// Timestamps: real date/time once a dashboard has synchronised the clock
// (the browser sends its time), otherwise boot number + uptime.
#include <Arduino.h>
#include "alerts.h"

typedef void (*FlogWriteFn)(const String& chunk);

bool flogBegin(uint32_t bootCount);
bool flogReady();
void flogAlertEvent(const Alert& a, AlertEvent ev);                 // hook for alerts.cpp
bool flogMaintenance(const String& note, uint32_t alertId, const String& by);
void flogSetTime(uint32_t epoch);                                    // from the dashboard
bool flogTimeSynced();
uint32_t flogNow();                                                  // epoch or 0
// Streams a JSON array of the newest `maxEntries` records matching `filter`
// (all | real | test | maint | alerts), oldest first. No large buffers.
void flogStreamJson(uint16_t maxEntries, const String& filter, FlogWriteFn write);
void flogStreamCsv(FlogWriteFn write);                               // everything, oldest first
void flogClear();
uint32_t flogCount();
uint32_t flogBytes();
