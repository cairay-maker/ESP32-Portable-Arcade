//OLED_Control.h

#ifndef OLED_CONTROL_H
#define OLED_CONTROL_H

#include <U8g2lib.h>
#include <Wire.h>
#include "Data_Structures.h"

// --- OLED Configuration ---
const int OLED_SDA = 5; // GPIO 5 for SDA
const int OLED_SCL = 6; // GPIO 6 for SCL
const int OLED_WIDTH = 70;
const int OLED_HEIGHT = 38;
const int OLED_X_OFFSET = 30;
const int OLED_Y_OFFSET = 24;

// --- Function Prototypes ---
void setupOLED();
void updateOLED(const struct_joystick_data& jsData, const struct_robotcar_data& rcData);

#endif