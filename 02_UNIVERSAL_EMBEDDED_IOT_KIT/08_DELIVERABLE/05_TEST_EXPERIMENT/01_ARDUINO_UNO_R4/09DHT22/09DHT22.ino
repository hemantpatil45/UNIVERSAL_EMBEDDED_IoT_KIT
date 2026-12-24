#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>
#include <DHT.h>

// Define screen dimensions for a standard 1.3-inch OLED (SH1106)
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

// Pin definitions
#define DHTPIN A0         // DHT22 data pin connected to A0
#define DHTTYPE DHT22     // Define sensor type as DHT22 (AM2302)

// Declaration for an SH1106 display connected over I2C
#define OLED_RESET -1       // Reset pin (-1 if sharing Arduino reset pin)
#define SCREEN_ADDRESS 0x3C // Common I2C address is 0x3C (some modules use 0x3D)

Adafruit_SH1106G display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
DHT dht(DHTPIN, DHTTYPE);

void setup() {
  Serial.begin(9600);

  // Initialize DHT sensor
  dht.begin();

  // Initialize hardware I2C on Arduino Uno R4 (SDA = A4/SDA, SCL = A5/SCL)
  Wire.begin();

  // Initialize the OLED display
  if (!display.begin(SCREEN_ADDRESS, true)) {
    Serial.println(F("SH1106 allocation failed. Check wiring!"));
    for (;;) {} // Loop forever if initialization fails
  }

  // Clear the buffer
  display.clearDisplay();

  // Configure text properties
  display.setTextSize(1);             // Normal 1:1 pixel scale
  display.setTextColor(SH110X_WHITE); // Draw white text
  display.setCursor(0, 0);            // Start at top-left corner

  // Print static header message
  display.println(F("Uno R4 DHT22 Monitor"));
  display.display();
}

void loop() {
  // Wait a couple of seconds between measurements (DHT22 has a ~2-second read cycle)
  delay(2000);

  // Read temperature and humidity
  float humidity = dht.readHumidity();
  float tempC = dht.readTemperature(); // Read temperature in Celsius

  // Check if readings failed and exit early to try again
  if (isnan(humidity) || isnan(tempC)) {
    Serial.println(F("Failed to read from DHT sensor!"));

    // Clear and show error on OLED line 2
    display.fillRect(0, 16, SCREEN_WIDTH, 20, SH110X_BLACK);
    display.setCursor(0, 16);
    display.println(F("Sensor Error!"));
    display.display();
    return;
  }

  // Print readings to Serial Monitor at 9600 baud
  Serial.print(F("Temp: "));
  Serial.print(tempC, 1);
  Serial.print(F(" C | Humidity: "));
  Serial.print(humidity, 1);
  Serial.println(F(" %"));

  // Clear previous data lines (Y = 16 down to bottom) to prevent text overlapping
  display.fillRect(0, 16, SCREEN_WIDTH, 48, SH110X_BLACK);

  // Display Temperature
  display.setCursor(0, 20);
  display.print(F("Temp: "));
  display.print(tempC, 1);
  display.println(F(" C"));

  // Display Humidity
  display.setCursor(0, 36);
  display.print(F("Humidity: "));
  display.print(humidity, 1);
  display.println(F(" %"));

  // Push updates to the screen
  display.display();
}