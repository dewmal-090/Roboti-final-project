#define ldrPin A0
#define ledPin 7

void setup() {
  pinMode(ledPin, OUTPUT);
}

void loop() {
 int lightLevel = analogRead(ldrPin);

  if (lightLevel > 400) {
    digitalWrite(ledPin, 1);
  } else {
    digitalWrite(ledPin, 0);
  }
}