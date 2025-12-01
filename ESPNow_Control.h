//ESPNow_Control.h

#ifndef ESPNOW_CONTROL_H
#define ESPNOW_CONTROL_H

#include <esp_now.h>
#include <WiFi.h>
#include "Data_Structures.h"

// --- MAC Addresses ---
extern uint8_t JoyStickMacAddress[];
extern uint8_t RobotCarMacAddress[];

// --- Global Data ---
extern struct_robotcar_data myRobotCarData;

// --- Function Prototypes ---
void setupESPNow();
void sendJoystickData(const struct_joystick_data& data);
void OnDataSent(const wifi_tx_info_t *tx_info, esp_now_send_status_t status);
void OnDataRecv(const esp_now_recv_info *recv_info, const uint8_t *incomingData, int len);

#endif