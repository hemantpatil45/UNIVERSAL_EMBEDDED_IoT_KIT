#include <Arduino.h>
#include <Wire.h>
#include <U8g2lib.h>
#include "driver/twai.h"

// ==========================================
// OLED CONFIGURATION
// ==========================================

#define OLED_SDA 8
#define OLED_SCL 9

U8G2_SH1106_128X64_NONAME_F_HW_I2C oled(
  U8G2_R0,
  U8X8_PIN_NONE
);

// ==========================================
// CAN CONFIGURATION
// ==========================================

#define CAN_TX 18
#define CAN_RX 17

#define CAN_INTERVAL_MS 100

// ==========================================
// COUNTERS & STATE
// ==========================================

uint32_t txQueued = 0;
uint32_t txSuccess = 0;
uint32_t txFailed = 0;
uint32_t rxSuccess = 0;
uint32_t busErrors = 0;

uint32_t frameNumber = 0;

bool driverOK = false;
bool canStarted = false;
bool busOff = false;

uint32_t lastTxTime = 0;
uint32_t lastDisplayTime = 0;
uint32_t lastSerialTime = 0;

// ==========================================
// OLED DISPLAY
// ==========================================

void showScreen() {

  oled.clearBuffer();
  oled.setFont(u8g2_font_6x12_tf);

  oled.drawStr(0, 10, "SN65HVD230 LOOPBACK");

  oled.setCursor(0, 23);
  oled.print("DRV:");
  oled.print(driverOK ? "OK" : "FAIL");
  oled.print(" CAN:");
  oled.print(busOff ? "BOFF" : canStarted ? "RUN" : "STOP");

  oled.setCursor(0, 35);
  oled.print("TX OK: ");
  oled.print(txSuccess);

  oled.setCursor(0, 47);
  oled.print("RX OK: ");
  oled.print(rxSuccess);

  oled.setCursor(0, 59);
  oled.print("TX ERR: ");
  oled.print(txFailed);

  oled.sendBuffer();
}

// ==========================================
// TRANSMIT CAN FRAME (SELF-RECEPTION)
// ==========================================

void transmitCAN() {

  twai_message_t message = {};

  message.identifier = 0x123;
  message.extd = 0;
  message.rtr = 0;
  message.data_length_code = 8;

  // Enable loopback / self-reception for single-board test
  message.self = 1;

  // Changing frame counter
  message.data[0] = (frameNumber >> 24) & 0xFF;
  message.data[1] = (frameNumber >> 16) & 0xFF;
  message.data[2] = (frameNumber >> 8) & 0xFF;
  message.data[3] = frameNumber & 0xFF;

  message.data[4] = 0x55;
  message.data[5] = 0x66;
  message.data[6] = 0x77;
  message.data[7] = 0x88;

  esp_err_t result = twai_transmit(
    &message,
    pdMS_TO_TICKS(20)
  );

  if (result == ESP_OK) {
    txQueued++;
    frameNumber++;
  } else {
    txFailed++;
    Serial.printf("TRANSMIT REQUEST FAILED: %d\n", result);
  }
}

// ==========================================
// RECEIVE LOOPBACK FRAMES
// ==========================================

void receiveCAN() {

  twai_message_t rx_msg = {};

  while (twai_receive(&rx_msg, 0) == ESP_OK) {
    rxSuccess++;
  }
}

// ==========================================
// READ CAN ALERTS
// ==========================================

void readAlerts() {

  uint32_t alerts = 0;

  if (twai_read_alerts(&alerts, 0) != ESP_OK) {
    return;
  }

  if (alerts & TWAI_ALERT_TX_SUCCESS) {
    txSuccess++;
  }

  if (alerts & TWAI_ALERT_TX_FAILED) {
    txFailed++;
  }

  if (alerts & TWAI_ALERT_BUS_ERROR) {
    busErrors++;
  }

  if (alerts & TWAI_ALERT_BUS_OFF) {
    busOff = true;
    Serial.println("WARNING: CAN BUS OFF - INITIATING RECOVERY");
    twai_initiate_recovery();
  }

  if (alerts & TWAI_ALERT_BUS_RECOVERED) {
    busOff = false;
    canStarted = false;
    Serial.println("CAN BUS RECOVERED - RESTARTING TWAI");
    if (twai_start() == ESP_OK) {
      canStarted = true;
    }
  }
}

// ==========================================
// TWAI STATUS
// ==========================================

