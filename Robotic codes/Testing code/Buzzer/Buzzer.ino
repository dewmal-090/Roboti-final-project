#define buzzerPin 7

void setup() {
  Serial.begin(9600);
  tone(buzzerPin, 1000, 300); // frequency 1000Hz, for 300ms
  Serial.println("Buzzer test");
}

void loop() {
  // nothing yet
}