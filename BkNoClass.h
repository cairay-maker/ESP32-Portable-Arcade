//ESP32_JoyStick.ino

#include <esp_now.h>
#include <WiFi.h>
#include <Arduino.h>
#include <U8g2lib.h>
#include <Wire.h>
#include <ESP32Servo.h>

// --- MAC Addresses ---
// JoyStick ESP32 MAC Address: 50:78:7D:BA:6C:7C (This board's MAC)
// RobotCar ESP32 MAC Address: 68:25:DD:FD:D2:64 (The peer to send to)
uint8_t JoyStickMacAddress[] = {0x50, 0x78, 0x7D, 0xBA, 0x6C, 0x7C};
uint8_t RobotCarMacAddress[] = {0x68, 0x25, 0xDD, 0xFD, 0xD2, 0x64};

// --- Data Structures ---
// Data structure to send FROM JoyStick TO RobotCar 
typedef struct {
  int16_t x;       // Joystick X-axis
  int16_t y;       // Joystick Y-axis
  char cmd[16];     // Joytick Command 
  uint8_t js_counter; // Counter to track messages
} struct_joystick_data; 

// Data structure to receive FROM RobotCar TO Joystick (Feedback)
typedef struct {
  char status[16];    // Status: e.g., "OK", "LOW BATT", "OBSTACLE"  
  int16_t speed;      // Speed
  float placeholder;  // Other info
  uint8_t rc_counter; // Simple counter to track messages
} struct_robotcar_data;

// Create instances of the data structures
struct_joystick_data myJoyStickData;
struct_robotcar_data myRobotCarData;

// --- ESP-NOW Callbacks ---
// Callback for data sent (Joystick sending to RobotCar)
void OnDataSent(const uint8_t *mac_addr, esp_now_send_status_t status) {
  char macStr[18];
  snprintf(macStr, sizeof(macStr), "%02X:%02X:%02X:%02X:%02X:%02X",
           mac_addr[0], mac_addr[1], mac_addr[2], mac_addr[3], mac_addr[4], mac_addr[5]);
  Serial.print("Joystick data sent to: ");
  Serial.print(macStr);
  Serial.println(status == ESP_NOW_SEND_SUCCESS ? " - Delivery Success" : " - Delivery Fail");
}

// Callback for data received (Joystick receiving from RobotCar)
// This function's signature must match esp_now_recv_cb_t
void OnDataRecv(const esp_now_recv_info * recv_info, const uint8_t *incomingData, int len) {
  // Ensure the received data length matches our expected struct size
  if (len == sizeof(struct_robotcar_data)) {
    memcpy(&myRobotCarData, incomingData, sizeof(myRobotCarData));
    
    // Extract sender's MAC address (RobotCar's MAC)
    const uint8_t *mac = recv_info->des_addr; // Use des_addr as per your compiler's suggestion

    char macStr[18]; // Buffer for MAC address string
    snprintf(macStr, sizeof(macStr), "%02X:%02X:%02X:%02X:%02X:%02X",
             mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);

    Serial.print("Joystick received from RobotCar (");
    Serial.print(macStr);
    Serial.print(") - Status: ");
    Serial.print(myRobotCarData.status);
    Serial.print(", Speed: ");
    Serial.print(myRobotCarData.speed);
    Serial.print(", Placeholder: ");
    Serial.print(myRobotCarData.placeholder, 2); // Print with 2 decimal places
    Serial.print(", RC_Counter: ");
    Serial.println(myRobotCarData.rc_counter);
  } else {
    Serial.print("Joystick: Received data length mismatch for robotcar data! Expected: ");
    Serial.print(sizeof(struct_robotcar_data));
    Serial.print(" bytes, Got: ");
    Serial.print(len);
    Serial.println(" bytes.");
  }
}

// --- OLED Setup (using the working constructor and pins) ---
// Your specific board uses GPIO 6 for SCL and GPIO 5 for SDA.
U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE, 6, 5);
int width = 70;
int height = 38;
int xOffset = 30; // Calibrated for the frame
int yOffset = 24; // Calibrated for the frame

