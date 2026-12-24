#include <Adafruit_NeoPixel.h>

// --- UART PINS (ESP32-S3 to Module) ---
const int RX_PIN = 2; // ESP32-S3 RX connected to Module TX
const int TX_PIN = 1; // ESP32-S3 TX connected to Module RX

// --- ONBOARD RGB LED CONFIGURATION ---
// Most ESP32-S3 development boards use GPIO 48 for the onboard NeoPixel (WS2812)
// Check your specific board pinout if GPIO 48 does not light up.
#define RGB_PIN    48 
#define NUM_PIXELS 1

Adafruit_NeoPixel onboardLED(NUM_PIXELS, RGB_PIN, NEO_GRB + NEO_KHZ800);

void setup() {
  // 1. Start Serial Monitor for computer communication
  Serial.begin(115200);
  delay(1000);

  // 2. Start Hardware Serial 1 for module communication at 9600 baud 
  // (Change to 38400 or 115200 depending on your module's baud rate)
  Serial1.begin(9600, SERIAL_8N1, RX_PIN, TX_PIN);

  // 3. Initialize Onboard RGB LED
  onboardLED.begin();
  onboardLED.setBrightness(30); // Low brightness to prevent blinding (0-255)
  onboardLED.show(); // Turn off initially

  Serial.println("=========================================");
  Serial.println("ESP32-S3 UART & Onboard RGB LED Ready!");
  Serial.println("Type a message here and press Enter to send.");
  Serial.println("=========================================");
  
  // Flash Green briefly to show successful boot
  setLEDColor(0, 255, 0); 
  delay(500);
  setLEDColor(0, 0, 0);
}

void loop() {
  // 1. RECEIVE ROUTINE: Check if the module received data
  if (Serial1.available()) {
    char rxChar = Serial1.read();
    Serial.print(rxChar); // Print to computer Serial Monitor
    
    // Flash Blue briefly when data is RECEIVED
    setLEDColor(0, 0, 255);
    delay(2);
    setLEDColor(0, 0, 0);
  }

  // 2. TRANSMIT ROUTINE: Check if user typed anything in Serial Monitor
  if (Serial.available()) {
    char txChar = Serial.read();
    Serial1.write(txChar); // Send out via UART TX
    
    // Flash Red briefly when data is SENT
    setLEDColor(255, 0, 0);
    delay(2);
    setLEDColor(0, 0, 0);
  }
}

// Helper function to update the onboard NeoPixel color
void setLEDColor(uint8_t r, uint8_t g, uint8_t b) {
  onboardLED.setPixelColor(0, onboardLED.Color(r, g, b));
  onboardLED.show();
}