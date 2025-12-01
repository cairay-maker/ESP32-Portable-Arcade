// ESp32 WROOM 38Pin : ESP32 Dev Modeule 
// COM3


// MAC Address
#include <WiFi.h>
void setup() {
  Serial.begin(115200);
  WiFi.begin();
  WiFi.mode(WIFI_STA); // Or WIFI_AP
  Serial.print("ESP32 MAC Address: ");
  Serial.println(WiFi.macAddress());
}
void loop() {}
//ESP32 MAC Address: 20:E7:C8:67:50:E4

// ESP32 onboard LED blink test
// Works on almost all ESP32-WROOM-32 dev boards (the blue LED is on GPIO2)

#define LED_PIN 2          // Onboard LED is almost always on GPIO2
// If your particular board uses GPIO5 instead (very rare), change it to 5

void setup() {
  pinMode(LED_PIN, OUTPUT);   // Set GPIO2 as output
}

void loop() {
  digitalWrite(LED_PIN, HIGH);   // LED ON  (note: most boards have the LED active-HIGH)
  delay(500);
  digitalWrite(LED_PIN, LOW);    // LED OFF
  delay(500);
}

//Gemini
I have esp32 wroom with 38 pins. I would like to make a remote controller and also a game pad with: 2 joysticks, 1 1.8 TFT LCD, 2 rotary encoder, 3 potentiometers, 2 3-pin toggle swith, 1 rocker on/off switch, and 1 arduino keyboard module with 5 button (3 pins). Please recommend pin assignments

Recommended Pin Assignments for ESP32-WROOM-32 (38-pin DevKit)
Your 38-pin ESP32 has plenty of GPIOs, but we need to avoid:

GPIOs 6-11 (connected to internal flash, do not use)
Strapping pins that can cause boot issues (GPIO0, GPIO2, GPIO12, GPIO15 - avoid or use carefully with pull-ups/downs)
Input-only pins for outputs (GPIO34-39 are input-only, fine for analog but no pull-ups)
We'll use hardware VSPI for the 1.8" TFT (ST7735 driver - very common for these displays) because it's fast and reliable.
All other inputs use safe, interrupt-capable GPIOs with internal pull-ups where needed.

Component	Pins Needed	Recommended ESP32 GPIOs	Notes / Reasons
  Pot1 36
  Pot2 39
  Pot3 34
  
  Joystick1 - X 32  Y 35 

  Encoder 1: CLK →25, DT → 26, SW → 27 
  
  Joystick 2 - X 13  Y 19 SW 12	

  
  Encoder 2: CLK →15, DT → O4, SW → 00 

  keyboardPin = 25



  IMU SCL = 22
  IMU SDA = 21
  IMU INT1 = 

  TFT_SCLK 18
  TFT_MOSI 23
  TFT_RST  16
  TFT_DC   17 
  TFT_CS   5

  

// ESP32 Joystick 1 Test
// GPIO32 = X axis
// GPIO33 = Y axis  
// GPIO25 = Button (SW)

const int joyX = 13; //32;
const int joyY = 14; //33;
const int joyButton = 27; //25;

void setup() {
  Serial.begin(115200);
  pinMode(joyButton, INPUT_PULLUP);   // Most modules have no internal pull-up on SW
  delay(1000);
  Serial.println("Joystick 1 Test Started");
  Serial.println("Move the stick and press the button - watch values!");
}

void loop() {
  int xValue = analogRead(joyX);      // 0 - 4095
  int yValue = analogRead(joyY);      // 0 - 4095
  int buttonState = digitalRead(joyButton);  // LOW when pressed (if wired correctly)

  // Print every 100 ms (nice and readable)
  Serial.printf("X: %4d   Y: %4d   Button: %s   \r", 
                xValue, yValue, 
                (buttonState == LOW) ? "PRESSED" : "released");
  Serial.println();

  delay(100);
}