void printCANStatus() {

  twai_status_info_t status = {};

  esp_err_t result = twai_get_status_info(&status);

  if (result != ESP_OK) {
    Serial.println("STATUS READ ERROR");
    return;
  }

  Serial.println("---------- CAN STATUS ----------");
  Serial.printf("State             : %d\n", status.state);
  Serial.printf("TX Error Counter  : %lu\n", (unsigned long)status.tx_error_counter);
  Serial.printf("RX Error Counter  : %lu\n", (unsigned long)status.rx_error_counter);
  Serial.printf("TX Failed Count   : %lu\n", (unsigned long)status.tx_failed_count);
  Serial.printf("Bus Error Count   : %lu\n", (unsigned long)status.bus_error_count);
  Serial.println("--------------------------------");
}

// ==========================================
// SETUP
// ==========================================

void setup() {

  Serial.begin(115200);

  Wire.begin(OLED_SDA, OLED_SCL);

  oled.begin();
  oled.clearBuffer();
  oled.setFont(u8g2_font_6x12_tf);
  oled.drawStr(0, 15, "CAN LOOPBACK TEST");
  oled.drawStr(0, 32, "Initializing...");
  oled.sendBuffer();

  delay(1000);

  // TWAI GENERAL CONFIGURATION
  twai_general_config_t g_config =
    TWAI_GENERAL_CONFIG_DEFAULT(
      (gpio_num_t)CAN_TX,
      (gpio_num_t)CAN_RX,
      TWAI_MODE_NO_ACK
    );

  // 500 KBPS
  twai_timing_config_t t_config =
    TWAI_TIMING_CONFIG_500KBITS();

  // ACCEPT ALL FRAMES
  twai_filter_config_t f_config =
    TWAI_FILTER_CONFIG_ACCEPT_ALL();

  // INSTALL DRIVER
  esp_err_t result = twai_driver_install(
    &g_config,
    &t_config,
    &f_config
  );

  if (result != ESP_OK) {
    Serial.printf("DRIVER INSTALL FAILED: %d\n", result);
    oled.clearBuffer();
    oled.drawStr(0, 20, "DRIVER FAILED");
    oled.sendBuffer();
    return;
  }

  driverOK = true;

  // ENABLE ALERTS
  result = twai_reconfigure_alerts(
    TWAI_ALERT_TX_SUCCESS |
    TWAI_ALERT_TX_FAILED |
    TWAI_ALERT_BUS_ERROR |
    TWAI_ALERT_BUS_OFF |
    TWAI_ALERT_BUS_RECOVERED,
    NULL
  );

  if (result != ESP_OK) {
    Serial.println("ALERT CONFIG FAILED");
    return;
  }

  // START CAN
  result = twai_start();

  if (result != ESP_OK) {
    Serial.printf("CAN START FAILED: %d\n", result);
    return;
  }

  canStarted = true;

  Serial.println();
  Serial.println("==================================");
  Serial.println(" ESP32-S3 + SN65HVD230 LOOPBACK");
  Serial.println("==================================");
  Serial.println("TX GPIO       : 18");
  Serial.println("RX GPIO       : 17");
  Serial.println("BITRATE       : 500 KBPS");
  Serial.println("CAN ID        : 0x123");
  Serial.println("DLC           : 8");
  Serial.println("MODE          : NO ACK + SELF RX");
  Serial.println("TX INTERVAL   : 100 ms");
  Serial.println("==================================");

  showScreen();
}

// ==========================================
// MAIN LOOP
// ==========================================

void loop() {

  if (!driverOK) {
    delay(500);
    return;
  }

  readAlerts();

  if (canStarted && !busOff) {
    receiveCAN();

    if (millis() - lastTxTime >= CAN_INTERVAL_MS) {
      lastTxTime = millis();
      transmitCAN();
    }
  }

  if (millis() - lastDisplayTime >= 250) {
    lastDisplayTime = millis();
    showScreen();
  }

  if (millis() - lastSerialTime >= 1000) {
    lastSerialTime = millis();

    Serial.println();
    Serial.println("========= LIVE CAN DATA =========");
    Serial.printf("TX QUEUED  : %lu\n", (unsigned long)txQueued);
    Serial.printf("TX SUCCESS : %lu\n", (unsigned long)txSuccess);
    Serial.printf("RX SUCCESS : %lu\n", (unsigned long)rxSuccess);
    Serial.printf("TX FAILED  : %lu\n", (unsigned long)txFailed);
    Serial.printf("BUS ERRORS : %lu\n", (unsigned long)busErrors);

    printCANStatus();
  }

  delay(1);
}