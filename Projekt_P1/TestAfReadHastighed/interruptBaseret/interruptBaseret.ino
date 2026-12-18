const int inputPin = A1;

volatile uint32_t pulseCount = 0;
volatile bool interruptHappend = false;

uint64_t idle = 0;

void onPulse() {
  pulseCount++;
  interruptHappend = true;
}

void setup() {
  Serial.begin(115200);
  pinMode(inputPin, INPUT);
  attachInterrupt(digitalPinToInterrupt(inputPin), onPulse, RISING);
}

void loop() {
  noInterrupts();
  uint32_t count = pulseCount;
  if (interruptHappend) {
    idle = 0;
    interruptHappend = false;
  }
  interrupts();
  idle++;

  // Signal fra Analog Discovery regnes som færdig, når der har været stille i 10 ms
  if (count > 0 && idle > 10000) {
    Serial.print("Talte pulser: ");
    Serial.println(count);
    idle = 0;
    noInterrupts();
    pulseCount = 0;
    interrupts();
  }
}