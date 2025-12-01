#include "ESPNow_Control.h"
#include "OLED_Control.h"
#include "JoyStick_Control.h"

// --- Timing Variables ---
const long SEND_INTERVAL_MS = 20; // Send joystick data every 20ms
const long OLED_UPDATE_INTERVAL_MS = 200; // Update OLED every 200ms

struct_joystick_data myJoyStickData;
struct_robotcar_data myRobotCarData;

void setup() {
  Serial.begin(115200);
  setupOLED();
  setupESPNow();
  setupJoyStickControl();
  
  // Initialize RobotCar data
  strncpy(myRobotCarData.status, "N/A", sizeof(myRobotCarData.status) - 1);
  myRobotCarData.status[sizeof(myRobotCarData.status) - 1] = '\0';
  myRobotCarData.speed = 0;
  myRobotCarData.placeholder = 0.0;
  myRobotCarData.rc_counter = 0;
  myRobotCarData.sync_counter = 0;
  
  // Initialize Joystick data
  myJoyStickData.x = 0;
  myJoyStickData.y = 0;
  strncpy(myJoyStickData.cmd, "Calibrating...", sizeof(myJoyStickData.cmd) - 1);
  myJoyStickData.cmd[sizeof(myJoyStickData.cmd) - 1] = '\0';
  myJoyStickData.js_counter = 0;
  myJoyStickData.sync_counter = 0;
  myJoyStickData.mode = 0;
  myJoyStickData.potValue = 0.0;
  myJoyStickData.confirm = 0; 
  myJoyStickData.delay = 0; 
  
  // Initial OLED update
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
}