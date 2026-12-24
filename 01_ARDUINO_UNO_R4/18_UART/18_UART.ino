#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>

// --- OLED CONFIGURATION (SH1106 1.3") ---
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define SCREEN_ADDRESS 0x3C
Adafruit_SH1106G display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// --- UART1 CONFIGURATION ON ARDUINO UNO R4 ---
// Hardware Serial1 uses D0 (RX) and D1 (TX) at 9600 baud
#define UART_BAUD 9600

// UART variables
String receivedData = "";
String lastReceived = "Waiting...";
bool uartReceived = false;

unsigned long previousMillis = 0;
unsigned long txCounter = 0;

void drawDashboard();

void setup() {
  // 1. Initialize PC Serial Monitor at 9600 baud
  Serial.begin(UART_BAUD);
  delay(1000);

  // 2. Initialize hardware I2C on Arduino Uno R4 (SDA = A4/SDA, SCL = A5/SCL)
  Wire.begin();

  // 3. Initialize 1.3-inch SH1106 OLED display
  if (!display.begin(SCREEN_ADDRESS, true)) {
    Serial.println(F("SH1106 allocation failed. Check wiring!"));
    for (;;) {}
  }

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SH110X_WHITE);

  // --- WELCOME SPLASH SCREEN ---
  display.clearDisplay();
  display.setCursor(14, 10);
  display.println(F("AKADEMIKA LAB"));
  display.setCursor(20, 25);
  display.println(F("SOLUTIONS"));
  display.setCursor(10, 45);
  display.println(F("UART Loop Ready..."));
  display.display();
  delay(2000);

  // 4. Initialize hardware Serial1 at 9600 baud (D0 = RX, D1 = TX)
  Serial1.begin(UART_BAUD);

  Serial.println(F("\n--- AKADEMIKA LAB SOLUTIONS ---"));
  Serial.println(F("UART Loop Experiment Initialized at 9600 baud (TX=D1, RX=D0)."));

  drawDashboard();
}

void loop() {
  // --------------------------------
  // 1. TRANSMIT UART DATA
  // --------------------------------
  if (millis() - previousMillis >= 1000) {
    previousMillis = millis();
    txCounter++;

    String message = "UNO R4 UART TEST " + String(txCounter);
    Serial1.println(message);

    Serial.print(F("TX: "));
    Serial.println(message);
  }

  // --------------------------------
  // 2. RECEIVE UART DATA
  // --------------------------------
  while (Serial1.available()) {
    char incomingChar = Serial1.read();

    if (incomingChar == '\n') {
      receivedData.trim();
      if (receivedData.length() > 0) {
        lastReceived = receivedData;
        uartReceived = true;

        Serial.print(F("RX: "));
        Serial.println(lastReceived);
      }
      receivedData = "";
    } else if (incomingChar != '\r') {
      if (receivedData.length() < 80) {
        receivedData += incomingChar;
      }
    }
  }

  // --------------------------------
  // 3. UPDATE OLED DASHBOARD
  // --------------------------------
  static unsigned long displayMillis = 0;
  if (millis() - displayMillis >= 200) {
    displayMillis = millis();
    drawDashboard();
  }
}

// --- DASHBOARD RENDER FUNCTION ---
void drawDashboard() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SH110X_WHITE);

  // 1. Header Title
  display.setCursor(5, 2);
  display.println(F("AKADEMIKA LAB SOLUTIONS"));
  display.drawLine(0, 12, 128, 12, SH110X_WHITE);

  // 2. Subheader (Experiment Name)
  display.setCursor(0, 16);
  display.println(F("UART LOOP TEST (9600)"));
  display.drawLine(0, 26, 128, 26, SH110X_WHITE);

  // 3. TX Counter & RX Status
  display.setCursor(0, 30);
  display.print(F("TX#: "));
  display.print(txCounter);
  display.print(F(" | RX: "));
  display.println(uartReceived ? F("OK") : F("WAIT"));

  // 4. Latest Received Frame at Bottom
  display.setCursor(0, 43);
  display.println(F("Last RX:"));
  display.setCursor(0, 54);
  if (uartReceived) {
    if (lastReceived.length() > 21) {
      display.println(lastReceived.substring(0, 21));
    } else {
      display.println(lastReceived);
    }
  } else {
    display.println(F("No data received"));
  }

  display.display();
}