#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>

// Define screen dimensions for a standard 1.3-inch OLED
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

// Pin definitions
#define MQ135_PIN 4         // MQ-135 Analog Output (AO) connected to GPIO 4

// Declaration for an SH1106 display connected over I2C
#define OLED_RESET -1       // Reset pin (-1 if sharing Arduino reset pin)
#define SCREEN_ADDRESS 0x3C // Common I2C address is 0x3C (some modules use 0x3D)

Adafruit_SH1106G display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

void setup() {
  Serial.begin(115200);
  
  // Set GPIO 4 as an input
  pinMode(MQ135_PIN, INPUT);

  // Initialize I2C with custom pins for ESP32-S3 (SDA = 8, SCL = 9)
  Wire.begin(8, 9);

  // Initialize the OLED display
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
  
  // Print static header message
  display.println(F("ESP32-S3 MQ-135 Monitor"));
  display.display();
}

void loop() {
  // Read the analog value from the MQ-135 (ESP32-S3 ADC range: 0 to 4095)
  int mqValue = analogRead(MQ135_PIN);
  
  // Convert raw ADC value to voltage (ESP32-S3 logic voltage is 3.3V)
  float voltage = mqValue * (3.3 / 4095.0);

  // Clear previous data lines to prevent text overlapping
  display.fillRect(0, 16, SCREEN_WIDTH, 48, SH110X_BLACK);

  // Display Raw ADC Value
  display.setCursor(0, 18);
  display.print(F("Raw ADC: "));
  display.print(mqValue);

  // Display Voltage
  display.setCursor(0, 32);
  display.print(F("Voltage: "));
  display.print(voltage, 2);
  display.print(F(" V"));

  // Basic Air Quality Status Indicator (Thresholds can be tuned based on your environment)
  display.setCursor(0, 48);
  if (mqValue < 1200) {
    display.print(F("Air Quality: Good"));
  } else if (mqValue < 2500) {
    display.print(F("Air Quality: Moderate"));
  } else {
    display.print(F("Air Quality: Poor!"));
  }

  // Push updates to the screen
  display.display();
  
  // Refresh every 1 second
  delay(1000);
}