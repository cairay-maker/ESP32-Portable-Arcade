//Data_Structures.h

#ifndef DATA_STRUCTURES_H
#define DATA_STRUCTURES_H

#include <cstdint> // For int16_t and uint8_t

// Data structure to send FROM JoyStick TO RobotCar
typedef struct {
  int16_t x;          // Joystick X-axis
  int16_t y;          // Joystick Y-axis
  char cmd[16];       // Joystick Command
  uint8_t js_counter; // Internal Joystick counter
  uint8_t sync_counter; // Synchronization counter
  uint8_t mode;       // Button mode (0 to 3)
  float potValue;     // Potentiometer value (-1.0 to 1.0)
  uint8_t confirm;    // Confirm button state (0=not pressed, 1=pressed) 
  unsigned long delay; // Added for latency debugging
} struct_joystick_data;

// Data structure to receive FROM RobotCar TO Joystick (Feedback)
typedef struct {
  char status[16];    // Status: e.g., "OK", "LOW BATT"
  int16_t speed;      // Speed
  float placeholder;  // Other info
  uint8_t rc_counter; // Internal RobotCar counter
  uint8_t sync_counter; // Synchronization counter
  int flSpeed;      // Front-left motor speed (PWM 0-255)
  int frSpeed;      // Front-right motor speed (PWM 0-255)
  int blSpeed;      // Back-left motor speed (PWM 0-255)
  int brSpeed;      // Back-right motor speed (PWM 0-255)
} struct_robotcar_data;

#endif