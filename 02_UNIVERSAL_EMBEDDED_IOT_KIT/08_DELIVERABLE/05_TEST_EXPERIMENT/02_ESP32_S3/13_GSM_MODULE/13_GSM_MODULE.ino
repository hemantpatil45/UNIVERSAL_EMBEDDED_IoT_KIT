
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>

// ================= CONFIGURATION =================

#define ESP_RX 1
#define ESP_TX 2
#define ESP_BAUD 115200

#define TOUCH_PIN 4

#define OLED_SDA 8
#define OLED_SCL 9
#define OLED_ADDRESS 0x3C

const char* AP_SSID = "ESP01_DASHBOARD";
const char* AP_PASSWORD = "12345678";

// ================= OLED =================

Adafruit_SH1106G display(128, 64, &Wire, -1);

// ================= VARIABLES =================

String uartData = "";
String ipdData = "";

bool apStarted = false;
bool serverStarted = false;

unsigned long bootTime;

// ================= OLED DISPLAY =================

void updateOLED()
{
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SH110X_WHITE);

  display.setCursor(0, 0);
  display.println("ESP32-S3 DASHBOARD");

  display.drawLine(0, 10, 127, 10, SH110X_WHITE);

  display.setCursor(0, 15);
  display.print("AP: ");
  display.println(apStarted ? "READY" : "STARTING");

  display.setCursor(0, 27);
  display.print("HTTP: ");
  display.println(serverStarted ? "RUNNING" : "STOPPED");

  display.setCursor(0, 39);
  display.println("IP: 192.168.4.1");

  display.setCursor(0, 52);
  display.print("TOUCH: ");
  display.println(digitalRead(TOUCH_PIN) ? "DETECTED" : "NO");

  display.display();
}

// ================= SEND AT COMMAND =================

String sendAT(String command, unsigned long timeout = 3000)
{
  while (Serial1.available())
    Serial1.read();

  Serial.print("AT TX: ");
  Serial.println(command);

  Serial1.print(command);
  Serial1.print("\r\n");

  String response = "";
  unsigned long start = millis();

  while (millis() - start < timeout)
  {
    while (Serial1.available())
    {
      char c = Serial1.read();
      response += c;
    }

    if (response.indexOf("OK") >= 0 ||
        response.indexOf("ERROR") >= 0 ||
        response.indexOf("FAIL") >= 0)
    {
      break;
    }

    delay(1);
  }

  Serial.print("AT RESPONSE: ");
  Serial.println(response);

  return response;
}

// ================= START ACCESS POINT =================

void startAccessPoint()
{
  Serial.println("\nStarting ESP-01 Access Point...");

  sendAT("AT");
  sendAT("ATE0");

  // Wi-Fi Access Point mode
  String mode = sendAT("AT+CWMODE=2");

  if (mode.indexOf("OK") < 0)
  {
    Serial.println("Failed to set AP mode!");
    return;
  }

  // Configure hotspot
  String apCommand = "AT+CWSAP=\"";
  apCommand += AP_SSID;
  apCommand += "\",\"";
  apCommand += AP_PASSWORD;
  apCommand += "\",1,3";

  String apResponse = sendAT(apCommand, 5000);

  if (apResponse.indexOf("OK") < 0)
  {
    Serial.println("Access Point configuration failed!");
    return;
  }

  apStarted = true;

  // Multiple connections
  sendAT("AT+CIPMUX=1");

  // Start HTTP server
  String serverResponse = sendAT("AT+CIPSERVER=1,80");

  if (serverResponse.indexOf("OK") >= 0)
  {
    serverStarted = true;
  }

  // Show AP details
  sendAT("AT+CIFSR");

  Serial.println("\n==============================");
  Serial.println("ESP-01 HOTSPOT READY");
  Serial.println("==============================");
  Serial.print("SSID: ");
  Serial.println(AP_SSID);
  Serial.print("Password: ");
  Serial.println(AP_PASSWORD);
  Serial.println("IP: 192.168.4.1");
  Serial.println("Dashboard: http://192.168.4.1");

  updateOLED();
}

// ================= DASHBOARD HTML =================

