#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>

// =====================================
// OLED CONFIGURATION
// =====================================

#define OLED_SDA 8
#define OLED_SCL 9
#define OLED_ADDR 0x3C

Adafruit_SH1106G oled(128, 64, &Wire, -1);

// =====================================
// GSM UART CONFIGURATION
// =====================================

#define GSM_TX 1
#define GSM_RX 2
#define GSM_BAUD 115200

HardwareSerial gsm(1);

// ENTER YOUR MOBILE NUMBER & MESSAGE
const char* MOBILE_NUMBER = "+917410747983";
const char* SMS_TEXT = "Hello from ESP32-S3 GSM SMS test!";

// =====================================
// DISPLAY HELPERS
// =====================================

void centeredText(const char* text, int y)
{
  int len = strlen(text);
  int x = (128 - len * 6) / 2;
  if (x < 0) x = 0;
  oled.setCursor(x, y);
  oled.print(text);
}

void showScreen(const char* line1 = nullptr, int y1 = 5,
                const char* line2 = nullptr, int y2 = 25,
                const char* line3 = nullptr, int y3 = 44)
{
  oled.clearDisplay();
  oled.setTextSize(1);
  oled.setTextColor(SH110X_WHITE);

  if (line1) {
    oled.setCursor(0, y1);
    oled.println(line1);
  }
  if (line2) {
    oled.setCursor(0, y2);
    oled.println(line2);
  }
  if (line3) {
    oled.setCursor(0, y3);
    oled.println(line3);
  }

  oled.display();
}