// --- Joystick Pin Definitions (RECOMMENDED PINS) ---
const int JOYSTICK_X_PIN = 3; // ESP32 GPIO 3 for X-axis analog input (ADC1) // Actual connection X=4 Y=3 to make the orientation desired 
const int JOYSTICK_Y_PIN = 4; // ESP32 GPIO 4 for Y-axis analog input (ADC1) // Actual connection X=4 Y=3 to make the orientation desired 
//const int JOYSTICK_BTN_PIN = 1; // ESP32 GPIO 2 for Joystick button (Digital GPIO, no conflict with OLED/ADC)

// --- Joystick Calibration Values ---
// These are typical raw ADC values for ESP32's 12-bit ADC (0-4095).
// You might need to adjust these based on your specific joystick module.
const int JOYSTICK_MIN_RAW = 0;
const int JOYSTICK_MAX_RAW = 4095;
const int JOYSTICK_CENTER_RAW_X = 2335; // Approximate center for X
const int JOYSTICK_CENTER_RAW_Y = 2281; // Approximate center for Y

// --- Mapped Joystick Output Range ---
// We'll map the raw 0-4095 ADC values to a more intuitive range like -500 to 500.
const int MAPPED_MIN = -500;
const int MAPPED_MAX = 500;

// --- Joystick Control Zones (relative to MAPPED_MIN/MAX) ---
// These define the thresholds for different movement speeds/types.
const int DEAD_ZONE_THRESHOLD = 100; // Joystick values within this range from center are ignored
const int INNER_ZONE_THRESHOLD = 450; // Values within this for medium speed
// Outer zone is beyond INNER_ZONE_THRESHOLD up to MAPPED_MAX

// --- Variables to store joystick readings ---
int joystickX_raw = 0;
int joystickY_raw = 0;
int joystickX_mapped = 0;
int joystickY_mapped = 0;
bool joystickBtnState = false; // Stores current button state
bool lastJoystickBtnState = false; // Stores previous button state for change detection

// --- Function to map raw joystick values to a custom range ---
int mapJoystickValue(int value, int center, int minRaw, int maxRaw, int minMapped, int maxMapped) {
    if (value < center) {
        return map(value, minRaw, center, minMapped, 0);
    } else {
        return map(value, center, maxRaw, 0, maxMapped);
    }
}

// --- Function to determine movement command ---
String getMovementCommand(int x, int y) {
    float distance = sqrt(sq((float)x) + sq((float)y));

    // 1. Dead Zone Check
    if (distance <= DEAD_ZONE_THRESHOLD) {
        return "STOP";
    }

    // 2. Determine Speed Zone (Medium vs. High)
    String speed = "";
    if (distance <= INNER_ZONE_THRESHOLD) {
        speed = "MED"; // Abbreviated for OLED
    } else {
        speed = "HIGH";
    }

    // 3. Determine Direction/Maneuver
    String direction = "";
    
    float normX = (float)x / MAPPED_MAX;
    float normY = (float)y / MAPPED_MAX;

    float angleRad = atan2(normY, normX);
    float angleDeg = angleRad * 180.0 / PI;
    if (angleDeg < 0) angleDeg += 360.0;

    // Define sectors for 8-directional movement (abbreviated for OLED)
    if (angleDeg >= 337.5 || angleDeg < 22.5) {
        direction = "RIGHT";
    } else if (angleDeg >= 22.5 && angleDeg < 67.5) {
        direction = "F-R"; // Forward-Right
    } else if (angleDeg >= 67.5 && angleDeg < 112.5) {
        direction = "FWD"; // Forward
    } else if (angleDeg >= 112.5 && angleDeg < 157.5) {
        direction = "F-L"; // Forward-Left
    } else if (angleDeg >= 157.5 && angleDeg < 202.5) {
        direction = "LEFT";
    } else if (angleDeg >= 202.5 && angleDeg < 247.5) {
        direction = "B-L"; // Back-Left
    } else if (angleDeg >= 247.5 && angleDeg < 292.5) {
        direction = "BACK"; // Backward
    } else if (angleDeg >= 292.5 && angleDeg < 337.5) {
        direction = "B-R"; // Back-Right
    }

    // For simplicity, combine speed and direction with an underscore.
    // You might want to define specific Mecanum commands based on your robot's needs.
    if (direction == "STOP") return "STOP";
    return speed + "_" + direction;
}


