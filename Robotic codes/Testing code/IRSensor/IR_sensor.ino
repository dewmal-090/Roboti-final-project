#include <Ultrasonic.h>
#include <Servo.h>
#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>

#define trigPin      9
#define echoPin      10
#define servoPin     5
#define leftLed      11
#define centerLed    6
#define rightLed     13
#define backLed1     A1
#define backLed2     A2
#define ldrPin       A0
#define nightLedPin  7
#define buzzerPin    3
#define irPin        2
#define pushButton   A3

Ultrasonic ultrasonic(trigPin, echoPin);
Servo radarServo;
Adafruit_MPU6050 mpu;

int systemOn = 0;

int lastButtonState = 1;
unsigned long lastDebounceTime = 0;
const unsigned long debounceDelay = 50;
int buttonToggleFlag = 0;

int holeConfirmed = 0;
int irDebounceCount = 0;

int lastIrState = 1;
int sweepAngles[3] = {45, 90, 135};
int sweepIndex = 0;
int sweepState = 0;
unsigned long sweepTimer = 0;
int currentDistance = 0;
const int servoMoveDelay = 300;

int trackingActive = 0;
int trackingLed = -1;

unsigned long blinkTimer = 0;
int blinkState = 0;

const int obstacleThreshold = 50;
const int closeThreshold = 20;

int buzzerActive = 0;
int buzzerPriority = 0;
unsigned long buzzerStepTime = 0;
int buzzerStep = 0;

#define PRI_OBSTACLE 1
#define PRI_HOLE     2
#define PRI_FALL     3

void requestAlert(int priority) {
  if (buzzerActive == 0 || priority > buzzerPriority) {
    buzzerPriority = priority;
    buzzerActive = 1;
    buzzerStep = 0;
    buzzerStepTime = millis();
    noTone(buzzerPin);
  }
}

void updateBuzzer() {
  if (!buzzerActive) return;

  if (buzzerPriority == PRI_FALL) {
    int totalSteps = 10;
    if (buzzerStep >= totalSteps) { buzzerActive = 0; noTone(buzzerPin); return; }
    if (millis() - buzzerStepTime >= 100) {
      buzzerStepTime = millis();
      tone(buzzerPin, (buzzerStep % 2 == 0) ? 1400 : 500, 90);
      buzzerStep++;
    }
  } else if (buzzerPriority == PRI_HOLE) {
    if (buzzerStep == 0) {
      tone(buzzerPin, 400, 600);
      buzzerStepTime = millis();
      buzzerStep = 1;
    }
    if (millis() - buzzerStepTime >= 600) { buzzerActive = 0; }
  } else if (buzzerPriority == PRI_OBSTACLE) {
    if (buzzerStep == 0) {
      tone(buzzerPin, 1000, 200);
      buzzerStepTime = millis();
      buzzerStep = 1;
    }
    if (millis() - buzzerStepTime >= 200) { buzzerActive = 0; }
  }
}

void setup() {
  Serial.begin(9600);
  radarServo.attach(servoPin);

  pinMode(leftLed, OUTPUT);
  pinMode(centerLed, OUTPUT);
  pinMode(rightLed, OUTPUT);
  pinMode(backLed1, OUTPUT);
  pinMode(backLed2, OUTPUT);
  pinMode(nightLedPin, OUTPUT);
  pinMode(irPin, INPUT_PULLUP);
  pinMode(pushButton, INPUT_PULLUP);

  if (!mpu.begin()) {
    Serial.println("MPU6050 not found!");
    while (1) { delay(10); }
  }

  radarServo.write(45);
  Serial.println("System ready. Press button to start.");
}

