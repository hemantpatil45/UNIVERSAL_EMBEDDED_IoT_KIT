#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>

// Define screen dimensions for a standard 1.3-inch OLED (SH1106)
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

// Pin definitions
#define TOUCH_PIN A0        // Touch sensor signal pin connected to A0

// Declaration for an SH1106 display connected over I2C
#define OLED_RESET -1       // Reset pin (-1 if sharing Arduino reset pin)
#define SCREEN_ADDRESS 0x3C // Common I2C address is 0x3C

Adafruit_SH1106G display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

int lastSensorState = -1;

void setup() {
  pinMode(TOUCH_PIN, INPUT);
  Serial.begin(9600);

  // Initialize hardware I2C on Arduino Uno R4 (SDA = A4/SDA, SCL = A5/SCL)
  Wire.begin();

  // Initialize the OLED display
  if (!display.begin(SCREEN_ADDRESS, true)) {
    Serial.println(F("SH1106 allocation failed. Check wiring!"));
    for (;;) {} // Loop forever if initialization fails
  }

  // Clear the buffer
  display.clearDisplay();

  // Configure text properties
  display.setTextSize(1);             // Normal 1:1 pixel scale
  display.setTextColor(SH110X_WHITE); // Draw white text
  display.setCursor(0, 0);            // Start at top-left corner

  // Print initial message
  display.println(F("Uno R4 Connected!"));
  display.setCursor(0, 16);
  display.println(F("OLED: 1.3\" SH1106"));

  // Send buffer to the physical screen
  display.display();
}

void loop() {
  int sensorState = digitalRead(TOUCH_PIN);

  if (sensorState != lastSensorState) {
    lastSensorState = sensorState;

    display.fillRect(0, 32, SCREEN_WIDTH, 10, SH110X_BLACK);
    display.setCursor(0, 32);

    if (sensorState == HIGH) {
      display.println(F("Touch Detected"));
      Serial.println(F("Touch Detected"));
    } else {
      display.println(F("No Touch Detected"));
      Serial.println(F("No Touch Detected"));
    }

    display.display();
  }

  delay(100);
}