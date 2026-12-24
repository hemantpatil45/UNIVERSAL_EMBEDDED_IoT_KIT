#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>

// Define screen dimensions for a 1.3-inch OLED (SH1106)
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

// Pin definitions
#define MQ135_PIN A0        // MQ-135 Analog Output (AO) connected to A0

// Declaration for an SH1106 display connected over I2C
#define OLED_RESET -1       // Reset pin (-1 if sharing reset pin)
#define SCREEN_ADDRESS 0x3C // Common I2C address is 0x3C

Adafruit_SH1106G display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// Uno R4 default 10-bit ADC max value and 5V logic reference
const float ADC_MAX = 1023.0;
const float VREF_VOLTS = 5.0;

void setup() {
  Serial.begin(9600);

  // Set A0 as an input
  pinMode(MQ135_PIN, INPUT);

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

  // Print static header message
  display.println(F("Uno R4 MQ-135 Monitor"));
  display.display();
}

void loop() {
  // Read the analog value from the MQ-135 on A0 (default 10-bit ADC: 0 to 1023)
  int mqValue = analogRead(MQ135_PIN);

  // Convert raw ADC value to voltage (Uno R4 logic voltage is 5.0V)
  float voltage = mqValue * (VREF_VOLTS / ADC_MAX);

  // Print values to Serial Monitor for debugging
  Serial.print(F("Raw ADC: "));
  Serial.print(mqValue);
  Serial.print(F(" | Voltage: "));
  Serial.print(voltage, 2);
  Serial.println(F(" V"));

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

  // Basic Air Quality Status Indicator (Scaled for 10-bit 0-1023 ADC; tune for your setup)
  display.setCursor(0, 48);
  if (mqValue < 300) {
    display.print(F("Air Quality: Good"));
  } else if (mqValue < 625) {
    display.print(F("Air Quality: Moderate"));
  } else {
    display.print(F("Air Quality: Poor!"));
  }

  // Push updates to the screen
  display.display();

  // Refresh every 1 second
  delay(1000);
}