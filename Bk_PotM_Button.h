// Pin definitions
const int potPin = 0;  // Potentiometer connected to pin 0 (ADC1_0)
const int buttonPin = 3;  // Button connected to pin 3

// Button state variables
int mode = 0;  // Current mode (0 to 3)
int lastButtonState = LOW;  // Last state of the button (LOW = not pressed)
unsigned long lastDebounceTime = 0;  // Last time the button state changed
unsigned long pressStartTime = 0;  // Time when button was pressed
const unsigned long debounceDelay = 30;  // Debounce time in ms
const unsigned long longPressDuration = 1000;  // Long press duration in ms
bool isLongPress = false;  // Flag to track long press

void setup() {
  // Initialize serial for debugging
  Serial.begin(115200);

  // Configure pins
  pinMode(buttonPin, INPUT);  // No pull-up/pull-down, relying on button module
  // Note: If button doesn't have built-in pull-down, add external 10kΩ resistor from pin 3 to GND

  // Initial pin state check
  Serial.println("Setup complete. Initial button state:");
  Serial.print("Pin 3 (Raw digitalRead): ");
  Serial.println(digitalRead(buttonPin) == LOW ? "LOW (not pressed)" : "HIGH (pressed)");
}

void loop() {
  // Read potentiometer (0 to 4095 for ESP32 ADC)
  int potValue = analogRead(potPin);
  // Map to -1.0 to 1.0
  float mappedValue = map(potValue, 0, 4095, -100, 100) / 100.0;

  // Read button state
  int buttonState = digitalRead(buttonPin);

  // Debug: Print raw button state changes
  static int lastPrintedState = -1;
  if (buttonState != lastPrintedState) {
    Serial.print("Raw button state (pin 3): ");
    Serial.println(buttonState == LOW ? "LOW (not pressed)" : "HIGH (pressed)");
    lastPrintedState = buttonState;
  }

  // Button logic with debouncing
  if (buttonState != lastButtonState && (millis() - lastDebounceTime) > debounceDelay) {
    Serial.print("Debounced state change. New state: ");
    Serial.print(buttonState == LOW ? "LOW" : "HIGH");
    Serial.print(" | Time: ");
    Serial.println(millis());
    lastDebounceTime = millis();

    // Button pressed (HIGH for active-high button)
    if (buttonState == HIGH) {
      pressStartTime = millis();
      isLongPress = false;
      Serial.println("Button press detected (debounced).");
    }
    // Button released (LOW)
    else if (buttonState == LOW) {
      unsigned long pressDuration = millis() - pressStartTime;
      Serial.print("Button released. Press duration: ");
      Serial.print(pressDuration);
      Serial.println(" ms");
      if (pressDuration >= longPressDuration) {
        mode = 0;  // Long press: reset to mode 0
        isLongPress = true;
        Serial.println("Long press detected. Mode reset to 0.");
      } else if (!isLongPress && pressStartTime > 0) {
        mode = (mode + 1) % 4;  // Short press: cycle through modes 0 to 3
        Serial.print("Short press detected. New mode: ");
        Serial.println(mode);
      }
    }
    lastButtonState = buttonState;
  }

  // Print potentiometer and mode periodically
  static unsigned long lastPrintTime = 0;
  if (millis() - lastPrintTime >= 100) {
    Serial.print("Pot Value: ");
    Serial.print(mappedValue, 2);  // Display with 2 decimal places
    Serial.print(" | Mode: ");
    Serial.println(mode);
    lastPrintTime = millis();
  }

  delay(10);  // Small delay for stability
}