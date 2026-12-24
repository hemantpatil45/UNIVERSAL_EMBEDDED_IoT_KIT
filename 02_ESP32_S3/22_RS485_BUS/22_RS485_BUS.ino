
#include <Arduino.h>
#include <Wire.h>
#include <U8g2lib.h>

// OLED SH1106
#define OLED_SDA 8
#define OLED_SCL 9

U8G2_SH1106_128X64_NONAME_F_HW_I2C oled(
  U8G2_R0,
  U8X8_PIN_NONE
);

// RS485 connections
#define RS485_TX 17
#define RS485_RX 18
#define RS485_DE_RE 16

#define RS485_BAUD 9600

HardwareSerial RS485(1);

uint32_t txCount = 0;
uint32_t rxCount = 0;

String lastReceived = "Waiting...";
String lastStatus = "INITIALIZING";

unsigned long lastTX = 0;
unsigned long lastOLED = 0;

void setup() {

  // OLED initialization
  Wire.begin(OLED_SDA, OLED_SCL);
  oled.begin();

  oled.setFont(u8g2_font_6x10_tf);

  // RS485 control pin
  pinMode(RS485_DE_RE, OUTPUT);
  digitalWrite(RS485_DE_RE, LOW);

  // UART1 initialization
  RS485.begin(
    RS485_BAUD,
    SERIAL_8N1,
    RS485_RX,
    RS485_TX
  );

  lastStatus = "RS485 READY";
}

void loop() {

  // ---------------- TRANSMISSION ----------------

  if (millis() - lastTX >= 1000) {

    lastTX = millis();

    digitalWrite(RS485_DE_RE, HIGH);
    delayMicroseconds(100);

    RS485.println("ESP32-S3 RS485 TEST");

    RS485.flush();

    txCount++;

    delayMicroseconds(100);
    digitalWrite(RS485_DE_RE, LOW);

    lastStatus = "TRANSMITTED";
  }

  // ---------------- RECEPTION ----------------

  while (RS485.available()) {

    String received = RS485.readStringUntil('\n');

    received.trim();

    if (received.length() > 0) {

      rxCount++;
      lastReceived = received;
      lastStatus = "RX RECEIVED";
    }
  }

  // ---------------- OLED DISPLAY ----------------

  if (millis() - lastOLED >= 250) {

    lastOLED = millis();

    oled.clearBuffer();

    oled.drawStr(0, 9, "ESP32-S3 RS485");
    oled.drawHLine(0, 12, 128);

    oled.setCursor(0, 24);
    oled.print("BAUD: ");
    oled.print(RS485_BAUD);

    oled.setCursor(0, 36);
    oled.print("TX: ");
    oled.print(txCount);

    oled.setCursor(65, 36);
    oled.print("RX: ");
    oled.print(rxCount);

    oled.setCursor(0, 48);
    oled.print("STATUS:");
    oled.print(lastStatus);

    oled.setCursor(0, 62);
    oled.print("DATA:");
    oled.print(lastReceived.substring(0, 13));

    oled.sendBuffer();
  }
}
