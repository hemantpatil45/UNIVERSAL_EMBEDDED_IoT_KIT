#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>

// Define screen dimensions for a 1.3-inch OLED (SH1106)
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define SCREEN_ADDRESS 0x3C

Adafruit_SH1106G display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// Switch and LED Pins
const int swPins[4]  = {A1, D7, A3, D8}; // Switch 1 to 4 (INPUT_PULLUP)
const int ledPins[4] = {D9, D6, D5, D3}; // LED 1 to 4 (OUTPUT)

void setup() {
  Serial.begin(9600);

  // Configure switch pins as inputs with internal pull-up resistors
  // Configure LED pins as outputs
  for (int i = 0; i < 4; i++) {
    pinMode(swPins[i], INPUT_PULLUP);
    pinMode(ledPins[i], OUTPUT);
    digitalWrite(ledPins[i], LOW);
  }

  // Initialize hardware I2C on Arduino Uno R4 (SDA = A4/SDA, SCL = A5/SCL)
  Wire.begin();

  // Initialize the OLED display
  if (!display.begin(SCREEN_ADDRESS, true)) {
    Serial.println(F("SH1106 allocation failed. Check wiring!"));
    for (;;) {} // Loop forever if initialization fails
  }

  // Clear buffer and set up text properties
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SH110X_WHITE);
}

void loop() {
  // Clear display buffer for fresh frame
  display.clearDisplay();

  // Header
  display.setCursor(0, 0);
  display.println(F("Uno R4 Switch Status"));
  display.drawLine(0, 9, 127, 9, SH110X_WHITE); // Divider line

  // Loop through all 4 switches and LEDs
  for (int i = 0; i < 4; i++) {
    // Read switch state (INPUT_PULLUP means LOW = Pressed, HIGH = Released)
    int swState = digitalRead(swPins[i]);

    // Mirror switch state to corresponding LED (LED turns ON when switch is pressed)
    digitalWrite(ledPins[i], (swState == LOW) ? HIGH : LOW);

    // Print status on OLED
    display.setCursor(0, 14 + (i * 12)); // Spacing each line by 12 pixels
    display.print(F("SW "));
    display.print(i + 1);
    display.print(F(": "));

    if (swState == LOW) {
      display.print(F("PRESSED (ON)"));
    } else {
      display.print(F("OPEN (OFF)"));
    }
  }

  // Push updates to the physical screen
  display.display();

  // Short delay for stability
  delay(100);
}