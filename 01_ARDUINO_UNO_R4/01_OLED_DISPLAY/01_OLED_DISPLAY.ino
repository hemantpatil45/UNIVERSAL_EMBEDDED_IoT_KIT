#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>

#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT 64

#define OLED_RESET     -1
#define SCREEN_ADDRESS 0x3C

Adafruit_SH1106G display(
  SCREEN_WIDTH,
  SCREEN_HEIGHT,
  &Wire,
  OLED_RESET
);

// Center text horizontally
void printCentered(const char *text, int y, int textSize) {

  display.setTextSize(textSize);

  int16_t x1, y1;
  uint16_t w, h;

  display.getTextBounds(
    text, 0, y, &x1, &y1, &w, &h
  );

  int x = (SCREEN_WIDTH - w) / 2;

  display.setCursor(x, y);
  display.println(text);
}

// Startup welcome sequence
void welcomeScreen() {

  // Screen 1
  display.clearDisplay();
  display.setTextColor(SH110X_WHITE);

  printCentered("Welcome to", 2, 1);
  printCentered("Akademika", 17, 2);
  printCentered("Lab Solution", 37, 1);

  display.display();
  delay(5000);

  // Screen 2
  display.clearDisplay();

  printCentered("Embedded IoT Kit", 8, 1);

  display.drawLine(
    10, 23, 118, 23, SH110X_WHITE
  );

  printCentered("I2C OLED Display", 32, 1);
  printCentered("Experiment", 49, 1);

  display.display();
  delay(2500);
}

void setup() {

  Serial.begin(115200);
  while (!Serial && millis() < 3000); // Wait briefly for native USB Serial

  // Arduino Uno R4 hardware I2C pins (SDA = A4, SCL = A5)
  Wire.begin();

  // Initialize OLED
  if (!display.begin(SCREEN_ADDRESS, true)) {
    Serial.println("OLED initialization failed!");
    while (1);
  }

  display.clearDisplay();
  display.display();

  // Show startup sequence
  welcomeScreen();
}

void loop() {

  // Keep the final experiment screen displayed
}
