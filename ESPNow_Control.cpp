//ESPNow_Control.cpp

#include "ESPNow_Control.h"
#include "esp_wifi.h"

// --- MAC Addresses ---
uint8_t JoyStickMacAddress[] = {0x50, 0x78, 0x7D, 0xBA, 0x6C, 0x7C};
uint8_t RobotCarMacAddress[] = {0x68, 0x25, 0xDD, 0xFD, 0xD2, 0x64};

// --- Serial Print Timing Constants ---
const unsigned long ON_DATA_SENT_PRINT_INTERVAL = 2000; // 2 seconds for OnDataSent
const unsigned long ON_DATA_RECV_PRINT_INTERVAL = 2000; // 2 seconds for OnDataRecv
const unsigned long SEND_JOYSTICK_DATA_PRINT_INTERVAL = 2000; // 2 seconds for sendJoystickData

// --- Setup ESP-NOW ---
void setupESPNow() {
  Serial.begin(115200); // Initialize Serial for debugging
  delay(100);

  // Initialize Wi-Fi
  WiFi.mode(WIFI_STA);
  Serial.println("JoyStick: Setting WiFi to Station mode...");
  delay(1000); // Delay for Wi-Fi stability

  // Check MAC address
  int attempts = 0; // Reset attempts
  String mac = WiFi.macAddress();
  while (mac == "00:00:00:00:00:00" && attempts < 20) {
    Serial.println("JoyStick: Waiting for valid MAC Address...");
    delay(500);
    mac = WiFi.macAddress();
    attempts++;
  }
  if (mac == "00:00:00:00:00:00") {
    Serial.println("JoyStick: Failed to get a valid MAC Address. Using hardcoded MAC.");
    mac = "50:78:7D:BA:6C:7C"; // Fallback to known MAC
  }
  Serial.println("JoyStick MAC Address: " + mac);

  // Initialize ESP-NOW
  if (esp_now_init() != ESP_OK) {
    Serial.println("JoyStick: ESP-NOW init failed");
    while (true) { delay(100); }
  }
  Serial.println("JoyStick: ESP-NOW initialized successfully");

  // Register callbacks
  esp_now_register_send_cb(OnDataSent);
  esp_now_register_recv_cb(OnDataRecv); 
  Serial.println("JoyStick: Send and Receive callbacks registered.");

  // Add RobotCar peer
  esp_now_peer_info_t peerInfo = {};
  memcpy(peerInfo.peer_addr, RobotCarMacAddress, 6);
  peerInfo.channel = 0;
  peerInfo.encrypt = false;
  if (!esp_now_is_peer_exist(RobotCarMacAddress)) {
    if (esp_now_add_peer(&peerInfo) != ESP_OK) {
      Serial.println("JoyStick: Failed to add RobotCar peer!");
      while (true) { delay(100); }
    }
    Serial.println("JoyStick: RobotCar peer added successfully.");
  } else {
    Serial.println("JoyStick: RobotCar peer already exists.");
  }
}

// --- Send Joystick Data ---
void sendJoystickData(const struct_joystick_data& data) {
  static unsigned long lastPrintTime = 0;
  unsigned long currentMillis = millis();

  // Send data via ESP-NOW
  esp_err_t result = esp_now_send(RobotCarMacAddress, (uint8_t *)&data, sizeof(struct_joystick_data));

  // Print only every 2 seconds
  if (currentMillis - lastPrintTime >= SEND_JOYSTICK_DATA_PRINT_INTERVAL) {
    Serial.println("");
    Serial.printf("JoyStick - X: %d, Y: %d, Cmd: %s, JS_Counter: %d, Sync_Counter: %d, Mode: %d, PotV: %.2f, Confirm: %d, Delay: %lu %s\n",
                    data.x,
                    data.y,
                    data.cmd,
                    data.js_counter,
                    data.sync_counter,
                    data.mode,
                    data.potValue,
                    data.confirm,
                    data.delay,
                    result == ESP_OK ? "ESPNow packet queued successfully" : "ESPNow Failed to queue: Peer not found");
    lastPrintTime = currentMillis;
  }
}

// --- Callback for Data Sent ---
void OnDataSent(const wifi_tx_info_t *tx_info, esp_now_send_status_t status) {
  static unsigned long lastPrintTime = 0;
  unsigned long currentMillis = millis();
  if (currentMillis - lastPrintTime >= ON_DATA_SENT_PRINT_INTERVAL) {
    char macStr[18];
    Serial.println("");
    snprintf(macStr, sizeof(macStr), "%02X:%02X:%02X:%02X:%02X:%02X",
             tx_info->src_addr[0], tx_info->src_addr[1], tx_info->src_addr[2],
             tx_info->src_addr[3], tx_info->src_addr[4], tx_info->src_addr[5]);
    Serial.print("OnDataSent from : ");
    Serial.print(macStr);
    Serial.println(status == ESP_NOW_SEND_SUCCESS ? " - Sent Successfully" : " - Sent Failed");
    lastPrintTime = currentMillis;
  }
}

// --- Callback for Data Received ---
void OnDataRecv(const esp_now_recv_info_t *recv_info, const uint8_t *incomingData, int len) {
  static unsigned long lastPrintTime = 0;
  unsigned long currentMillis = millis();
  if (len == sizeof(struct_robotcar_data)) {
    memcpy(&myRobotCarData, incomingData, sizeof(myRobotCarData));
    if (currentMillis - lastPrintTime >= ON_DATA_RECV_PRINT_INTERVAL) {
      const uint8_t *mac = recv_info->src_addr;
      char macStr[18];
      Serial.println(""); // start a new line
      snprintf(macStr, sizeof(macStr), "%02X:%02X:%02X:%02X:%02X:%02X",
              mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
      Serial.print("OnDataRecv from : ");
      Serial.print(macStr);
      Serial.printf("\n\n"); // start a new line
      Serial.printf("RobotCar - Status: %s, Speed: %d, Placeholder: %.2f, RC_Counter: %d, Sync_Counter: %d\n",
                    myRobotCarData.status,
                    myRobotCarData.speed,
                    myRobotCarData.placeholder,
                    myRobotCarData.rc_counter,
                    myRobotCarData.sync_counter);
      lastPrintTime = currentMillis;
    }
  } else {
    Serial.print("JoyStick: Received data length mismatch! Expected: ");
    Serial.print(sizeof(struct_robotcar_data));
    Serial.print(" bytes, Got: ");
    Serial.print(len);
    Serial.println(" bytes.");
  }
}