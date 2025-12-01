#include "JoyStick_Control.h"
#include "ESPNow_Control.h"
#include "OLED_Control.h"

// --- Global Variables ---
// - JoyStick
int joystickX_raw = 0;
int joystickY_raw = 0;
int joystickX_mapped = 0;
int joystickY_mapped = 0;
int pot_raw = 0;
unsigned long lastSendTime = 0;
unsigned long lastOLEDUpdateTime = 0;

// - Potentiometer
float pot_mapped = 0.0;

// - Mode Button
int lastButtonState = LOW; // Last state of mode button (LOW = not pressed)
unsigned long lastDebounceTime = 0; // Last time mode button state changed
unsigned long pressStartTime = 0; // Time when mode button was pressed
bool isLongPress = false; // Flag to track long press

// - Confirm Button
int lastTactileButtonState = HIGH; // Last state of tactile button (HIGH = not pressed)
unsigned long lastTactileDebounceTime = 0; // Last time tactile button state changed
unsigned long confirmStartTime = 0; // Time when confirm button was pressed
bool confirmActive = false; // Flag to track confirm duration
unsigned long clickWindowStartTime = 0; // Time when first click was detected
int clickCount = 0; // Count of consecutive button presses

// --- Map Joystick Values ---
int mapJoystickValue(int value, int center, int minRaw, int maxRaw, int minMapped, int maxMapped) {
  if (value < center) {
    return map(value, minRaw, center, minMapped, 0);
  } else {
    return map(value, center, maxRaw, 0, maxMapped);
  }
}

// --- Map Potentiometer Value ---
float mapPotValue(int value) {
  return map(value, 0, 4095, -100, 100) / 100.0; // Map to -1.0 to 1.0
}

// --- Determine Movement Command ---
String getMovementCommand(int x, int y) {
  float distance = sqrt(sq((float)x) + sq((float)y));
  if (distance <= DEAD_ZONE_THRESHOLD) {
    return "STOP";
  }
  String speed = (distance <= INNER_ZONE_THRESHOLD) ? "Me" : "Hi";
  float normX = (float)x / MAPPED_MAX;
  float normY = (float)y / MAPPED_MAX;
  float angleRad = atan2(normY, normX);
  float angleDeg = angleRad * 180.0 / PI;
  if (angleDeg < 0) angleDeg += 360.0;

  if (angleDeg >= 337.5 || angleDeg < 22.5) return speed + "_RGT";
  else if (angleDeg >= 22.5 && angleDeg < 67.5) return speed + "_F-R";
  else if (angleDeg >= 67.5 && angleDeg < 112.5) return speed + "_FWD";
  else if (angleDeg >= 112.5 && angleDeg < 157.5) return speed + "_F-L";
  else if (angleDeg >= 157.5 && angleDeg < 202.5) return speed + "_LFT";
  else if (angleDeg >= 202.5 && angleDeg < 247.5) return speed + "_B-L";
  else if (angleDeg >= 247.5 && angleDeg < 292.5) return speed + "_BCK";
  else return speed + "_B-R";
}

// --- Setup Joystick Controller ---
void setupJoyStickControl() {
  // Initialize joystick pins
  pinMode(JOYSTICK_X_PIN, INPUT);
  pinMode(JOYSTICK_Y_PIN, INPUT);
  pinMode(MODE_BTN_PIN, INPUT); // Mode button pin, active-high
  pinMode(POT_PIN, INPUT); // Potentiometer pin
  pinMode(TACTILE_BTN_PIN, INPUT_PULLUP); // Tactile button pin, active-low
}

// --- Display Raw X/Y for Calibration ---
void displayRawXYforCalibration() {
  unsigned long startTime = millis();
  while (millis() - startTime < 100000) { // Run for 10 seconds
    joystickX_raw = analogRead(JOYSTICK_X_PIN);
    joystickY_raw = analogRead(JOYSTICK_Y_PIN);
    pot_raw = analogRead(POT_PIN);
    int tactileState = digitalRead(TACTILE_BTN_PIN);
    Serial.printf("X: %d Y: %d Pot: %d Confirm: %d\n", joystickX_raw, joystickY_raw, pot_raw, tactileState);
    delay(100); // Update every 100ms
  }
}