// Helper function to update the OLED display
void updateOLEDDisplay(int x, int y, String command, const struct_robotcar_data& rcData) {
    u8g2.clearBuffer(); // Clear the internal memory
    u8g2.drawFrame(xOffset, yOffset, width, height); // Draw a frame

    // Set font for primary info
    //u8g2.setFont(u8g2_font_ncenR10_tr); // A good size for main values
    u8g2.setFont(u8g2_font_ncenR08_tr); // A good size for main values

    // Line 1: X and Y values
    u8g2.setCursor(xOffset + 1, yOffset + 12);
    u8g2.printf("X:%4d Y:%4d", x, y);

    // Line 2: Command string itself 
    u8g2.setCursor(xOffset + 1, yOffset + 23); 
    u8g2.print(command);

    // Line 3: RobotCar Status 
    u8g2.setCursor(xOffset + 1, yOffset + 34); 
    u8g2.print(rcData.status);
    u8g2.sendBuffer(); // Transfer internal memory to the display
}

// --- Global Variables for Timing ---
unsigned long lastSendTime = 0;
const long SEND_INTERVAL_MS = 1500;  // Send feedback every 1.5 seconds

void setup() {
  Serial.begin(115200);
  
  // Initialize Wi-Fi in Station mode
  Serial.println("Joystick: Calling WiFi.begin()...");
  WiFi.begin(); // No arguments means it won't try to connect to a specific AP
  delay(100); // Give a small delay for Wi-Fi to start up

  WiFi.mode(WIFI_STA);
  Serial.println("JoyStick: Setting WiFi to Station mode...");

  // --- Robust MAC Address and Wi-Fi Initialization Check ---
  int attempts = 0;
  while (WiFi.macAddress() == "00:00:00:00:00:00" && attempts < 10) {
    Serial.println("JoyStick: Waiting for valid MAC Address...");
    delay(500); 
    attempts++;
  }

  if (WiFi.macAddress() == "00:00:00:00:00:00") {
    Serial.println("JoyStick: Failed to get a valid MAC Address. Restarting...");
    ESP.restart(); 
  }

  Serial.println("JoyStick MAC Address: " + WiFi.macAddress());

  // Initialize ESP-NOW
  if (esp_now_init() != ESP_OK) {
    Serial.println("Joystick: ESP-NOW init failed");
    while(true) { delay(100); } // Halt on failure
  } else {
    Serial.println("Joystick: ESP-NOW initialized successfully");
  }

  // Register send and receive callbacks
  esp_now_register_send_cb(OnDataSent);
  esp_now_register_recv_cb(OnDataRecv); // Register the receive callback
  Serial.println("Joystick: Send and Receive callbacks registered.");

  // Add RobotCar as a peer for both sending and receiving
  esp_now_peer_info_t peerInfo;
  memcpy(peerInfo.peer_addr, RobotCarMacAddress, 6);
  peerInfo.channel = 0; // Use default channel
  peerInfo.encrypt = false; // Must match RobotCar's encryption setting
  
  // Check if peer is already added (e.g., from a previous run without full reset)
  // This helps prevent "Failed to add peer" error if already present.
  if (!esp_now_is_peer_exist(RobotCarMacAddress)) {
    if (esp_now_add_peer(&peerInfo) != ESP_OK) {
      Serial.println("Joystick: Failed to add RobotCar peer!");
      while(true) { delay(100); } // Halt on failure
    } else {
      Serial.println("Joystick: RobotCar peer added successfully.");
    }
  } else {
    Serial.println("Joystick: RobotCar peer already exists.");
  }

  // --- OLED Setup ---
  Wire.begin(5, 6); // Initialize I2C with SDA on GPIO 5, SCL on GPIO 6
  u8g2.begin();
  u8g2.setContrast(255);
  u8g2.setBusClock(400000); // Fast I2C clock

  // Initial OLED message
  // Initialize myRobotCarData with default values for initial display
  strncpy(myRobotCarData.status, "N/A", sizeof(myRobotCarData.status) - 1);
  myRobotCarData.status[sizeof(myRobotCarData.status)-1] = '\0';
  myRobotCarData.speed = 0;
  myRobotCarData.placeholder = 0.0;
  myRobotCarData.rc_counter = 0;
  updateOLEDDisplay(0, 0, "Calibrating...", myRobotCarData);
  delay(1000);

    // --- Joystick Pin Setup ---
    pinMode(JOYSTICK_X_PIN, INPUT);
    pinMode(JOYSTICK_Y_PIN, INPUT);
    //pinMode(JOYSTICK_BTN_PIN, INPUT_PULLUP); // Joystick button typically pulls LOW when pressed

}

