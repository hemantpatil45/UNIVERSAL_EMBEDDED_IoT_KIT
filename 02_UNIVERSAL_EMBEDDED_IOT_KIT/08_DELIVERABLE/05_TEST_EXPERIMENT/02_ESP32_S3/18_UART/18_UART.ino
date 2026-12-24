
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>

// OLED configuration
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define SCREEN_ADDRESS 0x3C

Adafruit_SH1106G display(
  SCREEN_WIDTH,
  SCREEN_HEIGHT,
  &Wire,
  OLED_RESET
);

// UART1 configuration
#define UART_TX 1
#define UART_RX 2
#define UART_BAUD 115200

// Touch sensor
#define TOUCH_PIN 4

// UART variables
String receivedData = "";
String lastReceived = "Waiting...";
bool uartReceived = false;

unsigned long previousMillis = 0;
unsigned long txCounter = 0;

void setup()
{
  // USB Serial Monitor
  Serial.begin(115200);

  // Touch sensor
  pinMode(TOUCH_PIN, INPUT);

  // Initialize I2C OLED
  Wire.begin(8, 9);

  if (!display.begin(SCREEN_ADDRESS, true))
  {
    Serial.println("OLED initialization failed!");
    while (1);
  }

  // Initialize UART1
  Serial1.begin(
    UART_BAUD,
    SERIAL_8N1,
    UART_RX,
    UART_TX
  );

  // OLED startup screen
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SH110X_WHITE);

  display.setCursor(0, 0);
  display.println("ESP32-S3 UART TEST");

  display.println("----------------");

  display.println("UART1: 115200");
  display.println("TX: GPIO 1");
  display.println("RX: GPIO 2");

  display.println();
  display.println("Initializing...");

  display.display();

  Serial.println("ESP32-S3 UART1 Started");
  Serial.println("TX = GPIO1");
  Serial.println("RX = GPIO2");
  Serial.println("Baud = 115200");
}

void loop()
{
  // --------------------------------
  // 1. TRANSMIT UART DATA
  // --------------------------------

  if (millis() - previousMillis >= 1000)
  {
    previousMillis = millis();

    txCounter++;

    String message = "ESP32 UART TEST " + String(txCounter);

    Serial1.println(message);

    Serial.print("TX: ");
    Serial.println(message);
  }

  // --------------------------------
  // 2. RECEIVE UART DATA
  // --------------------------------

  while (Serial1.available())
  {
    char incomingChar = Serial1.read();

    if (incomingChar == '\n')
    {
      receivedData.trim();

      if (receivedData.length() > 0)
      {
        lastReceived = receivedData;
        uartReceived = true;

        Serial.print("RX: ");
        Serial.println(lastReceived);
      }

      receivedData = "";
    }
    else if (incomingChar != '\r')
    {
      if (receivedData.length() < 80)
      {
        receivedData += incomingChar;
      }
    }
  }

  // --------------------------------
  // 3. TOUCH SENSOR
  // --------------------------------

  int sensorState = digitalRead(TOUCH_PIN);

  // --------------------------------
  // 4. OLED DISPLAY
  // --------------------------------

  static unsigned long displayMillis = 0;

  if (millis() - displayMillis >= 200)
  {
    displayMillis = millis();

    display.clearDisplay();

    display.setTextSize(1);
    display.setTextColor(SH110X_WHITE);

    display.setCursor(0, 0);
    display.println("ESP32-S3 UART1");

    display.drawLine(0, 10, 127, 10, SH110X_WHITE);

    display.setCursor(0, 14);
    display.print("TX: GPIO1  ");
    display.println(txCounter);

    display.setCursor(0, 25);
    display.print("RX: GPIO2  ");

    if (uartReceived)
      display.println("OK");
    else
      display.println("WAITING");

    display.drawLine(0, 36, 127, 36, SH110X_WHITE);

    display.setCursor(0, 39);
    display.println("RECEIVED DATA:");

    display.setCursor(0, 50);

    if (uartReceived)
    {
      display.println(lastReceived);
    }
    else
    {
      display.println("No data received");
    }

    display.display();
  }

  // --------------------------------
  // 5. TOUCH SENSOR STATUS
  // --------------------------------

  static int previousTouch = -1;

  if (sensorState != previousTouch)
  {
    previousTouch = sensorState;

    Serial.print("Touch: ");
    Serial.println(sensorState == HIGH ? "DETECTED" : "NOT DETECTED");
  }
}
