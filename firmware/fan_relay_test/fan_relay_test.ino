// ==========================================
// AERION - EXHAUST FAN & RELAY TEST SKETCH
// Toggles GPIO 23 ON for 5s and OFF for 5s
// ==========================================

#define FAN_PIN 23
#define FAN_ON  HIGH
#define FAN_OFF LOW

void setup() {
  Serial.begin(115200);
  pinMode(FAN_PIN, OUTPUT);
  digitalWrite(FAN_PIN, FAN_OFF);
  Serial.println("Exhaust Fan Test Started");
}

void loop() {
  Serial.println("FAN ON");
  digitalWrite(FAN_PIN, FAN_ON);
  delay(5000);

  Serial.println("FAN OFF");
  digitalWrite(FAN_PIN, FAN_OFF);
  delay(5000);
}