String createDashboard()
{
  int touch = digitalRead(TOUCH_PIN);

  unsigned long uptime = (millis() - bootTime) / 1000;

  String html = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta name="viewport" content="width=device-width, initial-scale=1">
<meta http-equiv="refresh" content="2">

<title>ESP32-S3 Dashboard</title>

<style>
* {box-sizing:border-box;}

body {
  margin:0;
  background:#0f172a;
  color:white;
  font-family:Arial,sans-serif;
}

header {
  background:#1e293b;
  padding:25px 10px;
  text-align:center;
}

header h2 {
  margin:0;
  color:#38bdf8;
}

header p {
  color:#94a3b8;
}

.container {
  max-width:850px;
  margin:25px auto;
  padding:12px;
  display:grid;
  grid-template-columns:repeat(auto-fit,minmax(220px,1fr));
  gap:16px;
}

.card {
  background:#1e293b;
  padding:25px;
  border-radius:15px;
  border:1px solid #334155;
  text-align:center;
}

.label {
  color:#94a3b8;
  font-size:14px;
}

.value {
  font-size:24px;
  font-weight:bold;
  margin-top:15px;
}

.good {color:#4ade80;}
.bad {color:#fb7185;}
.blue {color:#38bdf8;}

footer {
  text-align:center;
  color:#94a3b8;
  padding:20px;
  font-size:13px;
}
</style>
</head>

<body>

<header>
<h2>ESP32-S3 IoT Dashboard</h2>
<p>ESP-01 WiFi Access Point</p>
</header>

<div class="container">

<div class="card">
<div class="label">WiFi Hotspot</div>
<div class="value good">ACTIVE</div>
</div>

<div class="card">
<div class="label">Web Server</div>
<div class="value good">RUNNING</div>
</div>

<div class="card">
<div class="label">Touch Sensor</div>
<div class="value %TOUCHCOLOR%">%TOUCH%</div>
</div>

<div class="card">
<div class="label">ESP32 Uptime</div>
<div class="value blue">%UPTIME% sec</div>
</div>

<div class="card">
<div class="label">Access Point IP</div>
<div class="value blue">192.168.4.1</div>
</div>

<div class="card">
<div class="label">UART Communication</div>
<div class="value good">115200 OK</div>
</div>

</div>

<footer>
ESP32-S3 + ESP8266 ESP-01
<br><br>
Local WiFi Monitoring System
</footer>

</body>
</html>
)rawliteral";

  html.replace("%TOUCH%", touch ? "DETECTED" : "NOT DETECTED");
  html.replace("%TOUCHCOLOR%", touch ? "good" : "bad");
  html.replace("%UPTIME%", String(uptime));

  return html;
}

// ================= SEND HTTP RESPONSE =================

void sendHTTP(int connectionID, String html)
{
  String response = "HTTP/1.1 200 OK\r\n";
  response += "Content-Type: text/html; charset=UTF-8\r\n";
  response += "Connection: close\r\n";
  response += "Cache-Control: no-store\r\n";
  response += "Content-Length: ";
  response += String(html.length());
  response += "\r\n\r\n";
  response += html;

  String command = "AT+CIPSEND=";
  command += String(connectionID);
  command += ",";
  command += String(response.length());

  Serial.println("Sending dashboard...");

  Serial1.print(command);
  Serial1.print("\r\n");

  // Wait for >
  bool promptReceived = false;
  unsigned long start = millis();

  while (millis() - start < 5000)
  {
    while (Serial1.available())
    {
      char c = Serial1.read();

      if (c == '>')
      {
        promptReceived = true;
        break;
      }
    }

    if (promptReceived)
      break;
  }

  if (promptReceived)
  {
    Serial1.print(response);

    Serial.println("Dashboard sent!");

    // Wait for SEND OK
    String result = "";
    start = millis();

    while (millis() - start < 5000)
    {
      while (Serial1.available())
      {
        result += (char)Serial1.read();
      }

      if (result.indexOf("SEND OK") >= 0 ||
          result.indexOf("ERROR") >= 0)
      {
        break;
      }

      delay(1);
    }

    Serial.println(result);
  }
  else
  {
    Serial.println("CIPSEND prompt timeout");
  }

  String closeCommand = "AT+CIPCLOSE=";
  closeCommand += String(connectionID);

  Serial1.print(closeCommand);
  Serial1.print("\r\n");
}

// ================= PROCESS HTTP REQUEST =================

void processHTTP()
{
  int start = ipdData.indexOf("+IPD,");

  if (start < 0)
  {
    if (ipdData.length() > 5000)
      ipdData = "";

    return;
  }

  int colon = ipdData.indexOf(":", start);

  if (colon < 0)
    return;

  String header = ipdData.substring(start + 5, colon);

  int comma = header.indexOf(",");

  if (comma < 0)
    return;

  int connectionID = header.substring(0, comma).toInt();
  int dataLength = header.substring(comma + 1).toInt();

  if (dataLength <= 0 || dataLength > 4096)
  {
    ipdData.remove(0, colon + 1);
    return;
  }

  int dataStart = colon + 1;

  if (ipdData.length() < dataStart + dataLength)
    return;

  String request = ipdData.substring(
    dataStart,
    dataStart + dataLength
  );

  ipdData.remove(0, dataStart + dataLength);

  Serial.println("\nBrowser connected!");
  Serial.println(request);

  if (request.startsWith("GET "))
  {
    String html = createDashboard();
    sendHTTP(connectionID, html);
  }
  else
  {
    sendHTTP(connectionID, createDashboard());
  }

  updateOLED();
}

// ================= SETUP =================

void setup()
{
  Serial.begin(115200);

  delay(1500);

  pinMode(TOUCH_PIN, INPUT);

  Wire.begin(OLED_SDA, OLED_SCL);

  if (!display.begin(OLED_ADDRESS, true))
  {
    Serial.println("OLED initialization failed!");
    while (1);
  }

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SH110X_WHITE);

  display.setCursor(0, 0);
  display.println("ESP32-S3");
  display.println("Access Point");
  display.println("Starting...");
  display.display();

  Serial1.begin(
    ESP_BAUD,
    SERIAL_8N1,
    ESP_RX,
    ESP_TX
  );

  bootTime = millis();

  delay(1000);

  startAccessPoint();
}

// ================= MAIN LOOP =================

void loop()
{
  while (Serial1.available())
  {
    char c = Serial1.read();
    ipdData += c;

    if (ipdData.length() > 5000)
    {
      ipdData = "";
    }
  }

  processHTTP();

  static unsigned long oledTimer = 0;

  if (millis() - oledTimer >= 500)
  {
    oledTimer = millis();
    updateOLED();
  }
}
