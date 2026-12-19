#include <Adafruit_FONA.h>

#define FONA_RST 4
Adafruit_FONA fona(FONA_RST);

char serverURL[] = "http://nder.dk/BP/api/";
uint16_t sidsteStatuskode = 0;

void StartGSMModul() {
  Serial1.begin(9600);

  if (!fona.begin(Serial1)) {
    while (1) {
      // Stop her, hvis FONA ikke findes.
    }
  }

  fona.setGPRSNetworkSettings(F("internet"), F(""), F(""));
  fona.enableGPRS(true);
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

  // Læs serverens svar, med timeout så løkken ikke hænger
  unsigned long start = millis();
  while (length > 0 && millis() - start < 5000) {
    if (fona.available()) {
      fona.read();
      length--;
    }
  }

  fona.HTTP_POST_end();

  sidsteStatuskode = statuscode;
  return statuscode >= 200 && statuscode < 300;
}

bool DataFraBlodtryk() {
  int systolic = 120;
  int diastolic = 60;
  int pulse = 72;

  String data = "{\"systolic\":";
  data += systolic;
  data += ",\"diastolic\":";
  data += diastolic;
  data += ",\"pulse\":";
  data += pulse;
  data += "}";

  return SendData(data);
}

void setup() {
  Serial.begin(19200);
  while (!Serial);

  StartGSMModul();
  Serial.println("Klar. Tryk Enter i Serial Monitor for at sende.");
}

void loop() {
  if (Serial.available() > 0) {
    // Tøm input, så det samme tryk ikke tæller flere gange
    while (Serial.available() > 0) {
      Serial.read();
    }

    bool sendt = DataFraBlodtryk();

    Serial.print("Statuskode: ");
    Serial.println(sidsteStatuskode);

    if (sendt) {
      Serial.println("Data sendt");
    } else {
      Serial.println("Afsendelse fejlede");
    }
  }
}