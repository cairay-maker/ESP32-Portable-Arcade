#ifndef JOYSTICK_CONTROL_H
#define JOYSTICK_CONTROL_H

#include <Arduino.h> // For String
#include "Data_Structures.h"

// --- External Timing Variables (defined in main .ino) ---
extern const long SEND_INTERVAL_MS; // Send interval for joystick data
extern const long OLED_UPDATE_INTERVAL_MS; // OLED update interval

// --- Joystick Pin Definitions ---
const int JOYSTICK_X_PIN = 1; // GPIO 1 for X-axis (ADC1)
const int JOYSTICK_Y_PIN = 2; // GPIO 2 for Y-axis (ADC1)
const int POT_PIN = 0;            // GPIO 0 for potentiometer
const int MODE_BTN_PIN = 3;       // GPIO 3 for mode button
const int TACTILE_BTN_PIN = 10;   // GPIO 10 for tactile button (confirm button)

// --- Orientation Configuration ---
const bool SWAP_XY = true;       // Swap X/Y axes
const bool INVERT_X = true;      // Invert X axis
const bool INVERT_Y = true;      // Invert Y axis

// --- Calibration Configuration ---
const bool ENABLE_CALIBRATION = false; // Set to true to enable calibration mode

// --- Joystick Calibration Values ---
const int JOYSTICK_MIN_RAW = 0;
const int JOYSTICK_MAX_RAW = 4095;
const int JOYSTICK_CENTER_RAW_X = 2260; // Need to switch if X Y is swapped
const int JOYSTICK_CENTER_RAW_Y = 2317;
const int MAPPED_MIN = -500;
const int MAPPED_MAX = 500;
const int DEAD_ZONE_THRESHOLD = 10;
const int INNER_ZONE_THRESHOLD = 495;

// --- Button Mode Timing ---
const unsigned long DEBOUNCE_DELAY = 30;      // Debounce time in ms
const unsigned long LONG_PRESS_DURATION = 1000; // Long press duration in ms
const unsigned long CONFIRM_DURATION = 3000; // Confirm button last duration instead of instantaneous
const unsigned long CLICK_WINDOW_MS = 1500; // For multi-click detection

// --- Function Prototypes ---
void setupJoyStickControl();
void loopJoyStickControl(struct_joystick_data& joystickData, struct_robotcar_data& robotCarData);
int mapJoystickValue(int value, int center, int minRaw, int maxRaw, int minMapped, int maxMapped);
float mapPotValue(int value); 
String getMovementCommand(int x, int y);
void displayRawXYforCalibration();

#endif