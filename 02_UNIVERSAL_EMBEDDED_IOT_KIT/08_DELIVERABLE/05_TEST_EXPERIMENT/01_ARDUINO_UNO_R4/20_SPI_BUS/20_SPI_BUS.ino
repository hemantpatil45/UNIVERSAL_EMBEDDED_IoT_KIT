#include <Arduino.h>
#include <SPI.h>
#include <Wire.h>
#include <U8g2lib.h>

// OLED SH1106 (Page buffer mode "_1_" to save SRAM on Uno R3)
U8G2_SH1106_128X64_NONAME_1_HW_I2C oled(
  U8G2_R0,
  U8X8_PIN_NONE
);

// Arduino Uno R3 hardware SPI pins:
// MOSI = D11, MISO = D12, SCK = D13, CS/SS = D10
#define SPI_CS    10
#define SPI_SPEED 1000000

const uint8_t txData[] = {
  0x00, 0xFF, 0xAA, 0x55,
  0x12, 0x34, 0x56, 0x78,
  0xDE, 0xAD, 0xBE, 0xEF
};

uint8_t rxData[sizeof(txData)];

uint32_t passCount = 0;
uint32_t failCount = 0;

void updateOLED(bool pass) {
  char buf[24];

  oled.firstPage();
  do {
    oled.setFont(u8g2_font_6x12_tf);
    oled.drawStr(0, 12, "UNO SPI LOOPBACK");
    oled.drawStr(0, 27, pass ? "STATUS: PASS" : "STATUS: FAIL");

    snprintf(buf, sizeof(buf), "PASS: %lu", (unsigned long)passCount);
    oled.drawStr(0, 43, buf);

    snprintf(buf, sizeof(buf), "FAIL: %lu", (unsigned long)failCount);
    oled.drawStr(0, 58, buf);
  } while (oled.nextPage());
}

void setup() {
  Serial.begin(9600);

  // Initialize OLED (Uno R3 fixed I2C: A4 = SDA, A5 = SCL)
  Wire.begin();
  oled.begin();

  oled.firstPage();
  do {
    oled.setFont(u8g2_font_6x12_tf);
    oled.drawStr(0, 20, "SPI SELF TEST");
    oled.drawStr(0, 40, "INITIALIZING...");
  } while (oled.nextPage());

  // SPI CS
  pinMode(SPI_CS, OUTPUT);
  digitalWrite(SPI_CS, HIGH);

  // Initialize hardware SPI
  SPI.begin();

  Serial.println(F("SPI LOOPBACK TEST"));
  Serial.println(F("MOSI: D11"));
  Serial.println(F("MISO: D12"));
  Serial.println(F("SCK:  D13"));
  Serial.println(F("CS:   D10"));
  Serial.println(F("Connect D11 (MOSI) to D12 (MISO)"));
}

void loop() {
  memset(rxData, 0, sizeof(rxData));

  digitalWrite(SPI_CS, LOW);

  SPI.beginTransaction(SPISettings(SPI_SPEED, MSBFIRST, SPI_MODE0));
  for (size_t i = 0; i < sizeof(txData); i++) {
    rxData[i] = SPI.transfer(txData[i]);
  }
  SPI.endTransaction();

  digitalWrite(SPI_CS, HIGH);

  bool pass = true;
  char lineBuf[24];

  Serial.println(F("\nTX     RX     RESULT"));

  for (size_t i = 0; i < sizeof(txData); i++) {
    snprintf(lineBuf, sizeof(lineBuf), "0x%02X   0x%02X   ", txData[i], rxData[i]);
    Serial.print(lineBuf);

    if (txData[i] == rxData[i]) {
      Serial.println(F("PASS"));
    } else {
      Serial.println(F("FAIL"));
      pass = false;
    }
  }

  if (pass) {
    passCount++;
    Serial.println(F("SPI TEST PASSED"));
  } else {
    failCount++;
    Serial.println(F("SPI TEST FAILED"));
  }

  updateOLED(pass);

  delay(1000);
}