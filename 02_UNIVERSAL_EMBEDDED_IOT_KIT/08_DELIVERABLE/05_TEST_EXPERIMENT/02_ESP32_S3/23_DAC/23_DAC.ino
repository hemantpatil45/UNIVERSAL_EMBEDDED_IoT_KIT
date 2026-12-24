#include <Wire.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>

#define SCREEN_WIDTH   128
#define SCREEN_HEIGHT  64
#define OLED_RESET     -1
#define SCREEN_ADDRESS 0x3C

#define SDA_PIN        8
#define SCL_PIN        9

#define DAC_CS_PIN     10
#define DAC_MOSI_PIN   11
#define DAC_SCK_PIN    12

#define DAC_MAX_VAL    4095
#define DAC_VREF_VOLT  3.3f
#define STEP_DELAY_MS  250
#define DAC_STEP       256

Adafruit_SH1106G display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

unsigned long lastStepTime = 0;
uint16_t dacCode = 0;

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
  printCentered("ESP32-S3 SPI DAC", 32, 1);
  printCentered("Experiment", 49, 1);

  display.display();
  delay(2500);
}

void writeSpiDac12Bit(uint16_t value) {
  if (value > DAC_MAX_VAL) {
    value = DAC_MAX_VAL;
  }

  // MCP4921/MCP4821 style 16-bit frame: [0][BUF=0][GA=1(1x)][SHDN=1(active)] + 12-bit data
  uint16_t spiFrame = 0x3000 | (value & 0x0FFF);

  SPI.beginTransaction(SPISettings(1000000, MSBFIRST, SPI_MODE0));
  digitalWrite(DAC_CS_PIN, LOW);
  SPI.transfer16(spiFrame);
  digitalWrite(DAC_CS_PIN, HIGH);
  SPI.endTransaction();
}

void updateDacScreen(uint16_t value) {
  float voltage = ((float)value / (float)DAC_MAX_VAL) * DAC_VREF_VOLT;

  display.clearDisplay();
  display.setTextColor(SH110X_WHITE);

  printCentered("ESP32-S3 SPI DAC", 2, 1);
  display.drawLine(8, 13, 120, 13, SH110X_WHITE);

  display.setTextSize(1);
  display.setCursor(4, 18);
  display.print("Code : ");
  display.print(value);
  display.print(" / ");
  display.println(DAC_MAX_VAL);

  display.setCursor(4, 30);
  display.print("Volt : ");
  display.print(voltage, 2);
  display.println(" V");

  display.setCursor(4, 42);
  display.print("CS   : GPIO");
  display.println(DAC_CS_PIN);

  display.setCursor(4, 54);
  display.println("Mode : Ramp Output");

  display.display();
}

void setup() {
  Serial.begin(9600);

  Wire.begin(SDA_PIN, SCL_PIN);

  pinMode(DAC_CS_PIN, OUTPUT);
  digitalWrite(DAC_CS_PIN, HIGH);
  SPI.begin(DAC_SCK_PIN, -1, DAC_MOSI_PIN, DAC_CS_PIN);

  if (!display.begin(SCREEN_ADDRESS, true)) {
    Serial.println("OLED initialization failed!");
    while (1) {
      delay(100);
    }
  }

  display.clearDisplay();
  display.display();

  welcomeScreen();
  writeSpiDac12Bit(dacCode);
  updateDacScreen(dacCode);
  lastStepTime = millis();
}

void loop() {
  if (millis() - lastStepTime >= STEP_DELAY_MS) {
    lastStepTime = millis();

    writeSpiDac12Bit(dacCode);
    updateDacScreen(dacCode);

    float voltage = ((float)dacCode / (float)DAC_MAX_VAL) * DAC_VREF_VOLT;
    Serial.print("DAC Code: ");
    Serial.print(dacCode);
    Serial.print(" | Voltage: ");
    Serial.print(voltage, 2);
    Serial.println(" V");

    if (dacCode + DAC_STEP <= DAC_MAX_VAL) {
      dacCode += DAC_STEP;
    } else {
      dacCode = 0;
    }
  }
}