// Bare-metal rotary encoder test — NO LIBRARY
// Encoder 1: CLK = 26, DT = 27, SW = 19
// Encoder 2: CLK = 15, DT = 4,  SW = 0

#define ENC1_CLK  26
#define ENC1_DT   27
#define ENC1_SW   19

#define ENC2_CLK  15
#define ENC2_DT   4
#define ENC2_SW   0

long enc1_counter = 0;
long enc2_counter = 0;

int lastCLK1 = HIGH;
int lastCLK2 = HIGH;

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n=== Bare-metal Encoder Test ===\n");

  // *** THIS IS THE KEY — PULLUPS + pins as input ***
  pinMode(ENC1_CLK, INPUT_PULLUP);
  pinMode(ENC1_DT,  INPUT_PULLUP);
  pinMode(ENC1_SW,  INPUT_PULLUP);

  pinMode(ENC2_CLK, INPUT_PULLUP);
  pinMode(ENC2_DT,  INPUT_PULLUP);
  pinMode(ENC2_SW,  INPUT_PULLUP);

  lastCLK1 = digitalRead(ENC1_CLK);
  lastCLK2 = digitalRead(ENC2_CLK);
}

void loop() {
  // ============= ENCODER 1 =============
  int clk1 = digitalRead(ENC1_CLK);
  if (clk1 != lastCLK1) {                // CLK changed
    if (clk1 == LOW) {                   // Falling edge → valid step
      if (digitalRead(ENC1_DT) == LOW) {
        enc1_counter++;
        Serial.print("ENC1 CW  → ");
      } else {
        enc1_counter--;
        Serial.print("ENC1 CCW → ");
      }
      Serial.println(enc1_counter);
    }
  }
  lastCLK1 = clk1;

  // ============= ENCODER 2 =============
  int clk2 = digitalRead(ENC2_CLK);
  if (clk2 != lastCLK2) {
    if (clk2 == LOW) {
      if (digitalRead(ENC2_DT) == LOW) {
        enc2_counter++;
        Serial.print("ENC2 CW  → ");
      } else {
        enc2_counter--;
        Serial.print("ENC2 CCW → ");
      }
      Serial.println(enc2_counter);
    }
  }
  lastCLK2 = clk2;

  // ============= BUTTONS (simple) =============
  static bool lastSW1 = HIGH;
  static bool lastSW2 = HIGH;
  if (digitalRead(ENC1_SW) == LOW && lastSW1 == HIGH) {
    Serial.println(">>> Encoder 1 BUTTON PRESSED <<<");
  }
  if (digitalRead(ENC2_SW) == LOW && lastSW2 == HIGH) {
    Serial.println(">>> Encoder 2 BUTTON PRESSED <<<");
  }
  lastSW1 = digitalRead(ENC1_SW);
  lastSW2 = digitalRead(ENC2_SW);

  delay(2);   // tiny delay for clean readings
}

// FULL WORKING SKETCH: 2 Joysticks + 2 Encoders (no library) + 5-Button Keyboard on GPIO35

const int joy1_X  = 32;
const int joy1_Y  = 33;
const int joy1_SW = 25;

const int joy2_X  = 13;
const int joy2_Y  = 14;
const int joy2_SW = 12;

// Encoders
#define ENC1_CLK  26
#define ENC1_DT   27
#define ENC1_SW   36

#define ENC2_CLK  15
#define ENC2_DT   4
#define ENC2_SW   0          // GPIO0

// 5-Button Analog Keyboard
const int keyboardPin = 35;   // ← NOW ON GPIO35

long enc1_counter = 0;
long enc2_counter = 0;
int lastCLK1 = HIGH;
int lastCLK2 = HIGH;

