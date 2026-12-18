#include "I2Csniffer.h"

// Variabler til events og data fra I2C bussen
const uint16_t MAX_EVENTS = 512;
uint8_t event_type[MAX_EVENTS];
uint8_t event_data[MAX_EVENTS];
uint16_t event_count = 0;
uint32_t prev_i2c_signals;

// Variabler til tidsstyring
unsigned long bpStartTid;
unsigned long snifStartTid;
unsigned long bpSlukTid;

/// Funktion til at læse indgangene direkte fra indgangsporten
static inline uint32_t read_i2c_signals() {
  return PORT->Group[0].IN.reg & BUS_MASK;
}

/// Funktion der tilføjer event og data til listerne
static inline void addEventToArray(uint8_t type, uint8_t data) {
  // Check om bufferen er fuld
  if (event_count < MAX_EVENTS) {
    event_type[event_count] = type;
    event_data[event_count] = data;
    event_count++;
  }
}

void BPSetup() {
  pinMode(10, INPUT_PULLUP);  // Startknap til arduino
  pinMode(8, OUTPUT);         // Startknap på bp
  digitalWrite(8, LOW);       // Sikre at den ikke bliver triggeret med det samme
  pinMode(9, OUTPUT);         // Memoryknap på bp
  digitalWrite(9, LOW);       // Sikre at den ikke bliver triggeret med det samme
  pinMode(A3, INPUT);         // SDA
  pinMode(A2, INPUT);         // SCL
}

bool startKnapTrykket() {
  // læs startknap
  return digitalRead(10) == LOW;
}

void startBP() {
  // Tryk startknap på bp ned
  digitalWrite(8, HIGH);
  
  // Start timer
  bpStartTid = millis();
}

bool BPerStarted() {
  // Vent 500 ms, for at være sikker på, at bp har detekteret at knappen er tryket
  if (millis() - bpStartTid < 500) {
    return false;
  }

  // "slip" startknappen på bp
  digitalWrite(8, LOW);
  return true;
}

void startI2Csnif() {
  // Start timer til
  snifStartTid = millis();
}

bool I2CsnifKlar() {
  if (millis() - snifStartTid < 30000) {
    return false;
  }

  prev_i2c_signals = read_i2c_signals();
  return true;
}

bool snifI2C() {
  // Vent på I2C start betingelse
  uint32_t cur_i2c_signals = read_i2c_signals();
  if (!((prev_i2c_signals & SDA_MASK) && !(cur_i2c_signals & SDA_MASK) && (cur_i2c_signals & SCL_MASK))) {
    prev_i2c_signals = cur_i2c_signals;
    return false;
  }

  // 2) Optag, indtil bussen har været stille et stykke tid
  noInterrupts();
  event_count = 0;
  addEventToArray(EV_START, 0);
  uint8_t bits = 0, val = 0;
  uint32_t idle = 0;
  prev_i2c_signals = read_i2c_signals();

  // Skal være en while-løkke, ellers kan det ikke virke
  while (idle < IDLE_LIMIT) {
    uint32_t cur = read_i2c_signals();
    if (cur == prev_i2c_signals) {
      idle++;
      continue;
    }
    idle = 0;

    bool sdaP = prev_i2c_signals & SDA_MASK;
    bool sdaC = cur & SDA_MASK;
    bool sclP = prev_i2c_signals & SCL_MASK;
    bool sclC = cur & SCL_MASK;

    if (!sclP && sclC) {  // SCL stiger: SDA er stabil
      if (bits < 8) {
        val = (val << 1) | sdaC;
        bits++;
      } else {  // 9. bit = ACK/NACK
        addEventToArray(sdaC ? EV_NACK : EV_ACK, val);

        bits = 0;
        val = 0;
      }
    } else if (sclP && sclC && sdaP != sdaC) {  // SDA skifter mens SCL er høj
      if (sdaC) {
        addEventToArray(EV_STOP, 0);
      } else {
        addEventToArray(EV_START, 0);  // START eller repeated START
        bits = 0;
        val = 0;
      }
    }
    prev_i2c_signals = cur;
  }
  interrupts();

  return true;
}

static void printI2CKommunikationVedFejl() {
  bool first = true;
  for (uint16_t i = 0; i < event_count; i++) {
    switch (event_type[i]) {
      case EV_START:
        Serial.print("\nS ");
        first = true;
        break;
      case EV_STOP: Serial.println("P"); break;
      default:
        if (first) {
          Serial.print("Addr 0x");
          Serial.print(event_data[i] >> 1, HEX);
          Serial.print((event_data[i] & 1) ? " R" : " W");
          first = false;
        } else {
          Serial.print("0x");
          Serial.print(event_data[i], HEX);
        }
        Serial.print(event_type[i] == EV_ACK ? "(A) " : "(N) ");
    }
  }
}

enum {
  ES_START,
  ES_FOUND_ADRESS,
  ES_FOUND_START_ADRESS,
  ES_STOP,
};

struct BPData exctractData() {
  const uint8_t buf_length = 14;
  const uint8_t firstWrite = 0xAC;
  uint8_t buf[buf_length];
  uint8_t buf_n = 0;
  uint16_t offset = 0;
  uint8_t es = ES_STOP;
  bool notComplete = false;
  uint16_t addresMedOffset;

  for (uint16_t i = 0; i < event_count; i++) {
    switch (es) {
      case ES_STOP:
        if (event_type[i] == EV_START) {
          es = ES_START;
        }
        break;
      case ES_START:
        if (event_data[i] == 0xA0 && event_data[i + 1] != 0x60) {
          es = ES_FOUND_ADRESS;
        } else if (event_data[i] == 0xA2) {
          offset = 0x100;
          es = ES_FOUND_ADRESS;
        } else if (event_data[i] == 0xA4) {
          offset = 0x200;
          es = ES_FOUND_ADRESS;
        } else if (event_data[i] == 0xA6) {
          offset = 0x300;
          es = ES_FOUND_ADRESS;
        } else {
          es = ES_STOP;
        }
        break;
      case ES_FOUND_ADRESS:
        addresMedOffset = event_data[i] + offset;
        //if (!notComplete && ((event_data[i] + offset) - 4) % 14 == 0) {
        if (!notComplete && addresMedOffset >= firstWrite && (addresMedOffset - firstWrite) % 14 == 0) {
          es = ES_FOUND_START_ADRESS;
        //} else if (notComplete && ((event_data[i] + offset) - 4) % 14 == buf_n) {
        } else if (notComplete && addresMedOffset >= firstWrite && (addresMedOffset - firstWrite) % 14 == buf_n) {
          es = ES_FOUND_START_ADRESS;
        } else {
          es = ES_STOP;
        }
        break;
      case ES_FOUND_START_ADRESS:
        if (event_type[i] == EV_STOP) {
          notComplete = true;
          es = EV_STOP;
          break;
        }
        buf[buf_n] = event_data[i];
        buf_n++;

        if (buf_n > (buf_length - 1)) {
          return BPData{
            .sys = buf[0] + 25,
            .dia = buf[1],
            .puls = buf[2],
            .dataError = false,
          };
        }
        break;
    }
  }

  printI2CKommunikationVedFejl();

  return BPData {
    .sys = 0,
    .dia = 0,
    .puls = 0,
    .dataError = true,
  };
}

void slukBP() {
  digitalWrite(8, HIGH);
  bpSlukTid = millis();
}

bool BPSlukket() {
  if (millis() - bpSlukTid < 500) {
    return false;
  }

  digitalWrite(8, LOW);
  return true;
}