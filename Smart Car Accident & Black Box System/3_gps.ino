#include <SoftwareSerial.h>
#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>

SoftwareSerial sim808(7, 8);

char phone_no[] = "+201097051153";

Adafruit_MPU6050 mpu;

bool mpuOK = false;
bool systemEnabled = true;
bool alertSent = false;

float VIB_THRESHOLD = 50.0;

String data[10];
String state, latitude, longitude;

#define RELAY_PIN1 12
#define RELAY_PIN2 13

void motorON() {
  digitalWrite(RELAY_PIN1, LOW);
  digitalWrite(RELAY_PIN2, LOW);
}

void motorOFF() {
  digitalWrite(RELAY_PIN1, HIGH);
  digitalWrite(RELAY_PIN2, HIGH);
}

String readSIM(int timeout) {
  String res = "";
  long t = millis();
  while (millis() - t < timeout) {
    while (sim808.available()) {
      res += (char)sim808.read();
    }
  }
  return res;
}

void clearBuffer() {
  while (sim808.available()) {
    sim808.read();
  }
}

void sendSMS(String msg) {
  clearBuffer();
  sim808.print("AT+CMGS=\"");
  sim808.print(phone_no);
  sim808.println("\"");
  delay(500);
  sim808.print(msg);
  delay(300);
  sim808.write(26);
  delay(2000);
  clearBuffer();
}

void parseGPS() {
  clearBuffer();
  sim808.println("AT+CGNSINF");
  delay(500);
  String res = readSIM(1000);
  int idx = res.indexOf("+CGNSINF:");
  if (idx < 0) {
    state = "0";
    return;
  }
  String line = res.substring(idx + 10);
  line.trim();
  int i = 0;
  for (int j = 0; j < 10; j++) data[j] = "";
  for (int k = 0; k < line.length(); k++) {
    if (line[k] == ',') i++;
    else if (i < 10) data[i] += line[k];
  }
  state     = data[1];
  latitude  = data[3];
  longitude = data[4];
  latitude.trim();
  longitude.trim();
}

void sendLocation() {
  parseGPS();
  if (state == "1" && latitude != "" && longitude != "") {
    String coords = "Lat: " + latitude + "\nLon: " + longitude;
    sendSMS(coords);
  } else {
    sendSMS("GPS not fixed yet");
  }
}

float getVibrationPercent() {
  if (!mpuOK) return 0;
  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);
  float magnitude = sqrt(
    g.gyro.x * g.gyro.x +
    g.gyro.y * g.gyro.y +
    g.gyro.z * g.gyro.z
  );
  return constrain((magnitude / 15.1) * 100.0, 0.0, 100.0);
}

void executeCommand(String txt) {
  txt.toUpperCase();
  if (txt.indexOf("START") >= 0) {
    systemEnabled = true;
    alertSent = false;
    motorON();
    Serial.println("SYSTEM STARTED");
  }
  else if (txt.indexOf("STOP") >= 0) {
    systemEnabled = false;
    motorOFF();
    Serial.println("SYSTEM STOPPED");
  }
  else if (txt.indexOf("LOCATION") >= 0) {
    sendLocation();
  }
}

void checkSMS() {
  if (!sim808.available()) return;
  String incoming = readSIM(500);
  if (incoming.length() == 0) return;
  Serial.println("GOT: " + incoming);
  String upper = incoming;
  upper.toUpperCase();

  // ===== بدل ما تستنى +CMTI بس =====
  if (upper.indexOf("+CMTI") >= 0 ||
      upper.indexOf("+CMGR") >= 0 ||
      upper.indexOf("START") >= 0 ||
      upper.indexOf("STOP")  >= 0 ||
      upper.indexOf("LOCATION") >= 0) {

    delay(200);
    clearBuffer();
    sim808.println("AT+CMGL=\"ALL\"");
    String sms = readSIM(1000);
    Serial.println("SMS: " + sms);
    executeCommand(sms);
    sim808.println("AT+CMGD=1,4");
    delay(200);
    clearBuffer();
  }
}

void setup() {
  Serial.begin(9600);
  sim808.begin(9600);
  Wire.begin();

  digitalWrite(RELAY_PIN1, LOW);
  digitalWrite(RELAY_PIN2, LOW);
  pinMode(RELAY_PIN1, OUTPUT);
  pinMode(RELAY_PIN2, OUTPUT);
  delay(300);

  int tries = 0;
  while (!mpu.begin()) {
    delay(200);
    tries++;
    if (tries >= 5) {
      mpuOK = false;
      goto sim_init;
    }
  }
  mpuOK = true;

sim_init:
  delay(100);
  sim808.println("AT");                 delay(200);
  sim808.println("AT+CMGF=1");         delay(200);
  sim808.println("AT+CGNSPWR=1");      delay(200);
  sim808.println("AT+CNMI=2,2,0,0,0"); delay(200);

  Serial.println("SYSTEM READY");
}

void loop() {
  checkSMS();

  if (!systemEnabled) {
    delay(50);
    return;
  }

  float vib = getVibrationPercent();
  Serial.print("Vibration: ");
  Serial.println(vib);

  if (vib >= VIB_THRESHOLD && !alertSent) {
    parseGPS();
    String msg = "Vibration Alert!\n";
    msg += "Intensity: " + String(vib, 1) + "%\n";
    if (state == "1" && latitude != "" && longitude != "") {
      msg += "Lat: " + latitude + "\n";
      msg += "Lon: " + longitude;
    } else {
      msg += "GPS not fixed";
    }
    sendSMS(msg);
    alertSent = true;
  }

  if (vib < VIB_THRESHOLD) {
    alertSent = false;
  }

  delay(100);
} 
