#include "ESPNow_Control.h"
#include "OLED_Control.h"
#include "JoyStick_Control.h"

struct_joystick_data myJoyStickData;
struct_robotcar_data myRobotCarData;

void setup() {
  Serial.begin(115200);
  setupOLED();
  setupESPNow();
  setupJoyStickControl(); // CHANGE: Includes setupKeypad()
  strncpy(myRobotCarData.status, "N/A", sizeof(myRobotCarData.status) - 1);
  myRobotCarData.status[sizeof(myRobotCarData.status) - 1] = '\0';
  myRobotCarData.speed = 0;
  myRobotCarData.placeholder = 0.0;
  myRobotCarData.rc_counter = 0;
  myRobotCarData.sync_counter = 0;
  myJoyStickData.x = 0;
  myJoyStickData.y = 0;
  strncpy(myJoyStickData.cmd, "Calibrating...", sizeof(myJoyStickData.cmd) - 1);
  myJoyStickData.cmd[sizeof(myJoyStickData.cmd) - 1] = '\0';
  myJoyStickData.js_counter = 0;
  myJoyStickData.sync_counter = 0;
  myJoyStickData.button = 1;
  updateOLED(myJoyStickData, myRobotCarData);
  delay(1000);
  strncpy(myJoyStickData.cmd, "STOP", sizeof(myJoyStickData.cmd) - 1);
  myJoyStickData.cmd[sizeof(myJoyStickData.cmd) - 1] = '\0';
}

void loop() {
  if (ENABLE_CALIBRATION) {
    displayRawXYforCalibration();
  } else {
    loopJoyStickControl(myJoyStickData, myRobotCarData);
  }
  delay(10);
}