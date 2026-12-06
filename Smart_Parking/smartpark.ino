/*
  Smart Parking - ESP32 (original logic + MQTT for Node-RED)
  Libraries (Library Manager):
   - MFRC522 (by GithubCommunity)
   - ESP32Servo
   - LiquidCrystal_I2C (by Frank de Brabander)
   - PubSubClient (by Nick O'Leary)
*/
#include <SPI.h>
#include <MFRC522.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <ESP32Servo.h>
#include <WiFi.h>
#include <PubSubClient.h>

// ================== PINS ==================
#define RFID_SS    5
#define RFID_RST   15      // SCK=18 MISO=19 MOSI=23
#define LCD_SDA    21
#define LCD_SCL    22

#define SERVO_IN_PIN   13
#define SERVO_OUT_PIN  14

const int SLOT_IR[5] = {32, 33, 34, 35, 36};   // IR of the 5 normal slots
#define EXIT_IR     25
#define BUZZER      26
#define FLAME_PIN   27
#define ROTARY_IR   4      // IR at the rotary entrance
#define MOTOR_IN1   16     // motor driver (L298N / L9110)
#define MOTOR_IN2   17
#define RESET_BTN   2      // button to clear rotary slots (to GND)

// ================== SETTINGS ==================
#define IR_ACTIVE        LOW     // most IR modules give LOW when they see an object
#define FLAME_ACTIVE     LOW     // flame module gives LOW when fire detected
#define SERVO_CLOSED     0
#define SERVO_OPEN       90
#define GATE_OPEN_MS     4000    // entrance gate closes 4 s after opening
#define EXIT_CLOSE_DELAY 2000    // exit closes 2 s after the car passes
#define ROTARY_SETTLE_MS 1000    // wait after car enters rotary before rotating
#define STEP_MS          1500    // time for the motor to turn 120 degrees  <-- CALIBRATE
// 3 slots => 360/3 = 120 degrees per step. 2 steps = 240 degrees.

// ---- WiFi / MQTT (2.4GHz only) ----
const char* WIFI_SSID = "Mwafy";
const char* WIFI_PASS = "1372004000";
const char* MQTT_HOST = "172.20.10.5";   // IP of the computer running Node-RED (check with ipconfig)
const int   MQTT_PORT = 1883;

// Allowed cards (print UID in Serial Monitor then put yours here)
byte allowedCards[][4] = {
  {0x53, 0x42, 0xB6, 0x56},
  {0x4B, 0xCD, 0x4B, 0x06}
};
const int NUM_CARDS = sizeof(allowedCards) / sizeof(allowedCards[0]);

// ================== OBJECTS ==================
MFRC522 rfid(RFID_SS, RFID_RST);
LiquidCrystal_I2C lcd(0x27, 16, 2);   // use 0x3F if nothing shows
Servo gateIn, gateOut;
WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);
unsigned long lastStatus = 0, lastTry = 0;

// ================== STATE ==================
bool entryOpen = false;
bool entryManual = false;
unsigned long entryOpenAt = 0;

bool exitOpen = false;
bool exitManual = false;
unsigned long exitClearSince = 0;

bool fireActive = false;

bool rotaryOcc[3] = {false, false, false};
int  entryIdx = 0;               // which rotary slot is currently at the entrance
bool motorRunning = false;
unsigned long motorEndAt = 0;
bool waitingToRotate = false;
unsigned long rotateAt = 0;
bool lastRotaryIR = false;

String msg = "";
unsigned long msgUntil = 0;
unsigned long lastLcd = 0;

// ================== HELPERS ==================
bool irSeen(int pin) { return digitalRead(pin) == IR_ACTIVE; }

void beep(int times, int ms = 100) {
  for (int i = 0; i < times; i++) {
    digitalWrite(BUZZER, HIGH); delay(ms);
    digitalWrite(BUZZER, LOW);  delay(ms);
  }
}

void showMsg(const String &m, unsigned long dur = 2000) {
  msg = m; msgUntil = millis() + dur;
  lastLcd = 0;   // force the LCD to refresh immediately
}

int freeNormal() {
  int c = 0;
  for (int i = 0; i < 5; i++) if (!irSeen(SLOT_IR[i])) c++;
  return c;
}
int freeRotary() {
  int c = 0;
  for (int i = 0; i < 3; i++) if (!rotaryOcc[i]) c++;
  return c;
}

bool cardAllowed() {
  for (int i = 0; i < NUM_CARDS; i++) {
    bool ok = true;
    for (int j = 0; j < 4; j++)
      if (rfid.uid.uidByte[j] != allowedCards[i][j]) { ok = false; break; }
    if (ok) return true;
  }
  return false;
}

