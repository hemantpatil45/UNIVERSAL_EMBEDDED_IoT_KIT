#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>

// --- OLED CONFIGURATION (SH1106 1.3") ---
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define SCREEN_ADDRESS 0x3C
Adafruit_SH1106G display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// --- HC-05 UART CONFIGURATION ---
// Arduino Uno R4 hardware Serial1 uses D0 (RX) and D1 (TX) at 9600 baud.
// HC-05 TX -> Uno R4 D0 (RX); HC-05 RX -> Uno R4 D1 (TX) via logic-level shifter.
#define BT_BAUD 9600

String rxLine = "";
String lastMessage = "Waiting for data...";
unsigned long rxCount = 0;

void drawDashboard();

void setup() {
  // 1. Initialize PC Serial Monitor at 9600 baud
  Serial.begin(9600);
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
  display.println(F("HC-05 BT Ready..."));
  display.display();
  delay(2000);

  // 4. Initialize hardware Serial1 for HC-05 at 9600 baud
  Serial1.begin(BT_BAUD);

  Serial.println(F("\n--- AKADEMIKA LAB SOLUTIONS ---"));
  Serial.println(F("HC-05 Bluetooth Receive Monitor Initialized at 9600 baud."));

  // Render initial dashboard
  drawDashboard();
}

void loop() {
  while (Serial1.available()) {
    char c = (char)Serial1.read();
    Serial.write(c);

    if (c == '\n') {
      rxLine.trim();
      if (rxLine.length() > 0) {
        lastMessage = rxLine;
        rxCount++;
        drawDashboard();
      }
      rxLine = "";
    } else if (c != '\r') {
      rxLine += c;

      // Update immediately if sender does not send a trailing newline
      lastMessage = rxLine;
      drawDashboard();
    }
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
  display.println(F("HC-05 BT RX MONITOR"));
  display.drawLine(0, 26, 128, 26, SH110X_WHITE);

  // 3. Live Received Data (2 lines max, 21 chars per line)
  display.setCursor(0, 30);
  if (lastMessage.length() <= 21) {
    display.println(lastMessage);
  } else {
    display.println(lastMessage.substring(0, 21));
    display.setCursor(0, 41);
    display.println(lastMessage.substring(21, 42));
  }

  // 4. Baud Rate & Packet Count at Bottom
  display.setCursor(0, 55);
  display.print(F("9600bps | RX#: "));
  display.println(rxCount);

  display.display();
}