void loop() {
  unsigned long currentTime = millis();

  // --- Read Joystick Input ---
  joystickX_raw = analogRead(JOYSTICK_X_PIN);
  joystickY_raw = analogRead(JOYSTICK_Y_PIN);

  // Map raw values to the custom range (-500 to 500)
  joystickX_mapped = mapJoystickValue(joystickX_raw, JOYSTICK_CENTER_RAW_X, JOYSTICK_MIN_RAW, JOYSTICK_MAX_RAW, MAPPED_MIN, MAPPED_MAX);
  joystickY_mapped = mapJoystickValue(joystickY_raw, JOYSTICK_CENTER_RAW_Y, JOYSTICK_MIN_RAW, JOYSTICK_MAX_RAW, MAPPED_MIN, MAPPED_MAX);

  // Determine the movement command
  String currentCommandString = getMovementCommand(joystickX_mapped, joystickY_mapped);

  // --- Send Joystick Data to RobotCar periodically ---
  if (currentTime - lastSendTime >= SEND_INTERVAL_MS) {
    lastSendTime = currentTime;

    // --- Send Simulated Joystick Data to RobotCar ---
    //myJoyStickData.x = random(-500, 500); // Random X value
    //myJoyStickData.y = random(-500, 500); // Random Y value
    //strncpy(myJoyStickData.cmd, "JoyStickCmd", sizeof(myJoyStickData.cmd) - 1);
    //myJoyStickData.cmd[sizeof(myJoyStickData.cmd) - 1] = '\0'; // Explicitly ensure null termination
    
    myJoyStickData.x = joystickX_mapped;
    myJoyStickData.y = joystickY_mapped;
    strncpy(myJoyStickData.cmd, currentCommandString.c_str(), sizeof(myJoyStickData.cmd) - 1);
    myJoyStickData.cmd[sizeof(myJoyStickData.cmd) - 1] = '\0'; // Ensure null termination 
    myJoyStickData.js_counter = (myJoyStickData.js_counter + 1) % 255; // Increment counter

    esp_err_t result = esp_now_send(RobotCarMacAddress, (uint8_t *)&myJoyStickData, sizeof(myJoyStickData));
    
    Serial.print("Joystick sending - X: ");
    Serial.print(myJoyStickData.x);
    Serial.print(", Y: ");
    Serial.print(myJoyStickData.y);
    Serial.print(", Cmd: ");
    Serial.print(myJoyStickData.cmd);
    Serial.print(", JS_Counter: ");
    Serial.println(myJoyStickData.js_counter);

    Serial.println(result == ESP_OK ? "Sent successfully" : "Send failed");
  }

  // --- OLED Display Update ---
  // Pass the latest joystick data, command, button state, and RobotCar feedback
  updateOLEDDisplay(joystickX_mapped, joystickY_mapped, currentCommandString, myRobotCarData);

  delay(10);  // Small delay to prevent busy-waiting and allow other tasks/callbacks to run
}
