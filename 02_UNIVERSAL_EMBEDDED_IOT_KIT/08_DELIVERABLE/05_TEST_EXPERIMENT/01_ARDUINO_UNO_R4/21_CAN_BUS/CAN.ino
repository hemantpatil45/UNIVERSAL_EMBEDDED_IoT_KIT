
#include <Arduino.h>
#include <Wire.h>
#include <U8g2lib.h>
#include "driver/twai.h"

// ---------- OLED ----------
#define OLED_SDA 8
#define OLED_SCL 9

U8G2_SH1106_128X64_NONAME_F_HW_I2C oled(
  U8G2_R0,
  U8X8_PIN_NONE
);

// ---------- CAN PINS ----------
#define CAN_TX 18
#define CAN_RX 17

// ---------- TEST SETTINGS ----------
#define CAN_BITRATE_500K 1

uint32_t txSuccess = 0;
uint32_t txFailed = 0;
uint32_t rxCount = 0;

bool driverOK = false;
bool canStarted = false;

void showScreen(const char *line1,
                const char *line2,
                const char *line3,
                const char *line4) {
  oled.clearBuffer();
  oled.setFont(u8g2_font_6x12_tf);

  oled.drawStr(0, 12, line1);
  oled.drawStr(0, 26, line2);
  oled.drawStr(0, 40, line3);
  oled.drawStr(0, 54, line4);

  oled.sendBuffer();
}

void setup() {
  Serial.begin(115200);

  Wire.begin(OLED_SDA, OLED_SCL);
  oled.begin();

  showScreen("SN65HVD230 TEST",
             "Initializing...",
             "",
             "");

  delay(1000);

  // TWAI general configuration
  twai_general_config_t g_config =
    TWAI_GENERAL_CONFIG_DEFAULT(
      (gpio_num_t)CAN_TX,
      (gpio_num_t)CAN_RX,
      TWAI_MODE_NO_ACK
    );

  // CAN timing: 500 kbps
  twai_timing_config_t t_config =
    TWAI_TIMING_CONFIG_500KBITS();

  // Accept all CAN messages
  twai_filter_config_t f_config =
    TWAI_FILTER_CONFIG_ACCEPT_ALL();

  // Install driver
  esp_err_t result = twai_driver_install(
    &g_config,
    &t_config,
    &f_config
  );

  if (result != ESP_OK) {
    showScreen("DRIVER INSTALL",
               "FAILED",
               "Check pins/core",
               "");
    return;
  }

  driverOK = true;

  // Enable TX success and bus error alerts
  twai_reconfigure_alerts(
    TWAI_ALERT_TX_SUCCESS |
    TWAI_ALERT_BUS_ERROR |
    TWAI_ALERT_TX_FAILED,
    NULL
  );

  showScreen("DRIVER INSTALLED",
             "Starting CAN...",
             "",
             "");

  delay(1000);

  result = twai_start();

  if (result != ESP_OK) {
    showScreen("CAN START FAILED",
               "Check driver",
               "",
               "");
    return;
  }

  canStarted = true;

  showScreen("CAN STARTED",
             "500 kbps",
             "TX GPIO17",
             "RX GPIO18");

  delay(1500);
}

void loop() {
  if (!driverOK || !canStarted) {
    delay(500);
    return;
  }

  // Send test CAN frame
  twai_message_t message = {};

  message.identifier = 0x123;
  message.extd = 0;
  message.rtr = 0;
  message.data_length_code = 8;

  message.data[0] = 0x11;
  message.data[1] = 0x22;
  message.data[2] = 0x33;
  message.data[3] = 0x44;
  message.data[4] = 0x55;
  message.data[5] = 0x66;
  message.data[6] = 0x77;
  message.data[7] = 0x88;

  esp_err_t result = twai_transmit(
    &message,
    pdMS_TO_TICKS(100)
  );

  if (result != ESP_OK) {
    txFailed++;
  }

  // Read CAN driver alerts
  uint32_t alerts = 0;

  if (twai_read_alerts(&alerts, 0) == ESP_OK) {
    if (alerts & TWAI_ALERT_TX_SUCCESS) {
      txSuccess++;
    }

    if (alerts & TWAI_ALERT_TX_FAILED) {
      txFailed++;
    }
  }

  // Read received frames, if any
  twai_message_t received;

  while (twai_receive(&received, 0) == ESP_OK) {
    rxCount++;
  }

  // Display status
  oled.clearBuffer();
  oled.setFont(u8g2_font_6x12_tf);

  oled.drawStr(0, 11, "SN65HVD230 TEST");

  oled.setCursor(0, 25);
  oled.print("Driver: ");
  oled.print(driverOK ? "OK" : "FAIL");

  oled.setCursor(0, 37);
  oled.print("CAN: ");
  oled.print(canStarted ? "STARTED" : "STOP");

  oled.setCursor(0, 49);
  oled.print("TX OK: ");
  oled.print(txSuccess);

  oled.setCursor(0, 61);
  oled.print("RX: ");
  oled.print(rxCount);

  oled.sendBuffer();

  Serial.print("TX success: ");
  Serial.print(txSuccess);
  Serial.print(" | TX failed: ");
  Serial.print(txFailed);
  Serial.print(" | RX: ");
  Serial.println(rxCount);

  delay(500);
}