void motorStop()    { digitalWrite(MOTOR_IN1, LOW);  digitalWrite(MOTOR_IN2, LOW); }
void motorForward() { digitalWrite(MOTOR_IN1, HIGH); digitalWrite(MOTOR_IN2, LOW); }

void updateLCD() {
  if (millis() - lastLcd < 300) return;
  lastLcd = millis();
  lcd.setCursor(0, 0);
  if (fireActive) {
    lcd.print("!! FIRE ALARM !!");
    lcd.setCursor(0, 1);
    lcd.print("  EXIT OPENED   ");
    return;
  }
  char l1[17];
  snprintf(l1, sizeof(l1), "Std:%d/5 Rot:%d/3", freeNormal(), freeRotary());
  lcd.print(l1);
  lcd.setCursor(0, 1);
  String l2 = (millis() < msgUntil) ? msg : (freeNormal() + freeRotary() == 0 ? "PARKING FULL" : "Scan your card");
  while (l2.length() < 16) l2 += ' ';
  lcd.print(l2.substring(0, 16));
}

// ================== MQTT ==================
void pubEvent(const char* topic, const String &json) {
  if (mqtt.connected()) mqtt.publish(topic, json.c_str());
}

void onMqtt(char* topic, byte* payload, unsigned int len) {
  String t = topic, p = "";
  for (unsigned int i = 0; i < len; i++) p += (char)payload[i];
  p.trim(); p.toLowerCase();

  if (t == "parking/cmd/entry") {
    if (p == "open") {
      if (entryOpen) return;
      if (freeNormal() + freeRotary() == 0) { showMsg("PARKING FULL", 2000); return; }
      gateIn.write(SERVO_OPEN);
      entryOpen = true; entryManual = false; entryOpenAt = millis();
      showMsg("OPENED (APP)", GATE_OPEN_MS);
      pubEvent("parking/entry", "{\"uid\":\"APP\"}");
    } else if (p == "close") {
      gateIn.write(SERVO_CLOSED); entryOpen = false; entryManual = false;
    }
  } else if (t == "parking/cmd/exit") {
    if (fireActive) return;   // during fire the exit stays open
    if (p == "open") {
      gateOut.write(SERVO_OPEN); exitOpen = true; exitManual = true;
    } else if (p == "close") {
      gateOut.write(SERVO_CLOSED); exitOpen = false; exitManual = false;
    }
  }
}

void publishStatus() {
  char buf[96];
  snprintf(buf, sizeof(buf),
    "{\"n\":%d,\"r\":%d,\"fire\":%d,\"in\":%d,\"out\":%d}",
    5 - freeNormal(), 3 - freeRotary(), fireActive ? 1 : 0, entryOpen ? 1 : 0, exitOpen ? 1 : 0);
  mqtt.publish("parking/status", buf);
}

void mqttLoop() {
  if (WiFi.status() != WL_CONNECTED) {
    if (millis() - lastTry > 5000) { lastTry = millis(); WiFi.reconnect(); }
    return;
  }
  if (!mqtt.connected()) {
    if (millis() - lastTry > 3000) {
      lastTry = millis();
      if (mqtt.connect("esp32-parking")) {
        mqtt.subscribe("parking/cmd/entry");
        mqtt.subscribe("parking/cmd/exit");
      }
    }
    return;
  }
  mqtt.loop();
  if (millis() - lastStatus > 1000) { lastStatus = millis(); publishStatus(); }
}

// ================== ENTRANCE (RFID) ==================
void handleRFID() {
  if (entryOpen) return;
  if (!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial()) return;

  Serial.print("UID: ");
  for (byte i = 0; i < rfid.uid.size; i++) Serial.printf("0x%02X ", rfid.uid.uidByte[i]);
  Serial.println();

  bool allowed = cardAllowed();
  Serial.println(allowed ? "ALLOWED" : "INVALID");

  if (!allowed) {
    showMsg("INVALID", 2000);
    updateLCD();
    beep(3, 150);
  } else if (freeNormal() + freeRotary() == 0) {
    showMsg("PARKING FULL", 2000);
    updateLCD();
    beep(2, 300);
  } else {
    showMsg("ALLOWED", GATE_OPEN_MS);
    updateLCD();                 // show the message before the beep blocks the code
    gateIn.write(SERVO_OPEN);
    entryOpen = true;
    entryManual = false;
    entryOpenAt = millis();

    String uidStr = "";
    for (byte i = 0; i < rfid.uid.size; i++) {
      if (i) uidStr += " ";
      char h[3]; sprintf(h, "%02X", rfid.uid.uidByte[i]);
      uidStr += h;
    }
    pubEvent("parking/entry", "{\"uid\":\"" + uidStr + "\"}");

    beep(1, 150);
  }
  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();
}

