#pragma once

#include <Arduino.h>
#include <Adafruit_FONA.h>

#define FONA_RST 4
#define GSMSerial Serial1

/// Setup funktion for gyro
/// 
/// Returnere `true`, hvis der sker en fejl i setup
bool GSMSetup();

void StartGSMModul();

void stopGSMModul();

bool SendBPDataGSM(uint16_t sys, uint16_t dia, uint16_t pulse);

bool SendData(String data);