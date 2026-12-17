#include <AccelStepper.h>
#include <EEPROM.h>
#define MotorInterfaceType 1
#define STEP_PIN_XY 2
#define DIR_PIN_XY 3
#define STEP_PIN_Z 4
#define DIR_PIN_Z 5
#define STEP_PIN_EXTENSION 6
#define DIR_PIN_EXTENSION 7

// Start accelstepper
AccelStepper stepper(MotorInterfaceType, STEP_PIN_XY, DIR_PIN_XY); //XY angle
AccelStepper stepper2(MotorInterfaceType, STEP_PIN_Z, DIR_PIN_Z); //Z angle
AccelStepper stepper3(MotorInterfaceType, STEP_PIN_EXTENSION, DIR_PIN_EXTENSION); //Extension

// Opening the serial port from Python resets the Arduino, which would reset
// AccelStepper's position counters to 0 even though the motors haven't moved.
// To keep moves the same after a reset, we save to EEPROM
#define POSITION_MAGIC 0x54525254UL // Marks EEPROM as holding valid positions
struct SavedPositions {
  unsigned long magic;
  long xy;
  long z;
  long extension;
};

void savePositions() {
  SavedPositions p = {POSITION_MAGIC, stepper.currentPosition(), stepper2.currentPosition(), stepper3.currentPosition()};
  EEPROM.put(0, p); // put() only writes bytes that changed, so this is cheap on EEPROM wear
}

void loadPositions() {
  SavedPositions p;
  EEPROM.get(0, p);
  if (p.magic == POSITION_MAGIC) {
    stepper.setCurrentPosition(p.xy);
    stepper2.setCurrentPosition(p.z);
    stepper3.setCurrentPosition(p.extension);
  }
  // Otherwise EEPROM is blank (first run), so assume the motors are at 0
}

// 5000 steps == 1 rotation so 1 degree = (5000/360) steps
int moveXY(float angle) {
  long steps = round(angle * (5000.0f/360.0f)); // Long is safer as over 32767 steps will cause an error
  stepper.moveTo(steps);
  return 0;
}
// 5000 steps == 1 rotation so 1 degree = (5000/360) steps
int moveZ(float angle) {
  long steps = round(angle * (5000.0f/360.0f));
  stepper2.moveTo(steps);
  return 0;
}

int extend(float extension) { // Todo: extension is measured in cm, needs conversion to steps
  float a = (extension * 1);
  int b = round(a);
  stepper3.moveTo(b);
  return 0;
}

void setup() {
  Serial.begin(9600);
  stepper.setMaxSpeed(1000);
  stepper.setAcceleration(500);
  stepper2.setMaxSpeed(1000);
  stepper2.setAcceleration(500);
  stepper3.setMaxSpeed(1000);
  stepper3.setAcceleration(500);
  loadPositions(); // Restore where the motors were before the reset
}

void loop() {
  if (Serial.available() > 0) {
    String msg = Serial.readString();
    msg.trim();
    Serial.print("Recieved: ");
    Serial.println(msg);
    if (msg == "STOP") {
      // Python script is ending, save current position.
      savePositions();
      Serial.println("Saved");
      return;
    }
    if (msg == "END") {
      stepper.moveTo(0);
      stepper2.moveTo(0);
      stepper3.moveTo(0);
    }
    else {
      // Convert string to xy angle and z angle
      String msg1;
      String msg2;
      String msg3;
      bool switch1 = false;
      bool switch2 = false;
      // looping over string to produce x and y strings
      for (char n : msg) {
        if (n == ',') {
          if (switch1) {
            // Switch to extension
            switch2 = true;
          }
          // Switch to z angle
          switch1 = true;
        }
        else if (switch2) {
        msg3 = msg3 + n;
        }
        else if (switch1) {
        msg2 = msg2 + n;
        }
        else {
        msg1 = msg1 + n;
        }
      }
    float xy = msg1.toFloat();
    float z = msg2.toFloat();
    float extension = msg3.toFloat();
    // Only prints up to 2 decimal places
    Serial.println(xy);
    Serial.println(z);
    Serial.println(extension);
    moveXY(xy);
    moveZ(z);
    extend(extension);
    }
    // Run the motors for both normal moves and END
    while (stepper.distanceToGo() != 0 || stepper2.distanceToGo() != 0 || stepper3.distanceToGo() != 0) {
      stepper.run();
      stepper2.run();
      stepper3.run();
    }
    Serial.println("Done");
  }
}
