#pragma once

#include <Arduino.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>

// Struct til at indeholde accelerationsdata
struct AccelData {
  float angle;
  bool inPosition;
  int manchetRotation;
};

/// Setup funktion for gyro
/// 
/// Returnere `true`, hvis der sker en fejl i setup
bool accelSetup();

/// Funktion til at opdatere værdierne i `accelData`
void accelUpdate(struct AccelData * accelData);
