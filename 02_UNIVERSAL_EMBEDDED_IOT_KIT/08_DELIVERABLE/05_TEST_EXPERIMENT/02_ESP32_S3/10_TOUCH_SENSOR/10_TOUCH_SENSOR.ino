#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>

// Define screen dimensions for a standard 1.3-inch OLED
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

// Declaration for an SH1106 display connected over I2C
#define OLED_RESET -1       // Reset pin (-1 if sharing Arduino reset pin)
#define SCREEN_ADDRESS 0x3C // Common I2C address is 0x3C (some modules use 0x3D)

Adafruit_SH1106G display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

void setup() {
 
  pinMode(4, INPUT);
  Serial.begin(115200);
  
  // Initialize I2C with custom pins for ESP32-S3 (SDA = 9, SCL = 10)
  // Note: Wire.begin() with custom pins must be called before display.begin()
  Wire.begin(8, 9);

  // Initialize the OLED display
  // true parameter resets the display on startup
  if (!display.begin(SCREEN_ADDRESS, true)) {
    Serial.println(F("SH1106 allocation failed. Check wiring!"));
    for (;;); // Loop forever if initialization fails
  }

  // Clear the buffer
  display.clearDisplay();

  // Configure text properties
  display.setTextSize(1);             // Normal 1:1 pixel scale
  display.setTextColor(SH110X_WHITE); // Draw white text
  display.setCursor(0, 0);            // Start at top-left corner
  
  // Print initial message
  display.println(F("ESP32-S3 Connected!"));
  display.setCursor(0, 16);
  display.println(F("OLED: 1.3\" SH1106"));
 // display.setCursor(0, 32);
  //display.println(F("SDA: GPIO 9"));
 // display.setCursor(0, 48);
  //display.println(F("SCL: GPIO 10"));
  
  // Send buffer to the physical screen
  display.display();
}

void loop() {
int sensorState = digitalRead(4);

if (sensorState == HIGH) {
  display.fillRect(0, 32, SCREEN_WIDTH, 10, SH110X_BLACK);
   display.setCursor(0, 32);
  display.println(F("Touch Detected"));
} else { 
 display.fillRect(0, 32, SCREEN_WIDTH, 10, SH110X_BLACK);
   display.setCursor(0, 32);
  display.println(F("No Touch Detected"));
}
    display.display();
    delay(100);
    // Add dynamic content or animations here if needed
}