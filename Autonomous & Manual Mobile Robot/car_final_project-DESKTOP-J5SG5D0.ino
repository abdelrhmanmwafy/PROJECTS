                                                                                                                       //////////////////////////////////////////////
//        RemoteXY include library          //
//////////////////////////////////////////////

#define REMOTEXY_MODE__HARDSERIAL

#define REMOTEXY_SERIAL Serial
#define REMOTEXY_SERIAL_SPEED 9600 

#include <RemoteXY.h>
#include <Servo.h>

// RemoteXY GUI configuration  
#pragma pack(push, 1)  
uint8_t RemoteXY_CONF[] =   // 97 bytes
  { 255,5,0,0,0,90,0,18,0,0,0,31,1,106,200,1,1,5,0,1,
  38,28,24,24,0,2,31,117,112,0,1,38,107,24,24,0,2,31,100,111,
  119,110,0,1,65,73,24,24,0,2,31,114,105,103,104,116,0,1,11,73,
  24,24,0,2,31,108,101,102,116,0,2,17,155,69,31,0,2,55,31,16,
  97,117,116,111,109,97,116,105,99,0,109,97,110,117,97,108,0 };
  
struct {
  uint8_t upp;
  uint8_t doo;
  uint8_t ri;
  uint8_t le;
  uint8_t switch1;
  uint8_t connect_flag;
} RemoteXY;   
#pragma pack(pop)

Servo servo;

const int triggerPin = 9;
const int echoPin = 10;
const int motorPins[] = {2, 3, 4, 5};
long distance;

const int safeDistance = 40; // المسافة الآمنة بالسنتمتر
const int servoDelay = 500;  // تأخير حركة السيرفو بالمللي ثانية

void setup() {
  Serial.begin(9600);
  RemoteXY_Init();

  for (int pin : motorPins) {
    pinMode(pin, OUTPUT);
    digitalWrite(pin, LOW);
  }
  
  pinMode(triggerPin, OUTPUT);
  pinMode(echoPin, INPUT);
  
  servo.attach(A0);
  servo.write(90); // ضبط السيرفو على 90 درجة عند البداية
  delay(500);
}

void moveCar(int m1, int m2, int m3, int m4) {
  digitalWrite(motorPins[0], m1);
  digitalWrite(motorPins[1], m2);
  digitalWrite(motorPins[2], m3);
  digitalWrite(motorPins[3], m4);
}

void forward() { moveCar(HIGH, LOW, HIGH, LOW); }
void back()    { moveCar(LOW, HIGH, LOW, HIGH); }
void left()    { moveCar(HIGH, LOW, LOW, HIGH); }
void right()   { moveCar(LOW, HIGH, HIGH, LOW); }
void stopCar() { moveCar(LOW, LOW, LOW, LOW); }

long getDistance() {
  digitalWrite(triggerPin, LOW);
  delayMicroseconds(2);
  
  digitalWrite(triggerPin, HIGH);
  delayMicroseconds(10);
  
  digitalWrite(triggerPin, LOW);
  
  long duration = pulseIn(echoPin, HIGH, 30000); // توقيت نبضة الصدى (بحد أقصى 30 مللي ثانية لتجنب الانتظار الطويل)
  
  long distanceCm = duration * 0.034 / 2; // تحويل المدة إلى مسافة بالسنتمتر

  if (distanceCm == 0 || distanceCm > 400) {
    return 400; // إذا كانت القراءة غير صحيحة، نعتبر أن المسافة كبيرة
  } else {
    return distanceCm;
  }
}

void manualControl() {
  if (RemoteXY.upp) forward();
  else if (RemoteXY.doo) back();
  else if (RemoteXY.le) left();
  else if (RemoteXY.ri) right();
  else stopCar();
}

void automaticControl() {
  servo.write(90); // تأكد أن السيرفو في الوضع الأمامي
  delay(200);

  long forwardDist = getDistance();
  Serial.print("Forward Distance: ");
  Serial.println(forwardDist);

  if (forwardDist >= safeDistance) {
    // إذا كانت المسافة الأمامية آمنة، تقدم للأمام
    forward();
  } else {
    stopCar();

    // قياس المسافة إلى اليمين
    servo.write(15);
    delay(servoDelay);
    long distanceRight = getDistance();
    Serial.print("Right Distance: ");
    Serial.println(distanceRight);

    // قياس المسافة إلى اليسار
    servo.write(165);
    delay(servoDelay);
    long distanceLeft = getDistance();
    Serial.print("Left Distance: ");
    Serial.println(distanceLeft);

    // إعادة السيرفو إلى الوضع الأمامي
    servo.write(90);
    delay(servoDelay);

    // تحديد الاتجاه بناءً على المسافات المقاسة
    if (distanceLeft > distanceRight && distanceLeft > safeDistance) {
      left();
      delay(500);
    } else if (distanceRight > distanceLeft && distanceRight > safeDistance) {
      right();
      delay(500);
    } else {
      back(); // الرجوع للخلف في حال كانت جميع الاتجاهات غير آمنة
      delay(500);
    }
  }
}

void loop() {
  RemoteXY_Handler();

  if (RemoteXY.switch1 == 0
  ) {
    manualControl();
  } else {
    automaticControl();
  }
}
