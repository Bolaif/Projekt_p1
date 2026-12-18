#include "misc.h"

unsigned long timeoutStartMillis;
const unsigned long TIMEOUT_DELAY = 3 * 60 * 1000; // 3 minutter

void startTimeout() {
  timeoutStartMillis = millis();
}

bool timeoutDone() {
  if (millis() - timeoutStartMillis < TIMEOUT_DELAY) {
    return false;
  }

  return true;
}