// --- Main Loop ---
void loopJoyStickControl(struct_joystick_data& joystickData, struct_robotcar_data& robotCarData) {
  unsigned long currentTime = millis();

  // Read joystick input
  joystickX_raw = analogRead(JOYSTICK_X_PIN);
  joystickY_raw = analogRead(JOYSTICK_Y_PIN);

  // Apply orientation adjustments
  int x_temp, y_temp;
  if (SWAP_XY) {
    x_temp = joystickY_raw; 
    y_temp = joystickX_raw;
    joystickX_raw = x_temp;
    joystickY_raw = y_temp;
  } 

  // Map adjusted values
  joystickX_mapped = mapJoystickValue(joystickX_raw, JOYSTICK_CENTER_RAW_X, JOYSTICK_MIN_RAW, JOYSTICK_MAX_RAW, MAPPED_MIN, MAPPED_MAX);
  joystickY_mapped = mapJoystickValue(joystickY_raw, JOYSTICK_CENTER_RAW_Y, JOYSTICK_MIN_RAW, JOYSTICK_MAX_RAW, MAPPED_MIN, MAPPED_MAX);

  // Apply inversion
  if (INVERT_X) joystickX_mapped = -joystickX_mapped;
  if (INVERT_Y) joystickY_mapped = -joystickY_mapped;  

  // Read potentiometer
  pot_raw = analogRead(POT_PIN);
  pot_mapped = mapPotValue(pot_raw);

  // Read mode button (active-high)
  int buttonState = digitalRead(MODE_BTN_PIN);
  if (buttonState != lastButtonState && (millis() - lastDebounceTime) > DEBOUNCE_DELAY) {
    lastDebounceTime = millis();
    if (buttonState == HIGH) {
      pressStartTime = millis();
      isLongPress = false;
      Serial.println("Mode button press detected.");
    } else if (buttonState == LOW) {
      unsigned long pressDuration = millis() - pressStartTime;
      Serial.print("Mode button released. Duration: ");
      Serial.print(pressDuration);
      Serial.println(" ms");
      if (pressDuration >= LONG_PRESS_DURATION) {
        joystickData.mode = 0; // Long press: reset to mode 0
        isLongPress = true;
        Serial.println("Long press detected. Mode reset to 0.");
      } else if (!isLongPress && pressStartTime > 0) {
        joystickData.mode = (joystickData.mode + 1) % 5; // Short press: cycle 0-4
        Serial.print("Short press detected. New mode: ");
        Serial.println(joystickData.mode);
      }
    }
    lastButtonState = buttonState;
  }

  // Read confirm button (active-low)
  int tactileButtonState = digitalRead(TACTILE_BTN_PIN);
  if (tactileButtonState != lastTactileButtonState && (millis() - lastTactileDebounceTime) > DEBOUNCE_DELAY) {
    lastTactileDebounceTime = millis();
    if (tactileButtonState == LOW) {
      if (clickCount == 0 || (currentTime - clickWindowStartTime <= CLICK_WINDOW_MS)) {
        if (clickCount == 0) {
          clickWindowStartTime = currentTime;
        }
        clickCount++;
        Serial.print("Confirm button pressed. Click count: ");
        Serial.println(clickCount);
      }
    }
    lastTactileButtonState = tactileButtonState;
  }
  // Set confirm value after click window or update confirm duration
  if (clickCount > 0 && (currentTime - clickWindowStartTime > CLICK_WINDOW_MS) && !confirmActive) {
    joystickData.confirm = (clickCount >= 3) ? 3 : clickCount; // 1 for single, 2 for double, 3 for triple+
    confirmStartTime = currentTime;
    confirmActive = true;
    clickCount = 0;
    Serial.print("Confirm set to: ");
    Serial.println(joystickData.confirm);
  }
  if (confirmActive && (currentTime - confirmStartTime >= CONFIRM_DURATION)) {
    joystickData.confirm = 0;
    confirmActive = false;
    Serial.println("Confirm period ended.");
  }
  
  // Update joystick data
  joystickData.x = joystickX_mapped;
  joystickData.y = joystickY_mapped;
  strncpy(joystickData.cmd, getMovementCommand(joystickX_mapped, joystickY_mapped).c_str(), sizeof(joystickData.cmd) - 1);
  joystickData.cmd[sizeof(joystickData.cmd) - 1] = '\0';
  joystickData.js_counter = (joystickData.js_counter + 1) % 255;
  joystickData.mode = joystickData.mode; 
  joystickData.potValue = pot_mapped;

  // Send data only if interval has passed
  if (currentTime - lastSendTime >= SEND_INTERVAL_MS) {
    // Debug: Log send interval *before* updating lastSendTime
    static unsigned long lastDebugTime = 0;
    if (currentTime - lastDebugTime >= 2000) { // Log every 2s
      Serial.println("");
      Serial.printf("Joystick send interval: %lu ms\n", currentTime - lastSendTime);
      lastDebugTime = currentTime;
    }
    joystickData.delay = currentTime - lastSendTime; // Add time delay
    lastSendTime = currentTime;
    joystickData.sync_counter = (joystickData.sync_counter + 1) % 255;
    sendJoystickData(joystickData);
  }

  // Update OLED display only if interval has passed
  if (currentTime - lastOLEDUpdateTime >= OLED_UPDATE_INTERVAL_MS) {
    updateOLED(joystickData, robotCarData);
    lastOLEDUpdateTime = currentTime;
  }
}