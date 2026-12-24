#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>

// --- OLED CONFIGURATION (SH1106G 128x64 I2C) ---
#define SCREEN_WIDTH   128
#define SCREEN_HEIGHT  64
#define OLED_RESET     -1
#define SCREEN_ADDRESS 0x3C

const int OLED_SDA = 8;
const int OLED_SCL = 9;

Adafruit_SH1106G display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// --- UART1 PINS ON ESP32-S3 ---
const int UART_RX_PIN = 2; // ESP32-S3 RX <- ESP-01 TX
const int UART_TX_PIN = 1; // ESP32-S3 TX -> ESP-01 RX

const char* AP_SSID = "Akademika_AP";
const char* AP_PASS = "12345678";

bool oledReady = false;

void showOLED(const char* l1, const char* l2, const char* l3) {
  if (!oledReady) return;
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SH110X_WHITE);

  display.setCursor(4, 2);
  display.println(F("BOARD #2 DIAGNOSTIC"));
  display.drawLine(0, 12, 128, 12, SH110X_WHITE);

  display.setCursor(4, 18);
  display.println(l1);
  display.setCursor(4, 31);
  display.println(l2);
  display.setCursor(4, 44);
  display.println(l3);

  display.display();
}

String sendAT(const String& cmd, unsigned long waitMs = 1500) {
  while (Serial1.available()) {
    Serial1.read();
  }
  Serial1.print(cmd);
  Serial1.print("\r\n");

  String resp = "";
  unsigned long start = millis();
  while (millis() - start < waitMs) {
    while (Serial1.available()) {
      resp += (char)Serial1.read();
    }
  }

  Serial.print(F(">> "));
  Serial.println(cmd);
  Serial.print(F("<< "));
  Serial.println(resp);
  return resp;
}

void scanI2CBus() {
  int found = 0;
  for (uint8_t addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      Serial.print(F("I2C found at 0x"));
      Serial.println(addr, HEX);
      found++;
    }
  }
  if (found == 0) {
    Serial.println(F("No I2C devices found on SDA=8, SCL=9."));
  }
}

void setup() {
  Serial.begin(115200);
  delay(1200);
  Serial.println(F("\n=== ESP32 BOARD #2 COMPLETE CHECK ==="));

  Wire.begin(OLED_SDA, OLED_SCL);
  scanI2CBus();

  if (display.begin(SCREEN_ADDRESS, true)) {
    oledReady = true;
    showOLED("OLED: OK (0x3C)", "Checking ESP-01...", "115200 & 9600");
  } else {
    oledReady = false;
    Serial.println(F("SH1106 OLED init failed on SDA=8, SCL=9."));
  }

  long lockedBaud = 0;
  const long bauds[] = {115200, 9600};
  for (size_t i = 0; i < 2; i++) {
    Serial1.begin(bauds[i], SERIAL_8N1, UART_RX_PIN, UART_TX_PIN);
    delay(250);
    String r = sendAT("AT", 1200);
    if (r.indexOf("OK") >= 0) {
      lockedBaud = bauds[i];
      break;
    }
  }

  if (lockedBaud == 0) {
    Serial.println(F("No AT 'OK' reply on Serial1 (RX=2, TX=1)."));
    showOLED(oledReady ? "OLED: OK" : "OLED: FAIL", "AT: NO REPLY", "Check RX=2 TX=1");
    return;
  }

  char baudMsg[24];
  snprintf(baudMsg, sizeof(baudMsg), "AT OK @ %ld", lockedBaud);
  showOLED(baudMsg, "Configuring AP...", AP_SSID);

  sendAT("AT+CWMODE=2", 1500);
  delay(500);
  String apCmd = "AT+CWSAP=\"" + String(AP_SSID) + "\",\"" + String(AP_PASS) + "\",5,3";
  String apResp = sendAT(apCmd, 3500);
  sendAT("AT+CIPMUX=1", 1500);
  sendAT("AT+CIFSR", 2000);

  showOLED(apResp.indexOf("OK") >= 0 ? "AP SET: OK" : "AP SET: CHECK", AP_SSID, "IP: 192.168.4.1");
}

void loop() {
  if (Serial1.available()) {
    Serial.write(Serial1.read());
  }
  if (Serial.available()) {
    Serial1.write(Serial.read());
  }
}