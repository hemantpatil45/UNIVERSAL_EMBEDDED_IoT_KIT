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

SPIClass spi(FSPI);

uint8_t txData[] = {
  0x00, 0xFF, 0xAA, 0x55,
  0x12, 0x34, 0x56, 0x78,
  0xDE, 0xAD, 0xBE, 0xEF
};

uint8_t rxData[sizeof(txData)];

uint32_t passCount = 0;
uint32_t failCount = 0;

void updateOLED(bool pass) {

  oled.clearBuffer();
  oled.setFont(u8g2_font_6x12_tf);

  oled.drawStr(0, 12, "ESP32 SPI LOOPBACK");

  oled.drawStr(0, 27,
               pass ? "STATUS: PASS" : "STATUS: FAIL");

  char buf[30];

  sprintf(buf, "PASS: %lu",
          (unsigned long)passCount);
  oled.drawStr(0, 43, buf);

  sprintf(buf, "FAIL: %lu",
          (unsigned long)failCount);
  oled.drawStr(0, 58, buf);

  oled.sendBuffer();
}

void setup() {

  Serial.begin(115200);

  // Initialize OLED
  Wire.begin(OLED_SDA, OLED_SCL);
  oled.begin();

  oled.clearBuffer();
  oled.setFont(u8g2_font_6x12_tf);
  oled.drawStr(0, 20, "SPI SELF TEST");
  oled.drawStr(0, 40, "INITIALIZING...");
  oled.sendBuffer();

  // SPI CS
  pinMode(SPI_CS, OUTPUT);
  digitalWrite(SPI_CS, HIGH);

  // Initialize SPI
  spi.begin(
    SPI_SCK,
    SPI_MISO,
    SPI_MOSI,
    SPI_CS
  );

  Serial.println("SPI LOOPBACK TEST");
  Serial.println("MOSI GPIO11");
  Serial.println("MISO GPIO12");
  Serial.println("SCK GPIO13");
  Serial.println("CS GPIO10");
  Serial.println("Connect MOSI to MISO");
}

void loop() {

  memset(rxData, 0, sizeof(rxData));

  digitalWrite(SPI_CS, LOW);

  spi.beginTransaction(
    SPISettings(SPI_SPEED, MSBFIRST, SPI_MODE0)
  );

  spi.transferBytes(
    txData,
    rxData,
    sizeof(txData)
  );

  spi.endTransaction();

  digitalWrite(SPI_CS, HIGH);

  bool pass = true;

  Serial.println("\nTX       RX       RESULT");

  for (int i = 0; i < sizeof(txData); i++) {

    Serial.printf(
      "0x%02X   0x%02X   ",
      txData[i],
      rxData[i]
    );

    if (txData[i] == rxData[i]) {
      Serial.println("PASS");
    }
    else {
      Serial.println("FAIL");
      pass = false;
    }
  }

  if (pass) {
    passCount++;
    Serial.println("SPI TEST PASSED");
  }
  else {
    failCount++;
    Serial.println("SPI TEST FAILED");
  }

  updateOLED(pass);

  delay(1000);
}
