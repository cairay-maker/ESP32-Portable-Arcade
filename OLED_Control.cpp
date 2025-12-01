//OLED_Control.cpp

#include "OLED_Control.h"

// --- OLED Instance ---
U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE, OLED_SCL, OLED_SDA);

// --- Setup OLED ---
void setupOLED() {
  Wire.begin(OLED_SDA, OLED_SCL);
  u8g2.begin();
  u8g2.setContrast(255);
  u8g2.setBusClock(400000);
}

// --- Update OLED Display ---
void updateOLED(const struct_joystick_data& jsData, const struct_robotcar_data& rcData) {
  u8g2.clearBuffer();
  u8g2.drawFrame(OLED_X_OFFSET, OLED_Y_OFFSET, OLED_WIDTH, OLED_HEIGHT);
  
  //u8g2.setFont(u8g2_font_ncenR08_tr); //font for 8 pixels
  u8g2.setFont(u8g2_font_6x10_tr); // Changed to 6-pixel font
  int charHeight = 9; // Manually calibrated
  int lineNum = 1;

  u8g2.setCursor(OLED_X_OFFSET + 1, OLED_Y_OFFSET + (lineNum++ * charHeight) );
  u8g2.printf("X%4d Y%4d", jsData.x, jsData.y);

  u8g2.setCursor(OLED_X_OFFSET + 1, OLED_Y_OFFSET + (lineNum++ * charHeight));
  u8g2.printf("Y:%1d %s", jsData.confirm, jsData.cmd);

  u8g2.setCursor(OLED_X_OFFSET + 1, OLED_Y_OFFSET + (lineNum++ * charHeight));
  u8g2.printf("JC%3u SC%3u", jsData.js_counter, jsData.sync_counter);

  u8g2.setCursor(OLED_X_OFFSET + 1, OLED_Y_OFFSET + (lineNum++ * charHeight));
  u8g2.printf("M:%1d P:%1.2f", jsData.mode, jsData.potValue);
  
  u8g2.sendBuffer();
}

/*
// --- Update OLED Display ---
void updateOLED(const struct_joystick_data& jsData, const struct_robotcar_data& rcData) {
  u8g2.clearBuffer();
  u8g2.drawFrame(OLED_X_OFFSET, OLED_Y_OFFSET, OLED_WIDTH, OLED_HEIGHT);
  
  //u8g2.setFont(u8g2_font_ncenR08_tr); //font for 8 pixels
  u8g2.setFont(u8g2_font_6x10_tr); // Changed to 6-pixel font
  
  u8g2.setCursor(OLED_X_OFFSET + 1, OLED_Y_OFFSET + 9);
  u8g2.printf("X%4d Y%4d", jsData.x, jsData.y);

  u8g2.setCursor(OLED_X_OFFSET + 1, OLED_Y_OFFSET + 18);
  u8g2.print(jsData.cmd);

  u8g2.setCursor(OLED_X_OFFSET + 1, OLED_Y_OFFSET + 27);
  u8g2.printf("JC%3u SC%3u", jsData.js_counter, jsData.sync_counter);

  u8g2.setCursor(OLED_X_OFFSET + 1, OLED_Y_OFFSET + 36);
  u8g2.printf("M:%1d P:%1.2f ", jsData.mode, jsData.potValue);
  
  u8g2.sendBuffer();
}*/
