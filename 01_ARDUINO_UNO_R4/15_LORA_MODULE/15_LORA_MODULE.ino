#include <Arduino.h>
#include <SPI.h>
#include <Wire.h>
#include <U8g2lib.h>

// OLED SH1106 (1.3-inch 128x64 over hardware I2C on Uno R4: SDA = A4/SDA, SCL = A5/SCL)
U8G2_SH1106_128X64_NONAME_F_HW_I2C oled(
  U8G2_R0,
  U8X8_PIN_NONE
);

// Standard Arduino Uno R4 SPI pins:
// SCK  = D13
// MISO = D12
// MOSI = D11
// CS   = D10 (can be any digital pin; kept on D10)
#define SPI_CS    10
#define SPI_SPEED 1000000

// SX1276/SX1278 registers
#define REG_VERSION 0x42

uint8_t chipVersion = 0x00;
bool loraDetected = false;

uint8_t readRegister(uint8_t address) {
  SPI.beginTransaction(
    SPISettings(SPI_SPEED, MSBFIRST, SPI_MODE0)
  );

  digitalWrite(SPI_CS, LOW);

  SPI.transfer(address & 0x7F);
  uint8_t value = SPI.transfer(0x00);

  digitalWrite(SPI_CS, HIGH);

  SPI.endTransaction();

  return value;
}

void displayStatus() {
  oled.clearBuffer();
  oled.setFont(u8g2_font_6x12_tf);

  oled.drawStr(0, 12, "LORA SPI DETECTION");

  if (loraDetected) {
    oled.drawStr(0, 29, "LORA: DETECTED");
  } else {
    oled.drawStr(0, 29, "LORA: NOT DETECTED");
  }

  char buffer[30];
  snprintf(buffer, sizeof(buffer), "VERSION: 0x%02X", chipVersion);
  oled.drawStr(0, 45, buffer);

  oled.drawStr(0, 60, "SX127x CHECK");

  oled.sendBuffer();
}

void setup() {
  Serial.begin(9600);

  // Hardware I2C on Uno R4
  Wire.begin();
  oled.begin();

  oled.clearBuffer();
  oled.setFont(u8g2_font_6x12_tf);
  oled.drawStr(0, 25, "LORA INITIALIZING");
  oled.sendBuffer();

  // CS pin
  pinMode(SPI_CS, OUTPUT);
  digitalWrite(SPI_CS, HIGH);

  // Initialize hardware SPI on Uno R4
  SPI.begin();

  delay(100);

  Serial.println(F("\nLoRa SX127x SPI Detection"));

  // Read version register
  chipVersion = readRegister(REG_VERSION);

  char logBuf[64];
  snprintf(logBuf, sizeof(logBuf), "SX127x Version Register: 0x%02X", chipVersion);
  Serial.println(logBuf);

  // Typical SX1276/SX1278 version
  loraDetected = (chipVersion == 0x12);

  if (loraDetected) {
    Serial.println(F("LoRa module detected!"));
  } else {
    Serial.println(F("LoRa module not detected."));
  }

  displayStatus();
}

void loop() {
  // Recheck periodically
  delay(2000);

  chipVersion = readRegister(REG_VERSION);
  loraDetected = (chipVersion == 0x12);

  char loopBuf[80];
  snprintf(
    loopBuf,
    sizeof(loopBuf),
    "LoRa Version: 0x%02X | %s",
    chipVersion,
    loraDetected ? "DETECTED" : "NOT DETECTED"
  );
  Serial.println(loopBuf);

  displayStatus();
}