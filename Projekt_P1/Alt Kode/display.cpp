#include "display.h"

// Tid variabler
uint64_t lastPulsStatusMillis;
uint64_t lastArmStatusMillis;

// Serial 
const uint8_t RX_PIN = 7; // D7
const uint8_t TX_PIN = 6; // D6
Uart DisplaySerial(&sercom0, RX_PIN, TX_PIN, SERCOM_RX_PAD_2, UART_TX_PAD_0);

void SERCOM0_Handler() {
  DisplaySerial.IrqHandler();
}

void dispalySetup() {
  DisplaySerial.begin(9600);

  pinPeripheral(RX_PIN, PIO_SERCOM_ALT);
  pinPeripheral(TX_PIN, PIO_SERCOM_ALT);

  while(!DisplaySerial);

  skiftStartDisplay();
  slukDisplay();
}

static void nexitonCMD(String cmd) {
  DisplaySerial.print(cmd);
  DisplaySerial.write(0xFF);
  DisplaySerial.write(0xFF);
  DisplaySerial.write(0xFF);
}

/*void testDisplay() {
  DisplaySerial.print("dim=25\xFF\xFF\xFF");
  delay(2000);
  DisplaySerial.print("dim=100\xFF\xFF\xFF");
  delay(2000);
}*/

bool harModtagetA5 = false;

bool faerdigMedSpoergsmaal() {
  while (DisplaySerial.available() > 0) {
    uint8_t modtaget = DisplaySerial.read();

    if (modtaget == 0xA5) {
      harModtagetA5 = true;
      continue;
    } else if (harModtagetA5 == true && modtaget == 0x01) {
      return true;
    }
    harModtagetA5 = false;
  }

  return false;
}

void sendArmStatus(bool inPosition) {
  if (millis() - lastArmStatusMillis > 1000) {
    lastArmStatusMillis = millis();
    if (inPosition) {
      nexitonCMD("vaPos.val=1");
    } else {
      nexitonCMD("vaPos.val=0");
    }
  }
}

void sendPulsStatus(bool isStable) {
  if (millis() - lastPulsStatusMillis > 1000) {
    lastPulsStatusMillis = millis();
    if (isStable) {
      nexitonCMD("vaPuls.val=1");
    } else {
      nexitonCMD("vaPuls.val=0");
    }
  }
}

void skiftTilStartTest() {
  nexitonCMD("page pageStarttest");
}

void skiftResultat() {
  nexitonCMD("page pageResult");
}

void skiftStartDisplay() {
  nexitonCMD("page pageStart");
}

void skiftErrorDisplay(String msg) {
  nexitonCMD("page pageError");
  nexitonCMD("tErrorLabel.txt=\"" + msg + "\"");
}

void skiftIGangDisplay() {
  nexitonCMD("page pageigang");
}

void taendDisplay() {
  nexitonCMD("sleep=0");
}

void slukDisplay() {
  nexitonCMD("sleep=1");
}

//pageResult

void UpdateBPDataDisplay(int puls, int Systolisk, int Diastolisk) {
  nexitonCMD("tPulLabel.txt=\"" + String(puls) + "\"");
  nexitonCMD("tSystolisk.txt=\"" + String(Systolisk) + "\"");
  nexitonCMD("tDiaLabel.txt=\"" + String(Diastolisk) + "\"");

  /*DisplaySerial.print("tPulLabel.txt=\"");
  DisplaySerial.print(puls);
  DisplaySerial.print("\"");
  DisplaySerial.write(0xff);
  DisplaySerial.write(0xff);
  DisplaySerial.write(0xff);
  DisplaySerial.print("tSystolisk.txt=\"");
  DisplaySerial.print(Systolisk);
  DisplaySerial.print("\"");
  DisplaySerial.write(0xff);
  DisplaySerial.write(0xff);
  DisplaySerial.write(0xff);
  DisplaySerial.print("tDiaLabel.txt=\"");
  DisplaySerial.print(Diastolisk);
  DisplaySerial.print("\"");
  DisplaySerial.write(0xff);
  DisplaySerial.write(0xff);
  DisplaySerial.write(0xff);*/
}