#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>
#include <TinyGPS++.h>

// --- OLED CONFIGURATION (SH1106 1.3") ---
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define SCREEN_ADDRESS 0x3C
Adafruit_SH1106G display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// --- GPS UART CONFIGURATION ---
// Arduino Uno R4 hardware UART: Serial1 (D0 = RX, D1 = TX)
TinyGPSPlus gps;

unsigned long lastGPSUpdate = 0;

void drawDashboard();

void setup() {
  // 1. Initialize PC USB Serial Monitor at 9600 baud
  Serial.begin(9600);
  while (!Serial && millis() < 3000); // Wait briefly for native USB Serial

  // 2. Initialize hardware I2C on Arduino Uno R4 (SDA = A4, SCL = A5)
  Wire.begin();

  // 3. Initialize the OLED display
  if (!display.begin(SCREEN_ADDRESS, true)) {
    Serial.println(F("SH1106 allocation failed. Check wiring!"));
    for (;;) {}
  }

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SH110X_WHITE);

  // --- SHOW WELCOME SPLASH SCREEN ---
  display.setCursor(14, 10);
  display.println(F("AKADEMIKA LAB"));
  display.setCursor(20, 25);
  display.println(F("SOLUTIONS"));
  display.setCursor(10, 45);
  display.println(F("Initializing GPS..."));
  display.display();
  delay(2000);

  // 4. Initialize Serial1 for GPS Module at 9600 baud (D0 = RX, D1 = TX)
  Serial1.begin(9600);
  delay(1000);

  Serial.println(F("\n[Success] Akademika Lab Solutions GPS Dashboard is live!"));
}

void loop() {
  // 1. Read incoming GPS data from Serial1
  while (Serial1.available() > 0) {
    gps.encode(Serial1.read());
  }

  // 2. Refresh OLED dashboard every 1 second
  if (millis() - lastGPSUpdate > 1000) {
    lastGPSUpdate = millis();
    drawDashboard();
  }
}

// --- DASHBOARD RENDER FUNCTION ---
void drawDashboard() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SH110X_WHITE);

  // Header Title (fits within 128px width at size 1)
  display.setCursor(2, 2);
  display.println(F("AKADEMIKA LAB"));
  display.drawLine(0, 12, 128, 12, SH110X_WHITE);

  // Status Subheader
  display.setCursor(0, 16);
  display.println(F("GPS TRACKER SYSTEM"));
  display.drawLine(0, 26, 128, 26, SH110X_WHITE);

  // GPS Data Section
  display.setCursor(0, 32);

  if (gps.location.isValid()) {
    display.print(F("Lat: "));
    display.println(gps.location.lat(), 4);
    display.setCursor(0, 44);
    display.print(F("Lng: "));
    display.println(gps.location.lng(), 4);
    display.setCursor(0, 56);
    display.print(F("Sats: "));
    display.print(gps.satellites.value());
  } else {
    display.println(F("Status: Searching Fix..."));
    display.setCursor(0, 44);
    display.print(F("Satellites: "));
    display.print(gps.satellites.value());
    display.setCursor(0, 56);
    display.print(F("Time: "));
    if (gps.time.isValid()) {
      if (gps.time.hour() < 10) display.print('0');
      display.print(gps.time.hour());
      display.print(F(":"));
      if (gps.time.minute() < 10) display.print('0');
      display.print(gps.time.minute());
    } else {
      display.print(F("Acquiring..."));
    }
  }

  display.display();
}
