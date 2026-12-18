const int inputPin = A1;

void setup() {
  Serial.begin(115200);
  pinMode(inputPin, INPUT);
}

void loop() {
  uint32_t pulseCount = 0;
  uint64_t lastPulseUs = 0;
  bool prev = false;
  uint32_t idle = 0;

  while (true) {
    // Signal fra Analog Discovery regnes som færdig, når der har været stille i 10 ms
    if (idle > 10000) {
      if (pulseCount > 0) {
        Serial.print("Talte pulser: ");
        Serial.println(pulseCount);
      }
      pulseCount = 0;
      return;
    }

    bool cur = digitalRead(inputPin);
    if (cur == prev) {
      idle++;
      continue;
    }
    idle = 0;

    if (cur && (cur != prev)) {
      pulseCount++;
    }
    prev = cur;
  }
}