void handleEntryGate() {
  if (entryOpen && !entryManual && millis() - entryOpenAt >= GATE_OPEN_MS) {
    gateIn.write(SERVO_CLOSED);
    entryOpen = false;
  }
}

// ================== EXIT GATE + FIRE ==================
void handleExitAndFire() {
  bool fire = (digitalRead(FLAME_PIN) == FLAME_ACTIVE);

  if (fire && !fireActive) {
    fireActive = true;
    gateOut.write(SERVO_OPEN);
    exitOpen = true;
    lcd.clear();
  } else if (!fire && fireActive) {
    fireActive = false;
    digitalWrite(BUZZER, LOW);
    lcd.clear();
    exitClearSince = millis();   // close after a delay
  }

  if (fireActive) {
    digitalWrite(BUZZER, (millis() / 300) % 2);   // siren-like beeping
    return;
  }

  if (irSeen(EXIT_IR)) {
    if (!exitOpen) {
      gateOut.write(SERVO_OPEN);
      exitOpen = true;
      showMsg("Goodbye!", 3000);
      pubEvent("parking/exit", "{\"x\":1}");
    }
    exitClearSince = millis();
  } else if (exitOpen && !exitManual && millis() - exitClearSince >= EXIT_CLOSE_DELAY) {
    gateOut.write(SERVO_CLOSED);
    exitOpen = false;
  }
}

// ================== ROTARY PARKING ==================
void handleRotary() {
  // end of rotation
  if (motorRunning && millis() >= motorEndAt) {
    motorStop();
    motorRunning = false;
    showMsg("Rotary ready", 1500);
  }

  bool seen = irSeen(ROTARY_IR);
  // new car detected at rotary entrance (IR reading -> car counted -> motor runs)
  if (seen && !lastRotaryIR && !motorRunning && !waitingToRotate) {
    if (!rotaryOcc[entryIdx]) {
      rotaryOcc[entryIdx] = true;
      pubEvent("parking/rotary", "{\"r\":1}");
      showMsg("Rotary: car in", 2000);
      beep(1, 100);
      waitingToRotate = true;
      rotateAt = millis() + ROTARY_SETTLE_MS;
    }
  }
  lastRotaryIR = seen;

  // after the car settles, bring the next empty slot
  if (waitingToRotate && millis() >= rotateAt) {
    waitingToRotate = false;
    int steps = 0;
    for (int k = 1; k <= 2; k++) {
      if (!rotaryOcc[(entryIdx + k) % 3]) { steps = k; break; }   // 1 step=120, 2 steps=240
    }
    if (steps > 0) {
      entryIdx = (entryIdx + steps) % 3;
      motorForward();
      motorRunning = true;
      motorEndAt = millis() + (unsigned long)steps * STEP_MS;
      showMsg("Rotating...", steps * STEP_MS);
    } else {
      showMsg("Rotary FULL", 3000);
      beep(2, 300);
    }
  }

  // clear button
  static unsigned long lastBtn = 0;
  if (digitalRead(RESET_BTN) == LOW && millis() - lastBtn > 500) {
    lastBtn = millis();
    for (int i = 0; i < 3; i++) rotaryOcc[i] = false;
    showMsg("Rotary cleared", 2000);
    beep(1, 100);
  }
}

// ================== SETUP / LOOP ==================
void setup() {
  Serial.begin(115200);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setCallback(onMqtt);
  mqtt.setSocketTimeout(2);

  for (int i = 0; i < 5; i++) pinMode(SLOT_IR[i], INPUT);
  pinMode(EXIT_IR, INPUT);
  pinMode(ROTARY_IR, INPUT);
  pinMode(FLAME_PIN, INPUT);
  pinMode(BUZZER, OUTPUT);
  pinMode(MOTOR_IN1, OUTPUT);
  pinMode(MOTOR_IN2, OUTPUT);
  pinMode(RESET_BTN, INPUT_PULLUP);
  motorStop();
  digitalWrite(BUZZER, LOW);

  gateIn.attach(SERVO_IN_PIN);
  gateOut.attach(SERVO_OUT_PIN);
  gateIn.write(SERVO_CLOSED);
  gateOut.write(SERVO_CLOSED);

  Wire.begin(LCD_SDA, LCD_SCL);
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0); lcd.print("Smart Parking");
  lcd.setCursor(0, 1); lcd.print("Starting...");

  SPI.begin();
  rfid.PCD_Init();
  rfid.PCD_DumpVersionToSerial();
  delay(1500);
  lcd.clear();
  beep(1, 200);
}

void loop() {
  mqttLoop();
  handleExitAndFire();
  if (!fireActive) {
    handleRFID();
    handleEntryGate();
    handleRotary();
  } else {
    motorStop();           // stop rotary during fire
    motorRunning = false;
  }
  updateLCD();
}
