#include <Servo.h>

void moveServo(Servo &servo, int &currentPos, int targetPos);

// Servo definitions
Servo servoBase;
Servo servoLink1;
Servo servoLink2;
Servo servoGripperBase;  // Gripper base (rotation of the gripper)
Servo servoGripper;

int posBase = 90;
int posLink1 = 90;
int posLink2 = 90;
int posGripperBase = 90;  // Initial base position
int posGripper = 90;      // Initial gripper position

int speedDelay = 30;  // Increased delay due to weight (half a kilo)

void setup() {
  servoBase.attach(3);
  servoLink1.attach(6);
  servoLink2.attach(9);
  servoGripperBase.attach(10);  // Attach gripper base
  servoGripper.attach(11);

  servoBase.write(posBase);
  servoLink1.write(posLink1);
  servoLink2.write(posLink2);
  servoGripperBase.write(posGripperBase);
  servoGripper.write(posGripper);
}

void loop() {
  // 1. Move toward the object (e.g. to the left side)
  moveServo(servoBase, posBase, 60); // Rotate base toward the object

  // 2. Open the gripper
  moveServo(servoGripper, posGripper, 110);

  // 3. Rotate gripper base to a comfortable grabbing angle
  moveServo(servoGripperBase, posGripperBase, 130);  // Rotate gripper base to change gripper angle

  // 4. Arm goes down to grab the object
  moveServo(servoLink1, posLink1, 100);
  moveServo(servoLink2, posLink2, 120);

  delay(500);  // Extra delay because the object is heavy

  // 5. Close the gripper (grabs the object)
  moveServo(servoGripper, posGripper, 90);
  delay(500);

  // 6. Lift the object
  moveServo(servoLink2, posLink2, 90);
  moveServo(servoLink1, posLink1, 90);

  // 7. Move toward the drop-off location (e.g. to the right side)
  moveServo(servoBase, posBase, 120);

  // 8. Arm goes down
  moveServo(servoLink1, posLink1, 100);
  moveServo(servoLink2, posLink2, 120);

  // 9. Open the gripper (release the object)
  moveServo(servoGripper, posGripper, 110);
  delay(500);

  // 10. Return gripper base to default
  moveServo(servoGripperBase, posGripperBase, 90);

  // 11. Return everything to home position
  moveServo(servoLink2, posLink2, 90);
  moveServo(servoLink1, posLink1, 90);
  moveServo(servoBase, posBase, 90);
  moveServo(servoGripper, posGripper, 90);

  delay(3000); // Delay before repeating the cycle
}

// Servo movement function
void moveServo(Servo &servo, int &currentPos, int targetPos) {
  if (currentPos < targetPos) {
    for (int i = currentPos; i <= targetPos; i++) {
      servo.write(i);
      delay(speedDelay);  // Larger delay for smoother movement
    }
  } else {
    for (int i = currentPos; i >= targetPos; i--) {
      servo.write(i);
      delay(speedDelay);  // Larger delay for smoother movement
    }
  }
  currentPos = targetPos;
}