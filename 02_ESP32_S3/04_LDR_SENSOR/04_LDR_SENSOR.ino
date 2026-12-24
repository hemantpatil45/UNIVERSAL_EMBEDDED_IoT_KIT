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

// --- LDR SENSOR PIN ---
// Kept on GPIO 4 (same pin as previous LM35 setup)
const int LDR_PIN = 4; 

// --- ONBOARD RGB LED CONFIGURATION ---
#define RGB_PIN    48 
#define NUM_PIXELS 1
Adafruit_NeoPixel onboardLED(NUM_PIXELS, RGB_PIN, NEO_GRB + NEO_KHZ800);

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
  display.println(F("LDR Sensor Ready..."));
  display.display();
  delay(2000);

  Serial.println("\n--- AKADEMIKA LAB SOLUTIONS ---");
  Serial.println("LDR Light Sensor Initialized.");
}

void loop() {
  // 1. Read calibrated millivolts directly from the LDR module pin
  uint32_t mVolt = analogReadMilliVolts(LDR_PIN);

  // 2. Convert millivolts to a Light Percentage (0% to 100%)
  // Assuming a standard 0 to 3300 mV ADC range
  float lightPercent = (mVolt / 3300.0) * 100.0;
  if (lightPercent > 100.0) lightPercent = 100.0;

  // Print values to Serial Monitor for debugging
  Serial.print("Voltage: "); Serial.print(mVolt); Serial.print(" mV | ");
  Serial.print("Light: "); Serial.print(lightPercent, 1); Serial.println(" %");

  // 3. Update OLED Dashboard
  drawDashboard(lightPercent, mVolt);

  delay(1000); // Update every 1 second
}

// --- DASHBOARD RENDER FUNCTION ---
void drawDashboard(float lightPct, uint32_t mv) {
  display.clearDisplay();
  
  // 1. Header Title
  display.setCursor(5, 2);
  display.println(F("AKADEMIKA LAB SOLUTIONS"));
  display.drawLine(0, 12, 128, 12, SH110X_WHITE);

  // 2. Subheader
  display.setCursor(0, 16);
  display.println(F("LDR LIGHT SENSOR"));
  display.drawLine(0, 26, 128, 26, SH110X_WHITE);

  // 3. Live Light Intensity Display
  display.setCursor(0, 31);
  display.setTextSize(1);
  display.print(F("Intensity: "));
  display.print(lightPct, 1);
  display.println(F(" %"));

  // Status Category
  display.setCursor(0, 43);
  display.print(F("Status: "));
  if (lightPct < 30.0) {
    display.println(F("Dark / Night"));
  } else if (lightPct < 70.0) {
    display.println(F("Moderate Light"));
  } else {
    display.println(F("Bright / Direct"));
  }

  // 4. Raw Voltage Info at Bottom
  display.setCursor(0, 55);
  display.print(F("Raw: "));
  display.print(mv);
  display.println(F(" mV"));

  display.display();
}