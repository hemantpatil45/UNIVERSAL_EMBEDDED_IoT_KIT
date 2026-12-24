#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>
#include <Adafruit_NeoPixel.h>
#include <TinyGPS++.h>

// --- OLED CONFIGURATION (SH1106 1.3") ---
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1      
#define SCREEN_ADDRESS 0x3C 
Adafruit_SH1106G display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// --- UART 2: GPS MODULE PINS ---
const int GPS_RX = 4; // ESP32-S3 RX2 connected to GPS TX
const int GPS_TX = 5; // ESP32-S3 TX2 connected to GPS RX (optional)

TinyGPSPlus gps; // GPS parser object

// --- ONBOARD RGB LED CONFIGURATION ---
#define RGB_PIN    48 
#define NUM_PIXELS 1
Adafruit_NeoPixel onboardLED(NUM_PIXELS, RGB_PIN, NEO_GRB + NEO_KHZ800);

unsigned long lastGPSUpdate = 0;

void setup() {
  // 1. Initialize PC Serial Monitor
  Serial.begin(115200);
  delay(1000);

  // 2. Initialize Onboard RGB LED
  onboardLED.begin();
  onboardLED.setBrightness(30);
  setLEDColor(255, 165, 0); // Orange = Booting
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
  
  // --- SHOW WELCOME SPLASH SCREEN ---
  display.clearDisplay();
  display.setCursor(14, 10);
  display.println(F("AKADEMIKA LAB"));
  display.setCursor(20, 25);
  display.println(F("SOLUTIONS"));
  display.setCursor(10, 45);
  display.println(F("Initializing GPS..."));
  display.display();
  delay(2000);

  // 5. Initialize Serial2 for GPS Module at 9600 baud
  Serial2.begin(9600, SERIAL_8N1, GPS_RX, GPS_TX);
  delay(1000);

  // Success state: Solid Green LED
  setLEDColor(0, 255, 0); 
  
  Serial.println("\n[Success] Akademika Lab Solutions GPS Dashboard is live!");
}

void loop() {
  // 1. Read incoming GPS data from Serial2
  while (Serial2.available()) {
    gps.encode(Serial2.read());
  }

  // 2. Refresh OLED dashboard every 1 second with live GPS data
  if (millis() - lastGPSUpdate > 1000) {
    lastGPSUpdate = millis();
    drawDashboard();
  }
}

// --- DASHBOARD RENDER FUNCTION ---
void drawDashboard() {
  display.clearDisplay();
  
  // Header Title
  display.setCursor(5, 2);
  display.println(F("AKADEMIKA LAB SOLUTIONS"));
  display.drawLine(0, 12, 128, 12, SH110X_WHITE);

  // Status Subheader
  display.setCursor(0, 16);
  display.println(F("GPS TRACKER SYSTEM"));
  display.drawLine(0, 26, 128, 26, SH110X_WHITE);

  // GPS Data Section
  display.setCursor(0, 32);
  
  if (gps.location.isValid()) {
    display.print(F("Lat: ")); display.println(gps.location.lat(), 4);
    display.setCursor(0, 44);
    display.print(F("Lng: ")); display.println(gps.location.lng(), 4);
    display.setCursor(0, 56);
    display.print(F("Sats: ")); display.print(gps.satellites.value());
  } else {
    display.println(F("Status: Searching Fix..."));
    display.setCursor(0, 44);
    display.print(F("Satellites: ")); display.print(gps.satellites.value());
    display.setCursor(0, 56);
    display.print(F("Time: ")); 
    if (gps.time.isValid()) {
      display.print(gps.time.hour()); display.print(":");
      display.print(gps.time.minute());
    } else {
      display.print(F("Acquiring..."));
    }
  }
  
  display.display();
}

// --- HELPER FUNCTION FOR RGB LED ---
void setLEDColor(uint8_t r, uint8_t g, uint8_t b) {
  onboardLED.setPixelColor(0, onboardLED.Color(r, g, b));
  onboardLED.show();
}