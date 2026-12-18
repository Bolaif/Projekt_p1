#pragma once

#include <Arduino.h>

// Pins til aflytning
const uint32_t SDA_MASK = 1UL << 10;  // PA10 = A3
const uint32_t SCL_MASK = 1UL << 11;  // PA11 = A2
const uint32_t BUS_MASK = SDA_MASK | SCL_MASK;

// Event der kan ske på I2C bussen
enum { EV_START,
       EV_ACK,
       EV_NACK,
       EV_STOP };

const uint32_t IDLE_LIMIT = 20000;  // ca. 3 ms uden flanker => færdig

// Struct til at indeholde værdierne fra I2C kommunikationen
struct BPData {
  uint16_t sys;
  uint16_t dia;
  uint16_t puls;
  bool dataError;
};

/// Setup funktion for I2C aflytter
void BPSetup();

/// Tjek om startknap er blevet trykket på
bool startKnapTrykket();

/// Start en blodtryksmåling, ved at aktivere anlog relæ, som er forbundet til blodtryksmålerens startknap
void startBP();

/// Retunere `true` efter den har slupet blodtryksmålerens startknap efter 500 ms. Nu er blodtryksmålingen i gang
bool BPerStarted();

/// Starter I2C aflytteren
void startI2Csnif();

/// Retunere `true` når der er gået 30 sekunder, det gøres for at sikre, at det kun er den rigtige I2C data som bliver opfanget
bool I2CsnifKlar();

/// Funktion som aflytter I2C kommunikationen. Den retunere først `true` efter en succesful aflytning
bool snifI2C();

/// Slukker blodtryksmåleren, ved at aktivere analog relæ, som er forbundet til blodtryksmåleres startknap
void slukBP();

/// Retunere `true` efter den har slupet blodtryksmålerens startknap efter 500 ms. Nu er blodtryksmålingen i gang
bool BPSlukket();

/// Trækker dataen ud fra I2C kommunikationen
struct BPData exctractData();