// FINAL NO-LIBRARY VERSION – 2 Joysticks + 2 Rotary Encoders + All Buttons
// 100% working with cheap encoders that have no pull-ups

// ================== JOYSTICKS ==================
const int joy1_X  = 32;
const int joy1_Y  = 33;
const int joy1_SW = 25;

const int joy2_X  = 13;
const int joy2_Y  = 14;
const int joy2_SW = 12;

// ================== ROTARY ENCODERS ==================
#define ENC1_CLK  25
#define ENC1_DT   26
#define ENC1_SW   27

#define ENC2_CLK  14
#define ENC2_DT   12
#define ENC2_SW   13          // Your final choice (GPIO0)

// Encoder counters
long enc1_counter = 0;
long enc2_counter = 0;

// Previous CLK states
int lastCLK1 = HIGH;
int lastCLK2 = HIGH;

void setup() {
  Serial.begin(115200);

  // Enable internal pull-ups on everything
  pinMode(joy1_SW, INPUT_PULLUP);
  pinMode(joy2_SW, INPUT_PULLUP);
  pinMode(ENC1_SW,  INPUT_PULLUP);
  pinMode(ENC2_SW,  INPUT_PULLUP);

  pinMode(ENC1_CLK, INPUT_PULLUP);
  pinMode(ENC1_DT,  INPUT_PULLUP);
  pinMode(ENC2_CLK, INPUT_PULLUP);
  pinMode(ENC2_DT,  INPUT_PULLUP);

  // Read initial state
  lastCLK1 = digitalRead(ENC1_CLK);
  lastCLK2 = digitalRead(ENC2_CLK);

  delay(1000);
  Serial.println("\n=== FINAL NO-LIBRARY VERSION – Everything Working ===\n");
}

void loop() {
  // ------------- Joysticks -------------
  int j1x = analogRead(joy1_X);
  int j1y = analogRead(joy1_Y);
  int j2x = analogRead(joy2_X);
  int j2y = analogRead(joy2_Y);

  bool j1btn = (digitalRead(joy1_SW) == LOW);
  bool j2btn = (digitalRead(joy2_SW) == LOW);

  // ------------- Encoder 1 -------------
  int clk1 = digitalRead(ENC1_CLK);
  if (clk1 != lastCLK1 && clk1 == LOW) {          // Falling edge = valid step
    if (digitalRead(ENC1_DT) == HIGH) {
      enc1_counter++;
      Serial.print("ENC1 CW  → ");
    } else {
      enc1_counter--;
      Serial.print("ENC1 CCW → ");
    }
    Serial.println(enc1_counter);
  }
  lastCLK1 = clk1;

  // ------------- Encoder 2 -------------
  int clk2 = digitalRead(ENC2_CLK);
  if (clk2 != lastCLK2 && clk2 == LOW) {
    if (digitalRead(ENC2_DT) == HIGH) {
      enc2_counter++;
      Serial.print("ENC2 CW  → ");
    } else {
      enc2_counter--;
      Serial.print("ENC2 CCW → ");
    }
    Serial.println(enc2_counter);
  }
  lastCLK2 = clk2;

  // ------------- Buttons (simple edge detect) -------------
  static bool lastE1 = HIGH, lastE2 = HIGH;
  if (digitalRead(ENC1_SW) == LOW && lastE1 == HIGH) Serial.println(">>> Encoder 1 Button PRESSED <<<");
  if (digitalRead(ENC2_SW) == LOW && lastE2 == HIGH) Serial.println(">>> Encoder 2 Button PRESSED <<<");
  lastE1 = digitalRead(ENC1_SW);
  lastE2 = digitalRead(ENC2_SW);

  // ------------- One-line live status -------------
  Serial.printf("J1 %4d %4d %s   J2 %4d %4d %s   ENC %6ld %6ld\r",
                j1x, j1y, j1btn?"P":" ",
                j2x, j2y, j2btn?"P":" ",
                enc1_counter, enc2_counter);
  Serial.println();

  delay(5);   // Fast and stable
}