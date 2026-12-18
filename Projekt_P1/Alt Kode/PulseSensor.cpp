#include "PulseSensor.h"

int PulseSensorPurplePin = A1;
int counter = 0;
int peakCount = 0;

bool pulseDetected = false;

unsigned long thresh_total = 0;
unsigned long thresholdStart = 0;
unsigned long bpmWindowStart = 0;
unsigned long previousMillis = 0;
unsigned long lastPeakTime = 0;

const unsigned long thresholdWindow = 15000;
const unsigned long bpmWindow = 15000;
const unsigned long interval = 100;
const unsigned long minPeakInterval = 200;

const int maxBPMDifference = 10;

int bpmHistory = 0;
int historyCount = 0;


void pulseSetup() {
  analogReadResolution(12);
}

void pulseUpdate(struct PulseData* pulseData) {
  if (millis() - previousMillis < interval) {
    return;
  }

  previousMillis = millis();
  int Signal = analogRead(PulseSensorPurplePin);

  thresh_total += Signal;
  counter++;
  int AVGThreshold = (thresh_total / counter) + 500;

  if (Signal >= AVGThreshold && !pulseDetected) {
    if (millis() - lastPeakTime < minPeakInterval) {
      return;
    } 

    lastPeakTime = millis();
    peakCount++;
    pulseDetected = true;
  }

  if (Signal < AVGThreshold) {
    pulseDetected = false;
  }

  if (millis() - bpmWindowStart >= bpmWindow) {
    int BPM = peakCount * 4;
    pulseData->bpm = BPM;
    peakCount = 0;
    bpmWindowStart = millis();
    if (historyCount == 0) {

      // First measurement: nothing to compare yet
      bpmHistory = BPM;
      historyCount++;
    } else {

      // Compare current BPM with previous BPM
      int difference = abs(BPM - bpmHistory);

      if (difference <= maxBPMDifference && BPM > 30) {
        pulseData->isStable = true;
      } else {
        pulseData->isStable = false;
      }

      // Store new BPM
      bpmHistory = BPM;
    }
  }

  if (millis() - thresholdStart >= thresholdWindow) {
    thresh_total = AVGThreshold;
    counter = 1;
    thresholdStart = millis();
  }
}