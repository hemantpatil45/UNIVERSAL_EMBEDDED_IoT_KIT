#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>

// --- OLED CONFIGURATION (SH1106 1.3") ---
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define SCREEN_ADDRESS 0x3C
Adafruit_SH1106G display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// --- LM35 SENSOR PIN ---
const int LM35_PIN = A0;

// Uno R4 ADC reference voltage in millivolts (5V logic)
const float VREF_MV = 5000.0;

void drawDashboard(float tempC, float tempF, uint32_t mv);

uint32_t readUnoR4MilliVolts(int pin) {
  int raw = analogRead(pin);
  int maxAdc = (1 << 10) - 1; // Default 10-bit ADC (0-1023) on Uno R4
  return (uint32_t)((raw / (float)maxAdc) * VREF_MV);
}

void setup() {
  // 1. Initialize PC Serial Monitor at 9600 baud
  Serial.begin(9600);
  delay(1000);

  // 2. Initialize hardware I2C on Arduino Uno R4 (SDA = A4/SDA, SCL = A5/SCL)
  Wire.begin();

  // 3. Initialize the OLED display
  if (!display.begin(SCREEN_ADDRESS, true)) {
    Serial.println(F("SH1106 allocation failed. Check wiring!"));
    for (;;) {}
  }

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SH110X_WHITE);

  // --- WELCOME SPLASH SCREEN ---
  display.clearDisplay();
  display.setCursor(14, 10);
  display.println(F("AKADEMIKA LAB"));
  display.setCursor(20, 25);
  display.println(F("SOLUTIONS"));
  display.setCursor(10, 45);
  display.println(F("LM35 Sensor Ready..."));
  display.display();
  delay(2000);

  Serial.println(F("\n--- AKADEMIKA LAB SOLUTIONS ---"));
  Serial.println(F("LM35 Temperature Sensor Initialized."));
}

void loop() {
  // 1. Read millivolts from LM35 on A0 (10mV per deg C, e.g., 250mV = 25.0 C)
  uint32_t mVolt = readUnoR4MilliVolts(LM35_PIN);

  // 2. Convert millivolts to Temperature in Celsius and Fahrenheit
  float temperatureC = mVolt / 10.0;
  float temperatureF = (temperatureC * 9.0 / 5.0) + 32.0;

  // Print values to Serial Monitor for debugging
  Serial.print(F("Voltage: "));
  Serial.print(mVolt);
  Serial.print(F(" mV | "));
  Serial.print(F("Temp: "));
  Serial.print(temperatureC, 2);
  Serial.println(F(" *C"));

  // 3. Update OLED Dashboard
  drawDashboard(temperatureC, temperatureF, mVolt);

  delay(1000); // Update every 1 second
}

// --- DASHBOARD RENDER FUNCTION ---
void drawDashboard(float tempC, float tempF, uint32_t mv) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SH110X_WHITE);

  // 1. Header Title
  display.setCursor(5, 2);
  display.println(F("AKADEMIKA LAB SOLUTIONS"));
  display.drawLine(0, 12, 128, 12, SH110X_WHITE);

  // 2. Subheader
  display.setCursor(0, 16);
  display.println(F("LM35 TEMPERATURE SENSOR"));
  display.drawLine(0, 26, 128, 26, SH110X_WHITE);

  // 3. Live Temperature Display
  display.setCursor(0, 31);
  display.print(F("Temp: "));
  display.print(tempC, 1);
  display.println(F(" C"));

  display.setCursor(0, 43);
  display.print(F("Temp: "));
  display.print(tempF, 1);
  display.println(F(" F"));

  // 4. Raw Voltage Info at Bottom
  display.setCursor(0, 55);
  display.print(F("Raw: "));
  display.print(mv);
  display.println(F(" mV"));

  display.display();
}