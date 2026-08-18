#define motorPin 6

void setup() {
  pinMode(motorPin, OUTPUT);
}

void loop() {
  digitalWrite(motorPin, 1);
  delay(500);
  digitalWrite(motorPin, 0);
  delay(500);
}