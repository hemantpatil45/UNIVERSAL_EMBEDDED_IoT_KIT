#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>

#define SCREEN_WIDTH   128
#define SCREEN_HEIGHT  64
#define OLED_RESET     -1
#define SCREEN_ADDRESS 0x3C

#define ZIGBEE_BAUD    9600
#define TX_INTERVAL_MS 1000

Adafruit_SH1106G display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

unsigned long frameCount = 0;
unsigned long lastTxTime = 0;
String lastStatus = "INIT";
String rxBuffer = "";

void printCentered(const char *text, int y, int textSize) {
  display.setTextSize(textSize);

  int16_t x1, y1;
  uint16_t w, h;
  display.getTextBounds(text, 0, y, &x1, &y1, &w, &h);

  int x = (SCREEN_WIDTH - w) / 2;
  display.setCursor(x, y);
  display.println(text);
}

void welcomeScreen() {
  display.clearDisplay();
  display.setTextColor(SH110X_WHITE);

  printCentered("Welcome to", 2, 1);
  printCentered("Akademika", 17, 2);
  printCentered("Lab Solution", 37, 1);

  display.display();
  delay(5000);

  display.clearDisplay();
  printCentered("Embedded IoT Kit", 8, 1);
  display.drawLine(10, 23, 118, 23, SH110X_WHITE);
  printCentered("Zigbee AT TX", 32, 1);
  printCentered("Experiment", 49, 1);

  display.display();
  delay(2500);
}

void updateStatusScreen(const String &payload) {
  display.clearDisplay();
  display.setTextColor(SH110X_WHITE);

  printCentered("Zigbee AT TX", 2, 1);
  display.drawLine(8, 13, 120, 13, SH110X_WHITE);

  display.setTextSize(1);
  display.setCursor(4, 18);
  display.print("Frame: ");
  display.println(frameCount);

  display.setCursor(4, 30);
  display.print("Stat : ");
  display.println(lastStatus);

  display.setCursor(4, 42);
  display.print("Baud : ");
  display.println(ZIGBEE_BAUD);

  display.setCursor(4, 54);
  display.println(payload.substring(0, 21));

  display.display();
}

void sendATCommand(const char *cmd, unsigned long waitMs = 400) {
  while (Serial1.available()) {
    Serial1.read();
  }

  Serial1.print(cmd);
  Serial1.print("\r\n");

  unsigned long start = millis();
  String resp = "";

  while (millis() - start < waitMs) {
    while (Serial1.available()) {
      char c = (char)Serial1.read();
      resp += c;
    }
  }

  resp.trim();

  Serial.print("CMD: ");
  Serial.print(cmd);
  Serial.print(" | RESP: ");
  Serial.println(resp.length() > 0 ? resp : "NO_RESP");

  if (resp.length() > 0) {
    resp.replace("\r", " ");
    resp.replace("\n", " ");
    lastStatus = resp.substring(0, 14);
  } else {
    lastStatus = "NO RESP";
  }
}

void pollZigbeeSerial() {
  while (Serial1.available()) {
    char c = (char)Serial1.read();
    Serial.write(c);

    if (c == '\n') {
      rxBuffer.trim();
      if (rxBuffer.length() > 0) {
        lastStatus = rxBuffer.substring(0, 14);
      }
      rxBuffer = "";
    } else if (c != '\r') {
      if (rxBuffer.length() < 64) {
        rxBuffer += c;
      }
    }
  }
}

void setup() {
  Serial.begin(ZIGBEE_BAUD);
  Serial1.begin(ZIGBEE_BAUD);

  Wire.begin();

  if (!display.begin(SCREEN_ADDRESS, true)) {
    Serial.println("OLED initialization failed!");
    while (1) {
      delay(100);
    }
  }

  display.clearDisplay();
  display.display();

  welcomeScreen();

  sendATCommand("AT", 500);
  delay(300);
  updateStatusScreen("READY TO TX");
}

void loop() {
  pollZigbeeSerial();

  if (millis() - lastTxTime >= TX_INTERVAL_MS) {
    lastTxTime = millis();
    frameCount++;

    String frame = "ZB_FRAME_" + String(frameCount);

    Serial1.print(frame);
    Serial1.print("\r\n");

    Serial.print("TX #");
    Serial.print(frameCount);
    Serial.print(": ");
    Serial.println(frame);

    updateStatusScreen(frame);
  }
}