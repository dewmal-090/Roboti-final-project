#define PB 2
#define LED 3
int x = 0;

void setup() {
  pinMode(PB,INPUT);
  pinMode(LED,OUTPUT);
}

void loop() {
  int PB_state = digitalRead(PB);
  if (PB_state==1) {
    x=!x;
    delay(100);
  }
  else {
    digitalWrite(LED,x);
  }
}