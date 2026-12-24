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

// --- UART PINS (ESP32-S3 to ESP-01) ---
const int RX_PIN = 2; // ESP32-S3 RX connected to ESP-01 TX
const int TX_PIN = 1; // ESP32-S3 TX connected to ESP-01 RX

// --- ONBOARD RGB LED CONFIGURATION ---
#define RGB_PIN    48 
#define NUM_PIXELS 1
Adafruit_NeoPixel onboardLED(NUM_PIXELS, RGB_PIN, NEO_GRB + NEO_KHZ800);

// --- NEW WIFI AP CREDENTIALS (CORRECTED) ---
const char* AP_SSID = "Akademika_AP";
const char* AP_PASS = "12345678"; // Minimum 8 characters for WPA2

// Buffer for live response
String liveResponse = "Waiting for client...";

void setup() {
  // 1. Initialize PC Serial Monitor
  Serial.begin(115200);
  delay(1000);

  // 2. Initialize Onboard RGB LED
  onboardLED.begin();
  onboardLED.setBrightness(30);
  setLEDColor(255, 165, 0); // Orange = Booting / Configuring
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
  display.println(F("Initializing System..."));
  display.display();
  delay(2000);

  // 5. Initialize Hardware Serial 1 at 9600 baud 
  Serial1.begin(9600, SERIAL_8N1, RX_PIN, TX_PIN);
  delay(1500);

  // --- CONFIGURING ESP-01 VIA AT COMMANDS ---
  updateOLED("Clearing Flash", "Factory Reset...");
  sendAndCheckAT("AT+RESTORE", 5000, "ready");
  delay(3000); // Give ESP-01 time to reboot

  updateOLED("Step 1/4", "Testing AT comms...");
  sendAndCheckAT("AT", 2000, "OK");

  updateOLED("Step 2/4", "Setting Wi-Fi AP...");
  sendAndCheckAT("AT+CWMODE=2", 2000, "OK");

  updateOLED("Step 3/4", "Configuring SSID...");
  String apCommand = "AT+CWSAP=\"" + String(AP_SSID) + "\",\"" + String(AP_PASS) + "\",5,4";
  sendAndCheckAT(apCommand, 4000, "OK");

  sendAndCheckAT("AT+CIPMUX=1", 2000, "OK");

  updateOLED("Step 4/4", "Fetching IP Info...");
  String ipInfo = sendCommandAndGetResponse("AT+CIFSR", 3000);
  Serial.println(ipInfo);

  // Success state: Solid Green LED
  setLEDColor(0, 255, 0); 
  
  // --- RENDER MAIN DASHBOARD ON OLED ---
  drawDashboard("AP Ready & Live");

  Serial.println("\n[Success] Akademika Lab Solutions AP Dashboard is live with new credentials!");
}

void loop() {
  // 1. Check for incoming responses/data from ESP-01 module
  if (Serial1.available()) {
    String moduleData = "";
    while (Serial1.available()) {
      char c = Serial1.read();
      moduleData += c;
      Serial.write(c);
    }
    
    moduleData.trim();
    if (moduleData.length() > 0) {
      liveResponse = moduleData;
      if (liveResponse.length() > 20) {
        liveResponse = liveResponse.substring(0, 20) + "...";
      }
      drawDashboard(liveResponse);
    }
  }
  
  // 2. Forward commands typed in PC Serial Monitor to ESP-01
  if (Serial.available()) {
    Serial1.write(Serial.read());
  }
}

// --- DASHBOARD RENDER FUNCTION ---
void drawDashboard(String statusMsg) {
  display.clearDisplay();
  
  // Header Title
  display.setCursor(5, 2);
  display.println(F("AKADEMIKA LAB SOLUTIONS"));
  display.drawLine(0, 12, 128, 12, SH110X_WHITE);

  // AP Details
  display.setCursor(0, 16);
  display.print(F("SSID: ")); display.println(AP_SSID);
  
  display.setCursor(0, 28);
  display.print(F("PASS: ")); display.println(AP_PASS);
  
  display.setCursor(0, 40);
  display.print(F("IP:   192.168.4.1"));

  // Live Module Status Bar at Bottom
  display.drawLine(0, 50, 128, 50, SH110X_WHITE);
  display.setCursor(0, 53);
  display.print(F("RX: ")); display.println(statusMsg);
  
  display.display();
}

// --- HELPER FUNCTIONS ---

void updateOLED(String stepNum, String statusText) {
  display.clearDisplay();
  display.setCursor(5, 2);
  display.println(F("AKADEMIKA LAB SOLUTIONS"));
  display.drawLine(0, 12, 128, 12, SH110X_WHITE);
  
  display.setCursor(0, 24);
  display.println(stepNum);
  display.setCursor(0, 40);
  display.println(statusText);
  display.display();
}

bool sendAndCheckAT(String command, int timeout, String expectedResponse) {
  String response = sendCommandAndGetResponse(command, timeout);
  return (response.indexOf(expectedResponse) != -1);
}

String sendCommandAndGetResponse(String command, int timeout) {
  while (Serial1.available()) {
    Serial1.read();
  }

  Serial1.println(command);
  String response = "";
  long startTime = millis();
  
  while ((millis() - startTime) < timeout) {
    while (Serial1.available()) {
      char c = Serial1.read();
      response += c;
    }
  }
  
  Serial.print(">> Sent: "); Serial.println(command);
  Serial.print("<< Resp: \n"); Serial.print(response);
  return response;
}

void setLEDColor(uint8_t r, uint8_t g, uint8_t b) {
  onboardLED.setPixelColor(0, onboardLED.Color(r, g, b));
  onboardLED.show();
}