#include "BluetoothSerial.h"
BluetoothSerial SerialBT;

#define TRIG1 5
#define ECHO1 18

#define TRIG2 19
#define ECHO2 21

int distance1, distance2;

int readDistance(int trigPin, int echoPin) {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);

  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  long duration = pulseIn(echoPin, HIGH, 30000); // 30ms timeout
  if(duration == 0) duration = 30000;
  int distance = duration * 0.034 / 2;
  return distance;
}

void setup() {
  Serial.begin(115200);

  if(!SerialBT.begin("SmartRoad")) {
    Serial.println("Bluetooth initialization failed!");
  } else {
    Serial.println("Bluetooth ready!");
  }

  pinMode(TRIG1, OUTPUT);
  pinMode(ECHO1, INPUT);

  pinMode(TRIG2, OUTPUT);
  pinMode(ECHO2, INPUT);
}

void loop() {
  distance1 = readDistance(TRIG1, ECHO1);
  delay(50);
  distance2 = readDistance(TRIG2, ECHO2);

  SerialBT.print("D1:");
  SerialBT.print(distance1);
  SerialBT.print(",D2:");
  SerialBT.println(distance2);

  delay(500);
}
