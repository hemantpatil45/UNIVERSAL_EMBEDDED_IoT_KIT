#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>

// Define screen dimensions for a 1.3-inch OLED (SH1106)
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define SCREEN_ADDRESS 0x3C

Adafruit_SH1106G display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// Keypad Configuration
const byte ROWS = 4;
const byte COLS = 4;

// Row pins (Scanning outputs)
byte rowPins[ROWS] = {A1, D7, A3, D8};

// Column pins (Inputs with pull-ups)
byte colPins[COLS] = {D9, D6, D5, D3};

// Define the character map for the 4x4 keypad
char hexaKeys[ROWS][COLS] = {
  {'D', 'C', 'B', 'A'},
  {'#', '9', '6', '3'},
  {'0', '8', '5', '2'},
  {'*', '7', '4', '1'}
};

void setup() {
  Serial.begin(9600);

  // Initialize row pins as outputs and set them HIGH initially
  for (int i = 0; i < ROWS; i++) {
    pinMode(rowPins[i], OUTPUT);
    digitalWrite(rowPins[i], HIGH);
  }

  // Initialize column pins as inputs with pull-up resistors
  for (int i = 0; i < COLS; i++) {
    pinMode(colPins[i], INPUT_PULLUP);
  }

  // Initialize hardware I2C on Arduino Uno R4
  Wire.begin();

  // Initialize the OLED display
  if (!display.begin(SCREEN_ADDRESS, true)) {
    Serial.println(F("SH1106 allocation failed. Check wiring!"));
    for (;;) {}
  }

  // Initial screen layout
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SH110X_WHITE);
  display.setCursor(0, 0);
  display.println(F("Matrix Keypad Monitor"));

  display.setCursor(0, 24);
  display.print(F("Waiting for input..."));
  display.display();
}

// Custom function to scan the matrix keypad
char scanKeypad() {
  char pressedKey = '\0';

  for (int r = 0; r < ROWS; r++) {
    // Pull the current row LOW
    digitalWrite(rowPins[r], LOW);

    for (int c = 0; c < COLS; c++) {
      // Check if any column reads LOW (key at row r, col c is pressed)
      if (digitalRead(colPins[c]) == LOW) {
        delay(25); // Simple debounce delay
        if (digitalRead(colPins[c]) == LOW) {
          pressedKey = hexaKeys[r][c];

          // Wait until the user releases the key to prevent multiple rapid triggers
          while (digitalRead(colPins[c]) == LOW) {
            delay(10);
          }
        }
      }
    }

    // Return the row pin back to HIGH before moving to the next
    digitalWrite(rowPins[r], HIGH);

    if (pressedKey != '\0') {
      break;
    }
  }
  return pressedKey;
}

void loop() {
  char key = scanKeypad();

  // If a valid key was detected, update the OLED display
  if (key != '\0') {
    Serial.print(F("Pressed Key: "));
    Serial.println(key);

    // Clear the dynamic data area
    display.fillRect(0, 20, SCREEN_WIDTH, 30, SH110X_BLACK);
    display.setCursor(0, 20);
    display.setTextSize(2);
    display.setTextColor(SH110X_WHITE);
    display.print(F("Key: [ "));
    display.print(key);
    display.print(F(" ]"));

    display.display();
  }

  delay(20);
}