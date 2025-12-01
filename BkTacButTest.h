#include <Arduino.h>

const int TACTILE_PIN = 10; // Tactile button on GPIO 10
const unsigned long DEBOUNCE_MS = 30; // Debounce time in ms
bool usePullUp = true; // true = active-low (INPUT_PULLUP), false = active-high (INPUT)

// Variables for debouncing (unique names)
int tactileState = HIGH; // Current button state
int lastTactileState = HIGH; // Previous button state
unsigned long tactileDebounceTime = 0; // Last debounce time

void setup() {
  Serial.begin(115200);
  delay(1000); // Wait for Serial Monitor
  if (usePullUp) {
    pinMode(TACTILE_PIN, INPUT_PULLUP); // Active-low: HIGH when not pressed
    Serial.println("Testing tactile button as ACTIVE-LOW (INPUT_PULLUP)");
    Serial.println("Expect: Pressed = LOW (0), Not Pressed = HIGH (1)");
  } else {
    pinMode(TACTILE_PIN, INPUT); // Active-high: Assumes external pull-down
    Serial.println("Testing tactile button as ACTIVE-HIGH (INPUT)");
    Serial.println("Expect: Pressed = HIGH (1), Not Pressed = LOW (0)");
    Serial.println("Note: Ensure 10k pull-down resistor from GPIO 10 to GND");
  }
  Serial.println("Press and release the button to test...");
}

void loop() {
  int currentState = digitalRead(TACTILE_PIN);
  
  // Print raw state for debugging
  static int lastPrintedState = -1;
  if (currentState != lastPrintedState) {
    Serial.print("Raw tactile state (GPIO 10): ");
    Serial.println(currentState == HIGH ? "HIGH (1)" : "LOW (0)");
    lastPrintedState = currentState;
  }

  // Debounce logic
  if (currentState != lastTactileState && (millis() - tactileDebounceTime) > DEBOUNCE_MS) {
    tactileDebounceTime = millis();
    if (usePullUp) {
      // Active-low: LOW means pressed
      if (currentState == LOW) {
        Serial.println("Tactile button PRESSED (active-low)");
      } else {
        Serial.println("Tactile button RELEASED (active-low)");
      }
    } else {
      // Active-high: HIGH means pressed
      if (currentState == HIGH) {
        Serial.println("Tactile button PRESSED (active-high)");
      } else {
        Serial.println("Tactile button RELEASED (active-high)");
      }
    }
    lastTactileState = currentState;
  }

  delay(10); // Small delay for loop stability
}