void loop() {
  int reading = digitalRead(pushButton);
  if (reading != lastButtonState) {
    lastDebounceTime = millis();
  }
  if ((millis() - lastDebounceTime) > debounceDelay) {
    if (reading == 0 && buttonToggleFlag == 0) {
      systemOn = !systemOn;
      Serial.println(systemOn ? "System ON" : "System OFF");
      buttonToggleFlag = 1;
      if (!systemOn) {
        trackingActive = 0;
        sweepIndex = 0;
        sweepState = 0;
        buzzerActive = 0;
        noTone(buzzerPin);
        allOutputsOff();
      }
    }
  }
  lastButtonState = reading;
  if (reading == 1) buttonToggleFlag = 0;

  updateBuzzer(); 

 
  if (systemOn) {
    sensors_event_t a, g, temp;
    mpu.getEvent(&a, &g, &temp);
    float totalAccel = sqrt(a.acceleration.x * a.acceleration.x +
                             a.acceleration.y * a.acceleration.y +
                             a.acceleration.z * a.acceleration.z);
    if (totalAccel > 20) {
      Serial.println("Fall detected!");
      requestAlert(PRI_FALL);
    }

    int irReading = digitalRead(irPin);
    if (irReading == lastIrState) {
      irDebounceCount++;
    } else {
      irDebounceCount = 0;
      lastIrState = irReading;
    }
    if (irReading == 0 && irDebounceCount >= 3) {
      if (!holeConfirmed) {
        Serial.println("Hole confirmed!");
        holeConfirmed = 1;
        requestAlert(PRI_HOLE);
      }
    } else if (irReading == 1 && irDebounceCount >= 6) {
      if (holeConfirmed) {
        Serial.println("Hole cleared.");
        holeConfirmed = 0;
      }
    }

    int lightLevel = analogRead(ldrPin);
    if (lightLevel > 450) {
      digitalWrite(nightLedPin, 1);
    } else if (lightLevel < 350) {
      digitalWrite(nightLedPin, 0);
    }

    
    if (!trackingActive) {
      int angle = sweepAngles[sweepIndex];
      switch(sweepState) {
        case 0:
          radarServo.write(angle);
          sweepTimer = millis();
          sweepState = 1;
          break;
        case 1:
          if (millis() - sweepTimer >= servoMoveDelay) {
            sweepState = 2;
          }
          break;
        case 2:
          currentDistance = ultrasonic.read();
          Serial.print("Angle: "); Serial.print(angle);
          Serial.print(" | Dist: "); Serial.println(currentDistance);
          if (currentDistance > 0 && currentDistance < obstacleThreshold) {
            Serial.println("Object detected - TRACKING");
            digitalWrite((angle == 45 ? leftLed : (angle == 90 ? centerLed : rightLed)), 1);
            trackingActive = 1;
            trackingLed = (angle == 45 ? leftLed : (angle == 90 ? centerLed : rightLed));
            requestAlert(PRI_OBSTACLE);
            sweepState = 0;
            break;
          } else {
            digitalWrite((angle == 45 ? leftLed : (angle == 90 ? centerLed : rightLed)), 0);
          }
          sweepIndex++;
          if (sweepIndex >= 3) sweepIndex = 0;
          sweepState = 0;
          break;
      }
    } else {
      int dist = ultrasonic.read();
      if (dist > 0 && dist < obstacleThreshold) {
        digitalWrite(trackingLed, 1);
        if (dist < closeThreshold) {
          Serial.println("URGENT: Too close!");
          int blinkDelay = map(dist, 0, closeThreshold, 50, 300);
          if (millis() - blinkTimer >= blinkDelay) {
            blinkTimer = millis();
            blinkState = !blinkState;
            digitalWrite(backLed1, blinkState);
            digitalWrite(backLed2, blinkState);
          }
        } else {
          digitalWrite(backLed1, 0);
          digitalWrite(backLed2, 0);
        }
      } else {
        Serial.println("Object cleared.");
        digitalWrite(trackingLed, 0);
        digitalWrite(backLed1, 0);
        digitalWrite(backLed2, 0);
        trackingActive = 0;
        sweepState = 0;
        blinkState = 0;
      }
    }

  } else {
    allOutputsOff();
  }
}

void allOutputsOff() {
  digitalWrite(leftLed, 0);
  digitalWrite(centerLed, 0);
  digitalWrite(rightLed, 0);
  digitalWrite(backLed1, 0);
  digitalWrite(backLed2, 0);
  digitalWrite(nightLedPin, 0);
}