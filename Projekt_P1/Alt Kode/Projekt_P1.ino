#include <Arduino.h>
#include "misc.h"
#include "Accel.h"
#include "PulseSensor.h"
#include "I2Csniffer.h"
#include "display.h"
#include "GSM.h"

// Skal sltettes
unsigned long lastPrint;

// Structs til opbevaring af data
struct PulseData pulseData;
struct AccelData accelData;
struct BPData bpData;

// State til statemaskine
enum State s = S_VENT;

void setup() {
  // Start USB seriel for debug
  Serial.begin(115200);
  //while (!Serial);

  // Sikre, at skærmen er startet, så den kan slukkes med det samme
  delay(100);

  // Setup for de forskellige moduler
  dispalySetup();
  BPSetup();
  pulseSetup();
  // Returnere `true`, hvis setup fejlede
  bool gyroError = accelSetup();
  bool gsmError = GSMSetup();

  if (gyroError) {
    // Skift til error skærm, hvis gyro ikke er started korrekt
    taendDisplay();
    skiftErrorDisplay("Gyro setup fejlede");
    s = S_VIS_ERROR_SKEARM;
  } else if (gsmError) {
    // Skift til error skærm, hvis GSM modul ikke er started korrekt
    taendDisplay();
    skiftErrorDisplay("GSM modul stup fejlede");
    s = S_VIS_ERROR_SKEARM;
  }
}

void loop() {
  switch (s) {
    case S_VENT:
      Serial.println("I Vent");
      // Vent indtil start knap bliver trykket
      if (startKnapTrykket()) {
        s = S_START;
        Serial.println("Skifter til start");
        // Tænd skærmen
        taendDisplay();
      }
      break;
    case S_START:
      // Vent til at bruger er færdig med at besvare spøgsmål på skærm
      if (faerdigMedSpoergsmaal()) {
        s = S_MAALING_PULS_OG_ACCEL;
      }
      break;
    case S_MAALING_PULS_OG_ACCEL:
      // Sample puls og gyro data
      pulseUpdate(&pulseData);
      accelUpdate(&accelData);

      // Send ny data til skærmen
      sendArmStatus(accelData.inPosition);
      sendPulsStatus(pulseData.isStable);

      // Vent til at pulsen er stabil og armen er placeret korrekt
      if (pulseData.isStable && accelData.inPosition && accelData.manchetRotation == 0) {
        // Skift skærmen til klar til test skærm
        skiftTilStartTest();
        Serial.println("I indikerer start betingelse");
        s = S_INDIKERER_START_BETINGELSE_ER_DONE;
      }
      break;
    case S_INDIKERER_START_BETINGELSE_ER_DONE:
      // Vent på at start knap bliver trykket på
      if (startKnapTrykket()) {
        Serial.println("Skift til start måler");
        // Start blodtryksmåleren
        skiftIGangDisplay();
        startBP();
        s = S_START_MAALER;
      } 
      break;
    case S_START_MAALER:
      // Vent til blodtryksmåleren er started
      if (BPerStarted()) {
        // Start I2C sniffer
        startI2Csnif();
        Serial.println("Skifter til Vent I2C");
        s = S_VENT_FOER_I2C;
      }
      break;
    case S_VENT_FOER_I2C:
      // Vent til at I2C sniffer er klar
      if (I2CsnifKlar()) {
        Serial.println("Skifter til snif I2C");
        s = S_HENT_I2C_DATA;
      }
      break;
    case S_HENT_I2C_DATA:
      // Vent indtil I2C kommunikationen er blevet aflyttet
      if (snifI2C()) {
        Serial.println("skifter til datahåndtering");
        s = S_DATAHAANDTERING;
      }
      break;
    case S_DATAHAANDTERING:
      // Find det systoliske og diastoliske blodtryk og pulsen
      bpData = exctractData();

      // Vis error skærm, hvis der er sket fejl i databehandlingen
      if (bpData.dataError) {
        Serial.println("Error in BP data!");

        // Skift til error skærm
        skiftErrorDisplay("Fejl i BP data");
        s = S_VIS_ERROR_SKEARM;
      } else {
        Serial.print("Sys: ");
        Serial.print(bpData.sys);
        Serial.print(", dia: ");
        Serial.print(bpData.dia);
        Serial.print(", puls: ");
        Serial.println(bpData.puls);

        s = S_START_GSM_OG_VIS_DATA;
      }
      break;
    case S_START_GSM_OG_VIS_DATA:
      Serial.println("I start gsm og vis data");
      // Skift til resultat skærm
      skiftResultat();
      // Opdater data på skærmen
      UpdateBPDataDisplay(bpData.puls, bpData.sys, bpData.dia);
      // Start GSM modul
      StartGSMModul();
      s = S_SEND_DATA;
      break;
    case S_SEND_DATA:
      Serial.println("I send data");
      // Send data med GSM
      if (!SendBPDataGSM(bpData.sys, bpData.dia, bpData.puls)) {
        // Hvis der sker fejl, skiftes der til error skærm
        skiftErrorDisplay("Fejl i send GSM modul");
        // Sluk for GSM modul
        stopGSMModul();
        
        Serial.println("Fejl i send GSM modul");
        s = S_VIS_ERROR_SKEARM;
        break;
      }
      // Sluk for GSM modul
      stopGSMModul();
      // Sluk for blodtryksmåleren
      slukBP();
      Serial.println("Skift til sluk bp");
      s = S_SLUK_BP;
      break;
    case S_SLUK_BP:
      // Vent på at blodtryksmåleren er slukket
      if (BPSlukket()) {
        // Start timeout timer
        startTimeout();
        s = S_TIMEOUT_OR_KNAP;
      }
      break;
    case S_TIMEOUT_OR_KNAP:
      // Vent på at der enten bliver trykket på start knappen, eller timeout løber ud
      if (timeoutDone() || startKnapTrykket()) {
        // Skift til start skærm
        skiftStartDisplay();
        // Sluk for skærmen
        slukDisplay();
        s = S_VENT;
      }
      break;
    case S_VIS_ERROR_SKEARM:
      // Stop programmet. Stikket skal trækkes ud og sættes i igen
      while (true);
      break;
  }
}