void welcomeScreen()
{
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

void titleScreen()
{
  oled.clearDisplay();
  oled.setTextSize(1);
  oled.setTextColor(SH110X_WHITE);

  centeredText("GSM EXPERIMENT", 15);
  centeredText("SMS SENDING", 35);

  oled.display();
  delay(3000);
}

// =====================================
// UART & RESPONSE FUNCTIONS
// =====================================

void clearUart()
{
  while (gsm.available())
  {
    gsm.read();
  }
}

String readResponse(unsigned long waitMs = 1500)
{
  String response = "";
  unsigned long start = millis();

  while (millis() - start < waitMs)
  {
    while (gsm.available())
    {
      response += (char)gsm.read();
    }
    delay(20);
  }

  return response;
}

String sendAT(const char* command, unsigned long waitMs = 1500)
{
  Serial.print("\n>> ");
  Serial.println(command);

  gsm.print(command);
  gsm.print("\r\n");

  String response = readResponse(waitMs);

  Serial.print("<< ");
  Serial.println(response);

  return response;
}

bool waitForPrompt(unsigned long waitMs = 5000, String* outBuffer = nullptr)
{
  String buffer = "";
  unsigned long start = millis();

  while (millis() - start < waitMs)
  {
    while (gsm.available())
    {
      char c = (char)gsm.read();
      buffer += c;
      if (c == '>')
      {
        if (outBuffer) *outBuffer = buffer;
        return true;
      }
    }
    delay(20);
  }

  if (outBuffer) *outBuffer = buffer;
  return false;
}

void haltWithError(const char* oledLine1, const char* oledLine2, const char* serialMsg)
{
  Serial.print("ERROR: ");
  Serial.println(serialMsg);

  showScreen(oledLine1, 8, oledLine2, 28, "GSM exp stopped", 48);

  while (true)
  {
    delay(1000);
  }
}

// =====================================
// SETUP
// =====================================

void setup()
{
  Serial.begin(115200);
  delay(1000);

  Wire.begin(OLED_SDA, OLED_SCL);
  Wire.setClock(400000);

  if (!oled.begin(OLED_ADDR, true))
  {
    Serial.println("OLED init failed");
    while (true)
    {
      delay(1000);
    }
  }

  welcomeScreen();
  titleScreen();

  // STEP 1: INITIALIZATION
  showScreen("GSM INITIALIZING", 5, "Please wait...", 25);
  delay(2000);

  gsm.begin(GSM_BAUD, SERIAL_8N1, GSM_RX, GSM_TX);
  delay(500);
  clearUart();

  // STEP 2: CHECK MODEM
  String resp = sendAT("AT", 2000);
  if (resp.indexOf("OK") < 0)
  {
    haltWithError("GSM ERROR", "No AT response", "Modem not responding");
  }

  // STEP 3: DISABLE ECHO
  sendAT("ATE0", 1000);

  // STEP 4: SIM STATUS
  resp = sendAT("AT+CPIN?", 2000);
  if (resp.indexOf("READY") < 0)
  {
    haltWithError("SIM NOT READY", "Check SIM card", "SIM not ready");
  }

  // STEP 5: SIGNAL STRENGTH
  sendAT("AT+CSQ", 1500);

  // STEP 6: NETWORK REGISTRATION
  resp = sendAT("AT+CEREG?", 2000);
  bool registered = (
    resp.indexOf("+CEREG: 0,1") >= 0 ||
    resp.indexOf("+CEREG: 0,5") >= 0 ||
    resp.indexOf("+CEREG: 1,1") >= 0 ||
    resp.indexOf("+CEREG: 1,5") >= 0
  );

  if (!registered)
  {
    resp = sendAT("AT+CREG?", 1500);
    registered = (
      resp.indexOf("+CREG: 0,1") >= 0 ||
      resp.indexOf("+CREG: 0,5") >= 0 ||
      resp.indexOf("+CREG: 1,1") >= 0 ||
      resp.indexOf("+CREG: 1,5") >= 0
    );
  }

  if (!registered)
  {
    haltWithError("NETWORK ERROR", "Not registered", "Network not registered");
  }

  // STEP 7: CONFIGURE SMS TEXT MODE
  showScreen("NETWORK READY", 5, "Setting SMS mode", 25);

  resp = sendAT("AT+CMGF=1", 2000);
  if (resp.indexOf("OK") < 0)
  {
    haltWithError("SMS MODE ERROR", "CMGF=1 failed", "Failed to set SMS text mode");
  }

  sendAT("AT+CSCS=\"GSM\"", 1500);

  // STEP 8: SEND SMS
  showScreen("SENDING SMS...", 5, MOBILE_NUMBER, 25, "Please wait", 45);

  Serial.print("\nSENDING SMS TO: ");
  Serial.println(MOBILE_NUMBER);

  clearUart();

  String cmgsCmd = String("AT+CMGS=\"") + MOBILE_NUMBER + "\"";
  Serial.print(">> ");
  Serial.println(cmgsCmd);

  gsm.print(cmgsCmd);
  gsm.print("\r\n");

  String preResp = "";
  if (!waitForPrompt(5000, &preResp))
  {
    Serial.print("<< ");
    Serial.println(preResp);
    haltWithError("SMS PROMPT ERR", "No '>' received", "No '>' prompt from modem");
  }

  Serial.print("<< ");
  Serial.println(preResp);

  // Send SMS body followed by Ctrl+Z (0x1A)
  gsm.print(SMS_TEXT);
  gsm.write(0x1A);
  gsm.flush();

  String smsResult = "";
  unsigned long start = millis();
  bool sentConfirmed = false;
  bool failedConfirmed = false;

  while (millis() - start < 20000)
  {
    while (gsm.available())
    {
      smsResult += (char)gsm.read();
    }

    if (smsResult.indexOf("+CMGS:") >= 0 && smsResult.indexOf("OK") >= 0)
    {
      sentConfirmed = true;
      break;
    }

    if (smsResult.indexOf("ERROR") >= 0 || smsResult.indexOf("FAIL") >= 0)
    {
      failedConfirmed = true;
      break;
    }

    delay(50);
  }

  Serial.print("SMS RX: ");
  Serial.println(smsResult);

  if (sentConfirmed)
  {
    Serial.println("SMS SENT SUCCESSFULLY!");
    showScreen("SMS SENT!", 8, "Delivered to", 26, MOBILE_NUMBER, 44);
  }
  else if (failedConfirmed)
  {
    haltWithError("SMS FAILED", "Modem ERROR", "SMS send error");
  }
  else
  {
    haltWithError("SMS TIMEOUT", "No network ACK", "SMS confirmation timeout");
  }
}

// =====================================
// LOOP
// =====================================

void loop()
{
  // Monitor any incoming UART URCs from GSM module
  if (gsm.available())
  {
    String urc = readResponse(500);
    if (urc.length() > 0)
    {
      Serial.print("GSM: ");
      Serial.println(urc);
    }
  }
}