#include <SoftwareSerial.h>

SoftwareSerial BTSerial(10, 11); // RX, TX

void setup() {
  Serial.begin(9600);
  BTSerial.begin(9600);
  
  Serial.println("=== HC-05 TEST ===");
  Serial.println("Waiting for connection...");
  
  // Send a message to the phone if connected
  BTSerial.println("HC-05 connected!");
}

void loop() {
  // Forward from phone to Serial Monitor
  if (BTSerial.available()) {
    char c = BTSerial.read();
    Serial.print("Phone said: ");
    Serial.println(c);
  }
  
  // Forward from Serial Monitor to phone
  if (Serial.available()) {
    char c = Serial.read();
    BTSerial.print("Arduino says: ");
    BTSerial.println(c);
  }
  
  // Send heartbeat every 3 seconds (so you know it's alive)
  static unsigned long lastSend = 0;
  if (millis() - lastSend > 3000) {
    lastSend = millis();
    BTSerial.println("ALIVE");
    Serial.println("Sent ALIVE to phone");
  }
}