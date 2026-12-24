#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>

// =====================================
// OLED CONFIGURATION (UNO R4 WiFi: SDA=A4, SCL=A5 -> Wire)
// =====================================
#define OLED_ADDR 0x3C
Adafruit_SH1106G oled(128, 64, &Wire, -1);

// =====================================
// GSM UART CONFIGURATION (D0=RX, D1=TX -> Serial1)
// =====================================
#define GSM_BAUD 115200   // Change to 9600 if your modem defaults there

const char* MOBILE_NUMBER = "+917410747983";
const char* SMS_TEXT = "Hello from Arduino UNO R4 WiFi GSM SMS test!";

// =====================================
// DISPLAY HELPERS
// =====================================
void centeredText(const char* text, int y) {
  int len = strlen(text);
  int x = (128 - len * 6) / 2;
  if (x < 0) x = 0;
  oled.setCursor(x, y);
  oled.print(text);
}

void showScreen(const char* line1 = nullptr, int y1 = 5,
                const char* line2 = nullptr, int y2 = 25,
                const char* line3 = nullptr, int y3 = 44) {
  oled.clearDisplay();
  oled.setTextSize(1);
  oled.setTextColor(SH110X_WHITE);

  if (line1) { oled.setCursor(0, y1); oled.println(line1); }
  if (line2) { oled.setCursor(0, y2); oled.println(line2); }
  if (line3) { oled.setCursor(0, y3); oled.println(line3); }
  oled.display();
}

void welcomeScreen() {
  oled.clearDisplay();
  oled.setTextSize(1);
  oled.setTextColor(SH110X_WHITE);
  centeredText("Welcome to", 5);
  centeredText("AKADEMIKA", 21);
  centeredText("LAB SOLUTIONS", 33);
  centeredText("EMBEDDED IoT KIT", 49);
  oled.display();
  delay(3000);
}

void titleScreen() {
  oled.clearDisplay();
  oled.setTextSize(1);
  oled.setTextColor(SH110X_WHITE);
  centeredText("GSM EXPERIMENT", 15);
  centeredText("SMS SENDING", 35);
  oled.display();
  delay(3000);
}

// =====================================
// UART & AT HELPERS
// =====================================
void clearGsmUart() {
  while (Serial1.available()) Serial1.read();
}

String readGsmResponse(unsigned long waitMs = 1500) {
  String response = "";
  unsigned long start = millis();
  while (millis() - start < waitMs) {
    while (Serial1.available()) {
      response += (char)Serial1.read();
    }
    delay(20);
  }
  Serial.print(F("<<< "));
  Serial.println(response);
  return response;
}

String sendAT(const char* command, unsigned long waitMs = 1500) {
  clearGsmUart();
  Serial.print(F(">>> "));
  Serial.println(command);
  Serial1.print(command);
  Serial1.print("\r\n");
  return readGsmResponse(waitMs);
}

bool waitForPrompt(unsigned long waitMs = 5000, String* outBuffer = nullptr) {
  String buffer = "";
  unsigned long start = millis();
  while (millis() - start < waitMs) {
    while (Serial1.available()) {
      char c = (char)Serial1.read();
      buffer += c;
      if (c == '>') {
        if (outBuffer) *outBuffer = buffer;
        Serial.print(F("<<< PROMPT: "));
        Serial.println(buffer);
        return true;
      }
    }
    delay(20);
  }
  if (outBuffer) *outBuffer = buffer;
  Serial.print(F("<<< NO PROMPT: "));
  Serial.println(buffer);
  return false;
}

void haltWithError(const char* oledLine1, const char* oledLine2) {
  Serial.print(F("[HALT] "));
  Serial.print(oledLine1);
  Serial.print(F(" - "));
  Serial.println(oledLine2);
  showScreen(oledLine1, 8, oledLine2, 28, "GSM exp stopped", 48);
  while (true) { delay(1000); }
}

