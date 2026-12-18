#pragma once

#include <Arduino.h>

struct PulseData {
  int bpm;
  bool isStable;

};

extern PulseData pulseData;
void pulseSetup();
void pulseUpdate(struct PulseData * pulseData);
