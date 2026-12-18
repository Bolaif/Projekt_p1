#include "GSM.h"

Adafruit_FONA fona(FONA_RST);
char serverURL[] = "http://nder.dk/BP/api/";

bool GSMSetup() {
  GSMSerial.begin(9600);

  if (!fona.begin(GSMSerial)) {
    Serial.println("GSM not found");
    return true;
  }

  fona.setGPRSNetworkSettings(F("internet"), F(""), F(""));
  return false;
}

void StartGSMModul() {
  fona.enableGPRS(true);
}

void stopGSMModul() {
  fona.enableGPRS(false);
}

bool SendBPDataGSM(uint16_t sys, uint16_t dia, uint16_t pulse) {
  String data = "{\"systolic\":";
  data += sys;
  data += ",\"diastolic\":";
  data += dia;
  data += ",\"pulse\":";
  data += pulse;
  data += "}";
  
  return SendData(data);
}

bool SendData(String data) {
  uint16_t statuscode = 0;
  uint16_t length = 0;

  fona.HTTP_POST_start(
    serverURL,
    F("application/json"),
    (const uint8_t*)data.c_str(),
    data.length(),
    &statuscode,
    &length
  );

  // Læs serverens svar uden at udskrive det.
  while (length > 0) {
    if (fona.available()) {
      fona.read();
      length--;
    }
  }

  fona.HTTP_POST_end();
  
  Serial.print("Status kode er: ");
  Serial.println(statuscode);
  
  return statuscode >= 200 && statuscode < 300;
}