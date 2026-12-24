#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>

#define SCREEN_WIDTH     128
#define SCREEN_HEIGHT    64
#define OLED_RESET       -1
#define SCREEN_ADDRESS   0x3C

#define SDA_PIN          8
#define SCL_PIN          9

#define ADC_PIN          1
#define ADC_MAX_VAL      4095
#define ADC_VREF_VOLT    3.3f
#define SAMPLE_DELAY_MS  500

Adafruit_SH1106G display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

unsigned long lastSampleTime = 0;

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
  printCentered("ESP32-S3 ADC", 32, 1);
  printCentered("Experiment", 49, 1);

  display.display();
  delay(2500);
}

void updateAdcScreen(uint16_t rawVal, float voltage) {
  display.clearDisplay();
  display.setTextColor(SH110X_WHITE);

  printCentered("ESP32-S3 ADC", 2, 1);
  display.drawLine(8, 13, 120, 13, SH110X_WHITE);

  display.setTextSize(1);
  display.setCursor(4, 18);
  display.print("Pin  : GPIO");
  display.println(ADC_PIN);

  display.setCursor(4, 30);
  display.print("Raw  : ");
  display.print(rawVal);
  display.print(" / ");
  display.println(ADC_MAX_VAL);

  display.setCursor(4, 42);
  display.print("Volt : ");
  display.print(voltage, 2);
  display.println(" V");

  display.setCursor(4, 54);
  display.println("Res  : 12-bit");

  display.display();
}

void setup() {
  Serial.begin(9600);

  Wire.begin(SDA_PIN, SCL_PIN);

  analogReadResolution(12);
  analogSetPinAttenuation(ADC_PIN, ADC_11db);

  if (!display.begin(SCREEN_ADDRESS, true)) {
    Serial.println("OLED initialization failed!");
    while (1) {
      delay(100);
    }
  }

  display.clearDisplay();
  display.display();

  welcomeScreen();
  lastSampleTime = millis();
}

void loop() {
  if (millis() - lastSampleTime >= SAMPLE_DELAY_MS) {
    lastSampleTime = millis();

    uint16_t rawVal = (uint16_t)analogRead(ADC_PIN);
    float voltage = ((float)rawVal / (float)ADC_MAX_VAL) * ADC_VREF_VOLT;

    updateAdcScreen(rawVal, voltage);

    Serial.print("ADC Raw: ");
    Serial.print(rawVal);
    Serial.print(" | Voltage: ");
    Serial.print(voltage, 2);
    Serial.println(" V");
  }
}