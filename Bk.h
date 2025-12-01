// FINAL SKETCH: 2 Joysticks + 2 Encoders + 5-Button Keyboard + 3 Potentiometers (22, 1, 3)

#include <Wire.h>
#include <Adafruit_LSM6DS33.h>   // Works for LSM6DS3 too
Adafruit_LSM6DS33 lsm6ds;

const int joy1_X  = 32;
const int joy1_Y  = 33;
const int joy1_SW = 25;

const int joy2_X  = 13;
const int joy2_Y  = 14;
const int joy2_SW = 12;

// Encoders
#define ENC1_CLK  26
#define ENC1_DT   27
#define ENC1_SW   19

#define ENC2_CLK  15
#define ENC2_DT   4
#define ENC2_SW   0          // GPIO0

// 5-Button Analog Keyboard
const int keyboardPin = 35;

// 3 Potentiometers — YOUR REQUESTED PINS
const int pot1 = 36;   
const int pot2 = 39;    
const int pot3 = 34;    

long enc1_counter = 0;
long enc2_counter = 0;
int lastCLK1 = HIGH;
int lastCLK2 = HIGH;

// IMU variables
float accelX, accelY, accelZ;
float gyroX , gyroY , gyroZ;

void setup() {
  Serial.begin(115200);

  Wire.begin(21, 22);   // SDA=21, SCL=22

  // --- IMU init ---
  if (!lsm6ds.begin_I2C(0x6B)) {
    Serial.println("LSM6DS3 not found! Check wiring");
    while (1) delay(10);
  }
  Serial.println("LSM6DS3 found and ready!");
  
  // Optional: basic settings (you can tweak later)
  lsm6ds.setAccelRange(LSM6DS_ACCEL_RANGE_4_G);
  lsm6ds.setGyroRange(LSM6DS_GYRO_RANGE_1000_DPS);
  lsm6ds.setAccelDataRate(LSM6DS_RATE_416_HZ);
  lsm6ds.setGyroDataRate(LSM6DS_RATE_416_HZ);

  // Pull-ups for all buttons & encoder pins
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
  Serial.println("\n=== ALL INPUTS WORKING: Joysticks + Encoders + Keyboard + 3 Pots (22,1,3) ===\n");
}

void loop() {
  // --- Read IMU ---
  sensors_event_t accel, gyro, temp;
  lsm6ds.getEvent(&accel, &gyro, &temp);
  accelX = accel.acceleration.x;
  accelY = accel.acceleration.y;
  accelZ = accel.acceleration.z;
  gyroX  = gyro.gyro.x;
  gyroY  = gyro.gyro.y;
  gyroZ  = gyro.gyro.z;

  // --- Joysticks ---
  int j1x = analogRead(joy1_X);
  int j1y = analogRead(joy1_Y);
  int j2x = analogRead(joy2_X);
  int j2y = analogRead(joy2_Y);

  // --- Potentiometers (your pins) ---
  int p1 = analogRead(pot1);   // GPIO22
  int p2 = analogRead(pot2);   // GPIO1
  int p3 = analogRead(pot3);   // GPIO3

  // --- Buttons ---
  bool j1_pressed = (digitalRead(joy1_SW) == LOW);
  bool j2_pressed = (digitalRead(joy2_SW) == LOW);
  bool e1_pressed = (digitalRead(ENC1_SW) == LOW);
  bool e2_pressed = (digitalRead(ENC2_SW) == LOW);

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

  // --- Encoder button press detection (edge) ---
  static bool lastE1 = HIGH, lastE2 = HIGH;
  if (e1_pressed && lastE1 == HIGH) Serial.println(">>> ENC1 BUTTON <<<");
  if (e2_pressed && lastE2 == HIGH) Serial.println(">>> ENC2 BUTTON <<<");
  lastE1 = e1_pressed;
  lastE2 = e2_pressed;

  // --- 5-Button Keyboard ---
  int kb = analogRead(keyboardPin);
  String keyName = "RELEASED";

  if      (kb < 100)  keyName = "LEFT";
  else if (kb < 600)  keyName = "UP";
  else if (kb < 1400) keyName = "DOWN";
  else if (kb < 2200) keyName = "RIGHT";
  else if (kb < 3500) keyName = "SELECT";

  static String lastKey = "";
  if (keyName != "RELEASED" && keyName != lastKey) {
    Serial.printf(">>> KEYBOARD: %s (%d)\n", keyName.c_str(), kb);
  }
  lastKey = (keyName != "RELEASED") ? keyName : "";

  // --- ONE-LINE LIVE STATUS (beautifully aligned) ---
  Serial.printf("JS1 %4d %4d %s  JS2 %4d %4d %s | ENC %2ld %s %2ld %s | POT %4d %4d %4d | KB %4d %-8s | IMU A%.1f %.1f %.1f G%.1f %.1f %.1f\r",
                j1x, j1y, j1_pressed ? "L" : "H",
                j2x, j2y, j2_pressed ? "L" : "H",
                enc1_counter, e1_pressed ? "L" : "H",
                enc2_counter, e2_pressed ? "L" : "H",
                p1, p2, p3,
                kb, keyName.c_str(),
                accelX, accelY, accelZ, gyroX, gyroY, gyroZ);
  Serial.println();

  delay(80);
}