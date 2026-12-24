
#include <Arduino.h>
#include <SPI.h>
#include <Wire.h>
#include <U8g2lib.h>

// OLED SH1106
#define OLED_SDA 8
#define OLED_SCL 9

U8G2_SH1106_128X64_NONAME_F_HW_I2C oled(
  U8G2_R0,
  U8X8_PIN_NONE
);

// SPI pins
#define SPI_MOSI 11
#define SPI_MISO 13
#define SPI_SCK  12
#define SPI_CS   10

#define SPI_SPEED 1000000

// SX1276/SX1278 registers
#define REG_VERSION 0x42

SPIClass spi(FSPI);

uint8_t chipVersion = 0x00;
bool loraDetected = false;

uint8_t readRegister(uint8_t address) {

  spi.beginTransaction(
    SPISettings(SPI_SPEED, MSBFIRST, SPI_MODE0)
  );

  digitalWrite(SPI_CS, LOW);

  spi.transfer(address & 0x7F);
  uint8_t value = spi.transfer(0x00);

  digitalWrite(SPI_CS, HIGH);

  spi.endTransaction();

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

  sprintf(buffer, "VERSION: 0x%02X", chipVersion);
  oled.drawStr(0, 45, buffer);

  oled.drawStr(0, 60, "SX127x CHECK");

  oled.sendBuffer();
}

void setup() {

  Serial.begin(115200);

  // OLED
  Wire.begin(OLED_SDA, OLED_SCL);
  oled.begin();

  oled.clearBuffer();
  oled.setFont(u8g2_font_6x12_tf);
  oled.drawStr(0, 25, "LORA INITIALIZING");
  oled.sendBuffer();

  // CS
  pinMode(SPI_CS, OUTPUT);
  digitalWrite(SPI_CS, HIGH);

  // SPI
  spi.begin(
    SPI_SCK,
    SPI_MISO,
    SPI_MOSI,
    SPI_CS
  );

  delay(100);

  Serial.println("\nLoRa SX127x SPI Detection");

  // Read version register
  chipVersion = readRegister(REG_VERSION);

  Serial.printf(
    "SX127x Version Register: 0x%02X\n",
    chipVersion
  );

  // Typical SX1276/SX1278 version
  loraDetected = (chipVersion == 0x12);

  if (loraDetected) {
    Serial.println("LoRa module detected!");
  } else {
    Serial.println("LoRa module not detected.");
  }

  displayStatus();
}

void loop() {

  // Recheck periodically
  delay(2000);

  chipVersion = readRegister(REG_VERSION);
  loraDetected = (chipVersion == 0x12);

  Serial.printf(
    "LoRa Version: 0x%02X | %s\n",
    chipVersion,
    loraDetected ? "DETECTED" : "NOT DETECTED"
  );

  displayStatus();
}
