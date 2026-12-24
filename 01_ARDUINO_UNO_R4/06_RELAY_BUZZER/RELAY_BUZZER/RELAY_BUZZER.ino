#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>

// Define screen dimensions for a standard 1.3-inch OLED
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

// Declaration for an SH1106 display connected over I2C
#define OLED_RESET -1       // Reset pin (-1 if sharing Arduino reset pin)
#define SCREEN_ADDRESS 0x3C // Common I2C address is 0x3C (some modules use 0x3D)

#define RELAY_PIN  4        // Digital pin D4 connected to Relay IN
#define BUZZER_PIN A2       // Pin A2 connected to Buzzer (+)

Adafruit_SH1106G display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

void setup() {
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  // Start with both Relay and Buzzer OFF
  digitalWrite(RELAY_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);

  Serial.begin(115200);
  while (!Serial && millis() < 3000); // Wait briefly for native USB Serial

  // Initialize hardware I2C on Arduino Uno R4 WiFi (SDA = A4, SCL = A5)
  Wire.begin();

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

  // Print initial header
  display.println(F("Uno R4 WiFi Ready!"));
  display.setCursor(0, 16);
  display.println(F("Relay & Buzzer Exp."));

  // Send buffer to the physical screen
  display.display();
}

void loop() {
  // --- Turn ON Relay & Buzzer ---
  digitalWrite(RELAY_PIN, HIGH);
  digitalWrite(BUZZER_PIN, HIGH);

  display.fillRect(0, 32, SCREEN_WIDTH, 28, SH110X_BLACK);
  display.setCursor(0, 32);
  display.println(F("Relay (D4):  ON"));
  display.setCursor(0, 48);
  display.println(F("Buzzer (A2): ON"));
  display.display();
  delay(2000);

  // --- Turn OFF Relay & Buzzer ---
  digitalWrite(RELAY_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);

  display.fillRect(0, 32, SCREEN_WIDTH, 28, SH110X_BLACK);
  display.setCursor(0, 32);
  display.println(F("Relay (D4):  OFF"));
  display.setCursor(0, 48);
  display.println(F("Buzzer (A2): OFF"));
  display.display();
  delay(2000);
}
