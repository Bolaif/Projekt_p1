#include "Accel.h"

static Adafruit_MPU6050 mpu;

unsigned long previousMillisG = 0;
const unsigned long intervalG = 100;
const float OPTIMAL_VINKEL = 225.0;
const float THRESHOLD_VINKEL = 8.0;

bool accelSetup() {
  if (!mpu.begin()) {
    Serial.println("MPU6050 not found");
    return true;
  }

  return false;
}

float get_arm_vinkel(struct AccelData* accelData, float x, float y, float z) {
  if (z <= 5 && z >= -5) {
    accelData->manchetRotation = 0;
    float vinkel = atan(x / y) * 180.0 / PI + 90.0;

    if (y < 0) {
      vinkel += 180.0;
    }
    if (vinkel >= 360.0) {
      vinkel -= 360.0;
    }
    return vinkel;
  }
  if (z > 5) {
    accelData->manchetRotation = -1.0;
  }
  if (z < -5) {
    accelData->manchetRotation = 1.0;
  }

  // -1 -> fejl
  return -1.0;
}

void accelUpdate(struct AccelData* accelData) {
  if (millis() - previousMillisG < intervalG) {
    return;
  }
  previousMillisG = millis();

  float sum_vinkel = 0;
  int validReadings = 0;

  for (int i = 0; i < 10; i++) {
    sensors_event_t accel, gyro, temp;
    mpu.getEvent(&accel, &gyro, &temp);

    float vinkel = get_arm_vinkel(accelData,
                                  accel.acceleration.x,
                                  accel.acceleration.y,
                                  accel.acceleration.z);

    if (vinkel != -1.0) {
      sum_vinkel += vinkel;
      validReadings++;
    }
  }

  if (validReadings > 0) {
    accelData->angle = sum_vinkel / validReadings;

    if (accelData->angle < (OPTIMAL_VINKEL + THRESHOLD_VINKEL) && accelData->angle > (OPTIMAL_VINKEL - THRESHOLD_VINKEL)) {
      accelData->inPosition = true;
    } else {
      accelData->inPosition = false;
    }
  } else {
    accelData->inPosition = false;
  }
}
