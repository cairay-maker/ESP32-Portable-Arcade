// SIMPLE TEST: 2 Joysticks + 5-Button Analog Keyboard only

// Joystick 1 (Right)
const int joy1_X = 39;   // GPIO39
const int joy1_Y = 36;   // GPIO36

// Joystick 2 (Left)
const int joy2_X = 12;   // GPIO12
const int joy2_Y = 13;   // GPIO13

// 5-Button Analog Keyboard
const int keyboardPin = 34;  // GPIO34

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n=== 2 JOYSTICKS + 5-BUTTON KEYBOARD TEST ===\n");
  Serial.println("Move joysticks and press keyboard buttons");
}

void loop() {
  // --- Read Joysticks ---
  int j1x = analogRead(joy1_X);
  int j1y = analogRead(joy1_Y);
  int j2x = analogRead(joy2_X);
  int j2y = analogRead(joy2_Y);

  // --- Read 5-Button Keyboard ---
  int kb = analogRead(keyboardPin);

  String keyName = "RELEASED";

  if      (kb > 4000)              keyName = "LEFT";    // ~4095
  else if (kb > 3200 && kb < 3700) keyName = "UP";       // ~3460
  else if (kb > 2500 && kb < 2900) keyName = "DOWN";     // ~2727
  else if (kb > 1800 && kb < 2150) keyName = "RIGHT";    // ~1970
  else if (kb >  600 && kb < 1000) keyName = "SELECT";  // ~780
  // anything else = RELEASED (0 or noise)

  // Print pressed key (only once per press)
  static String lastKey = "";
  if (keyName != "RELEASED" && keyName != lastKey) {
    Serial.printf(">>> KEY PRESSED: %s (%d)\n", keyName.c_str(), kb);
  }
  lastKey = (keyName != "RELEASED") ? keyName : "";

  // --- One-line live status ---
  Serial.printf("JS1 X:%4d Y:%4d    JS2 X:%4d Y:%4d    KB:%4d %-8s\r",
                j1x, j1y, j2x, j2y, kb, keyName.c_str());
  Serial.println();

  delay(80);
}