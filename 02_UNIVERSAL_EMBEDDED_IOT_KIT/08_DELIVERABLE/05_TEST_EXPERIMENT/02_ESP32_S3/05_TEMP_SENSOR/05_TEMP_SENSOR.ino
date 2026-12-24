#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>
#include <Adafruit_NeoPixel.h>

// --- OLED CONFIGURATION (SH1106 1.3") ---
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1      
#define SCREEN_ADDRESS 0x3C 
Adafruit_SH1106G display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// --- LM35 SENSOR PIN ---
// Use an ADC-capable pin on the ESP32-S3 (e.g., GPIO 4)
const int LM35_PIN = 4; 

// --- ONBOARD RGB LED CONFIGURATION ---
#define RGB_PIN    48 
#define NUM_PIXELS 1
Adafruit_NeoPixel onboardLED(NUM_PIXELS, RGB_PIN, NEO_GRB + NEO_KHZ800);

// ESP32-S3 ADC specs: 12-bit resolution (0-4095) and ~3.3V reference voltage
// Note: ESP32-S3 ADCs can be slightly non-linear near 0V and 3.3V; 
// using analogReadMilliVolts() provides built-in hardware calibration for accuracy.

void setup() {
  // 1. Initialize PC Serial Monitor
  Serial.begin(115200);
  delay(1000);

  // 2. Initialize Onboard RGB LED
  onboardLED.begin();
  onboardLED.setBrightness(30);
  onboardLED.setPixelColor(0, onboardLED.Color(0, 255, 0)); // Green = Ready
  onboardLED.show();

  // 3. Initialize I2C with custom pins for OLED (SDA = 8, SCL = 9)
  Wire.begin(8, 9);

  // 4. Initialize the OLED display
  if (!display.begin(SCREEN_ADDRESS, true)) {
    Serial.println(F("SH1106 allocation failed. Check wiring!"));
    for (;;);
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

  Serial.println("\n--- AKADEMIKA LAB SOLUTIONS ---");
  Serial.println("LM35 Temperature Sensor Initialized.");
}

void loop() {
  // 1. Read calibrated millivolts directly from the ESP32-S3 ADC pin
  // (LM35 outputs 10mV per degree Celsius, e.g., 250mV = 25.0 °C)
  uint32_t mVolt = analogReadMilliVolts(LM35_PIN);

  // 2. Convert millivolts to Temperature in Celsius
  float temperatureC = mVolt / 10.0;
  float temperatureF = (temperatureC * 9.0 / 5.0) + 32.0;

  // Print values to Serial Monitor for debugging
  Serial.print("Voltage: "); Serial.print(mVolt); Serial.print(" mV | ");
  Serial.print("Temp: "); Serial.print(temperatureC, 2); Serial.println(" *C");

  // 3. Update OLED Dashboard
  drawDashboard(temperatureC, temperatureF, mVolt);

  delay(1000); // Update every 1 second
}

// --- DASHBOARD RENDER FUNCTION ---
void drawDashboard(float tempC, float tempF, uint32_t mv) {
  display.clearDisplay();
  
  // 1. Header Title
  display.setCursor(5, 2);
  display.println(F("AKADEMIKA LAB SOLUTIONS"));
  display.drawLine(0, 12, 128, 12, SH110X_WHITE);

  // 2. Subheader
  display.setCursor(0, 16);
  display.println(F("LM35 TEMPERATURE SENSOR"));
  display.drawLine(0, 26, 128, 26, SH110X_WHITE);

  // 3. Live Temperature Display (Large or clear text layout)
  display.setCursor(0, 31);
  display.setTextSize(1);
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