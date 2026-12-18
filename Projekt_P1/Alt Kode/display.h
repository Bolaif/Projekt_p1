#pragma once

#include <Arduino.h>
#include "wiring_private.h"

void dispalySetup();

bool faerdigMedSpoergsmaal();

void skiftTilStartTest();

void testDisplay();

void taendDisplay();

void slukDisplay();

void skiftResultat();

void skiftStartDisplay();

void skiftIGangDisplay();

void skiftErrorDisplay(String msg);

void sendArmStatus(bool inPosition);

void sendPulsStatus(bool isStable);

void UpdateBPDataDisplay(int puls, int Systolisk, int Diastolisk);