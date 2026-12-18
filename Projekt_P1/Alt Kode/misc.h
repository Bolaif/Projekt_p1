#pragma once

#include <Arduino.h>

// States til stadiemaskinen
enum State {
  S_VENT,
  S_START,
  S_START_BETINGELSE,
  S_MAALING_PULS_OG_ACCEL,
  S_SEND_PULS_OG_ARM_TIL_SKREAM,
  S_INDIKERER_START_BETINGELSE_ER_DONE,
  S_START_MAALER,
  S_VENT_FOER_I2C,
  S_HENT_I2C_DATA,
  S_DATAHAANDTERING,
  S_START_GSM_OG_VIS_DATA,
  S_SEND_DATA,
  S_SLUK_BP,
  S_TIMEOUT_OR_KNAP,
  S_VIS_ERROR_SKEARM,
};

void startTimeout();

bool timeoutDone();