// =====================================
// SETUP
// =====================================
void setup() {
  Serial.begin(115200);
  delay(1500);
  Serial.println(F("=== UNO R4 WiFi GSM SMS START ==="));

  Wire.begin();
  Wire.setClock(400000);
  if (!oled.begin(OLED_ADDR, true)) {
    Serial.println(F("[ERR] OLED init failed"));
    while (true) { delay(1000); }
  }

  welcomeScreen();
  titleScreen();

  // STEP 1: INITIALIZATION
  showScreen("GSM INITIALIZING", 5, "Please wait...", 25);
  Serial.println(F("[STEP 1] Initializing Serial1 for GSM..."));
  Serial1.begin(GSM_BAUD);
  delay(1000);

  // STEP 2: CHECK MODEM
  String resp = sendAT("AT", 2000);
  if (resp.indexOf("OK") < 0) haltWithError("GSM ERROR", "No AT response");

  // STEP 3: DISABLE ECHO
  sendAT("ATE0", 1000);

  // STEP 4: SIM STATUS
  resp = sendAT("AT+CPIN?", 2000);
  if (resp.indexOf("READY") < 0) haltWithError("SIM NOT READY", "Check SIM card");

  // STEP 5: SIGNAL STRENGTH
  sendAT("AT+CSQ", 1500);

  // STEP 6: NETWORK REGISTRATION
  resp = sendAT("AT+CEREG?", 2000);
  bool registered = (
    resp.indexOf("+CEREG: 0,1") >= 0 || resp.indexOf("+CEREG: 0,5") >= 0 ||
    resp.indexOf("+CEREG: 1,1") >= 0 || resp.indexOf("+CEREG: 1,5") >= 0
  );
  if (!registered) {
    resp = sendAT("AT+CREG?", 1500);
    registered = (
      resp.indexOf("+CREG: 0,1") >= 0 || resp.indexOf("+CREG: 0,5") >= 0 ||
      resp.indexOf("+CREG: 1,1") >= 0 || resp.indexOf("+CREG: 1,5") >= 0
    );
  }
  if (!registered) haltWithError("NETWORK ERROR", "Not registered");

  // STEP 7: CONFIGURE SMS TEXT MODE
  showScreen("NETWORK READY", 5, "Setting SMS mode", 25);
  Serial.println(F("[STEP 7] Setting SMS text mode..."));
  resp = sendAT("AT+CMGF=1", 2000);
  if (resp.indexOf("OK") < 0) haltWithError("SMS MODE ERROR", "CMGF=1 failed");

  sendAT("AT+CSCS=\"GSM\"", 1500);

  // STEP 8: SEND SMS
  showScreen("SENDING SMS...", 5, MOBILE_NUMBER, 25, "Please wait", 45);
  Serial.print(F("[STEP 8] Sending SMS to "));
  Serial.println(MOBILE_NUMBER);
  clearGsmUart();

  String cmgsCmd = String("AT+CMGS=\"") + MOBILE_NUMBER + "\"";
  Serial.print(F(">>> "));
  Serial.println(cmgsCmd);
  Serial1.print(cmgsCmd);
  Serial1.print("\r\n");

  String preResp = "";
  if (!waitForPrompt(5000, &preResp)) haltWithError("SMS PROMPT ERR", "No '>' received");

  Serial1.print(SMS_TEXT);
  Serial1.write(0x1A);
  Serial1.flush();

  String smsResult = "";
  unsigned long start = millis();
  bool sentConfirmed = false;
  bool failedConfirmed = false;

  Serial.print(F("<<< "));
  while (millis() - start < 20000) {
    while (Serial1.available()) {
      char c = (char)Serial1.read();
      smsResult += c;
      Serial.write(c);
    }
    if (smsResult.indexOf("+CMGS:") >= 0 && smsResult.indexOf("OK") >= 0) {
      sentConfirmed = true;
      break;
    }
    if (smsResult.indexOf("ERROR") >= 0 || smsResult.indexOf("FAIL") >= 0) {
      failedConfirmed = true;
      break;
    }
    delay(50);
  }
  Serial.println();

  if (sentConfirmed) {
    Serial.println(F("========================================"));
    Serial.println(F("STATUS : SMS SENT SUCCESSFULLY!"));
    Serial.print(F("TO     : "));
    Serial.println(MOBILE_NUMBER);
    Serial.print(F("TEXT   : "));
    Serial.println(SMS_TEXT);
    Serial.println(F("========================================"));
    showScreen("SMS SENT!", 8, "Delivered to", 26, MOBILE_NUMBER, 44);
  } else if (failedConfirmed) {
    haltWithError("SMS FAILED", "Modem ERROR");
  } else {
    haltWithError("SMS TIMEOUT", "No network ACK");
  }
}

// =====================================
// LOOP
// =====================================
void loop() {
  if (Serial1.available()) {
    readGsmResponse(500);
  }
}