#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>

#define SCREEN_WIDTH   128
#define SCREEN_HEIGHT  64
#define OLED_RESET     -1
#define SCREEN_ADDRESS 0x3C

// Set custom I2C pins for ESP32-S3; for Arduino Uno R4 use Wire.begin()
#if defined(ESP32)
  #define SDA_PIN 8
  #define SCL_PIN 9
#endif

#define SCAN_INTERVAL_MS 3000
#define MAX_DEVICES      16

Adafruit_SH1106G display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

unsigned long lastScanTime = 0;
unsigned long scanCount = 0;
uint8_t foundAddrs[MAX_DEVICES];
uint8_t foundCount = 0;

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
  printCentered("I2C Bus Scanner", 32, 1);
  printCentered("Experiment", 49, 1);

  display.display();
  delay(2500);
}

void runI2CScan() {
  foundCount = 0;
  scanCount++;

  Serial.println();
  Serial.print("Scan #");
  Serial.print(scanCount);
  Serial.println(" (0x01..0x7E):");

  for (uint8_t addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    uint8_t err = Wire.endTransmission();

    if (err == 0) {
      if (foundCount < MAX_DEVICES) {
        foundAddrs[foundCount++] = addr;
      }
      Serial.print("  Found device at 0x");
      if (addr < 16) {
        Serial.print("0");
      }
      Serial.println(addr, HEX);
    } else if (err == 4) {
      Serial.print("  Unknown error at 0x");
      if (addr < 16) {
        Serial.print("0");
      }
      Serial.println(addr, HEX);
    }
  }

  if (foundCount == 0) {
    Serial.println("  No I2C devices found.");
  }
}

void updateScanScreen() {
  display.clearDisplay();
  display.setTextColor(SH110X_WHITE);

  printCentered("I2C Bus Scanner", 2, 1);
  display.drawLine(8, 13, 120, 13, SH110X_WHITE);

  display.setTextSize(1);
  display.setCursor(4, 17);
  display.print("Scan #");
  display.print(scanCount);
  display.print(" | Found: ");
  display.println(foundCount);

  if (foundCount == 0) {
    display.setCursor(4, 34);
    display.println("No devices detected");
  } else {
    int cursorX = 4;
    int cursorY = 30;

    for (uint8_t i = 0; i < foundCount; i++) {
      char buf[8];
      snprintf(buf, sizeof(buf), "0x%02X ", foundAddrs[i]);

      if (cursorX + 30 > SCREEN_WIDTH) {
        cursorX = 4;
        cursorY += 11;
      }
      if (cursorY > SCREEN_HEIGHT - 8) {
        break;
      }

      display.setCursor(cursorX, cursorY);
      display.print(buf);
      cursorX += 30;
    }
  }

  display.display();
}

void setup() {
  Serial.begin(9600);

#if defined(ESP32)
  Wire.begin(SDA_PIN, SCL_PIN);
#else
  Wire.begin();
#endif

  if (!display.begin(SCREEN_ADDRESS, true)) {
    Serial.println("OLED initialization failed!");
    while (1) {
      delay(100);
    }
  }

  display.clearDisplay();
  display.display();

  welcomeScreen();
  runI2CScan();
  updateScanScreen();
  lastScanTime = millis();
}

void loop() {
  if (millis() - lastScanTime >= SCAN_INTERVAL_MS) {
    lastScanTime = millis();
    runI2CScan();
    updateScanScreen();
  }
}