#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>

// --------- LCD I2C ---------
LiquidCrystal_I2C lcd(0x27, 16, 2);

// --------- DHT ---------
#define DHTPIN A0
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

// --------- الحساسات والمخرجات ---------
#define LDR_PIN A1
#define RAIN_PIN A2
#define LED 5
#define BUZZER 6

void setup() {
  Serial.begin(9600);
  
  // LCD
  lcd.init();
  lcd.backlight();
  
  // DHT
  dht.begin();

  // Pins
  pinMode(LDR_PIN, INPUT);
  pinMode(RAIN_PIN, INPUT);
  pinMode(LED, OUTPUT);
  pinMode(BUZZER, OUTPUT);
}

void loop() {
  // --- قراءة DHT ---
  float temp = dht.readTemperature();
  float hum = dht.readHumidity();
  
  // --- قراءة LDR ---
  int light = analogRead(LDR_PIN);

  // --- قراءة Rain Sensor ---
  int rain = digitalRead(RAIN_PIN); // 0 = مطر، 1 = جاف

  // --- التحكم في LED حسب الضوء ---
  if(light < 400) {  // الجو مظلم
    digitalWrite(LED, HIGH);
  } else {
    digitalWrite(LED, LOW);
  }

  // --- التحكم في Buzzer حسب المطر ---
  if(rain == 0) { // لو فيه مطر
    digitalWrite(BUZZER, HIGH);
  } else {
    digitalWrite(BUZZER, LOW);
  }

  // --- عرض البيانات على LCD ---
  lcd.setCursor(0,0);
  lcd.print("T:");
  lcd.print(temp,1);
  lcd.print("C H:");
  lcd.print(hum,0);

  lcd.setCursor(0,1);
  if(rain == 0) {
    lcd.print("Warning: Rain   ");
  } else {
    lcd.print("L:");
    lcd.print(light);
    lcd.print("               "); // تنظيف السطر
  }

  delay(500);
}