void setup() {
  Serial.begin(115200);

  // Pull-ups for all digital inputs
  pinMode(joy1_SW, INPUT_PULLUP);
  pinMode(joy2_SW, INPUT_PULLUP);
  pinMode(ENC1_SW,  INPUT_PULLUP);
  pinMode(ENC2_SW,  INPUT_PULLUP);
  pinMode(ENC1_CLK, INPUT_PULLUP);
  pinMode(ENC1_DT,  INPUT_PULLUP);
  pinMode(ENC2_CLK, INPUT_PULLUP);
  pinMode(ENC2_DT,  INPUT_PULLUP);

  lastCLK1 = digitalRead(ENC1_CLK);
  lastCLK2 = digitalRead(ENC2_CLK);

  delay(1000);
  Serial.println("\n=== All Inputs + 5-Button Keyboard on GPIO35 ===\n");
}

void loop() {
  // --- Joysticks ---
  int j1x = analogRead(joy1_X);
  int j1y = analogRead(joy1_Y);
  int j2x = analogRead(joy2_X);
  int j2y = analogRead(joy2_Y);
  bool j1btn = digitalRead(joy1_SW) == LOW;
  bool j2btn = digitalRead(joy2_SW) == LOW;

  // --- Encoders (no library) ---
  int clk1 = digitalRead(ENC1_CLK);
  if (clk1 != lastCLK1 && clk1 == LOW) {
    enc1_counter += digitalRead(ENC1_DT) == LOW ? 1 : -1;
  }
  lastCLK1 = clk1;

  int clk2 = digitalRead(ENC2_CLK);
  if (clk2 != lastCLK2 && clk2 == LOW) {
    enc2_counter += digitalRead(ENC2_DT) == LOW ? 1 : -1;
  }
  lastCLK2 = clk2;

  // --- Encoder buttons ---
  static bool lastE1 = HIGH, lastE2 = HIGH;
  if (digitalRead(ENC1_SW) == LOW && lastE1 == HIGH) Serial.println(">>> ENC1 BUTTON <<<");
  if (digitalRead(ENC2_SW) == LOW && lastE2 == HIGH) Serial.println(">>> ENC2 BUTTON <<<");
  lastE1 = digitalRead(ENC1_SW);
  lastE2 = digitalRead(ENC2_SW);

  // --- 5-Button Keyboard on GPIO35 ---
  int kb = analogRead(keyboardPin);

  // Detect which button (adjust these thresholds once if needed)
  String keyName = "RELEASED";

  if (kb < 100)     keyName = "LEFT";      // your "NONE" button is actually RIGHT
  else if (kb < 600)   keyName = "UP";          // your "RIGHT" button
  else if (kb < 1400)  keyName = "DOWN";        // your "UP" button
  else if (kb < 2200)  keyName = "RIGHT";        // your "DOWN" button (common, etc.)
  else if (kb < 3500)  keyName = "SELECT";      // your "LEFT" button if it has one, or whatever the 5th is

  if (keyName != "NONE" && keyName != "RELEASED")
    Serial.printf(">>> KEYBOARD BUTTON: %s (%d)\n", keyName.c_str(), kb);
    Serial.println();

  // --- One-line status ---
  Serial.printf("J1 %4d%4d%s J2 %4d%4d%s ENC %5ld%5ld KB %4d %-8s\r",
                j1x, j1y, j1btn?"P":" ", j2x, j2y, j2btn?"P":" ",
                enc1_counter, enc2_counter, kb, keyName.c_str());
  Serial.println();

  delay(80);
}

//I2C
#include <Wire.h>

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);   // SDA=21, SCL=22
  Serial.println("\nI2C scanner running...");
}

void loop() {
  byte error, address;
  int nDevices = 0;
  for (address = 1; address < 127; address++ ) {
    Wire.beginTransmission(address);
    error = Wire.endTransmission();
    if (error == 0) {
      Serial.print("I2C device found at 0x");
      if (address < 16) Serial.print("0");
      Serial.println(address, HEX);
      nDevices++;
    }
  }
  if (nDevices == 0) Serial.println("No I2C devices found – check wiring/power!");
  else Serial.println("Scan complete");
  delay(3000);
}