#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>

// Define screen dimensions for a standard 1.3-inch OLED (SH1106)
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define SCREEN_ADDRESS 0x3C

Adafruit_SH1106G display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// Ultrasonic Sensor Pin Definitions
#define TRIG_PIN A1  // Trigger Pin connected to A1
#define ECHO_PIN A0  // Echo Pin connected to A0

void setup() {
  Serial.begin(9600);

  // Configure sensor pins
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  digitalWrite(TRIG_PIN, LOW); // Ensure trigger starts LOW

  // Initialize hardware I2C on Arduino Uno R4 (SDA = A4/SDA, SCL = A5/SCL)
  Wire.begin();

  // Initialize the OLED display
  if (!display.begin(SCREEN_ADDRESS, true)) {
    Serial.println(F("SH1106 allocation failed. Check wiring!"));
    for (;;) {} // Loop forever if initialization fails
  }

  // Initial layout setup
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SH110X_WHITE);
  display.setCursor(0, 0);
  display.println(F("Ultrasonic Monitor"));
  display.display();
  delay(1000);
}

float getDistance() {
  // Clear the trigger pin
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(5);

  // Send a 10 microsecond high pulse to trigger the sensor
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  // Read the echo pin pulse duration with a 25ms timeout (~400cm max range)
  long duration = pulseIn(ECHO_PIN, HIGH, 25000);

  // If timeout occurs or invalid return, flag as out of range
  if (duration == 0) {
    return -1.0;
  }

  // Calculate distance in centimeters (Speed of sound = 0.0343 cm/us, divided by 2 for round trip)
  float distance = duration * 0.0343 / 2.0;
  return distance;
}

void loop() {
  float distance = getDistance();

  // Clear previous data area on the OLED
  display.fillRect(0, 20, SCREEN_WIDTH, 44, SH110X_BLACK);

  // Print label
  display.setCursor(0, 20);
  display.setTextSize(1);
  display.setTextColor(SH110X_WHITE);
  display.print(F("Current Distance:"));

  // Print value in large text with validation bounds (HC-SR04 range is ~2cm to 400cm)
  display.setCursor(0, 36);
  display.setTextSize(2);

  if (distance < 2.0 || distance > 400.0 || distance == -1.0) {
    display.print(F("Out of Range"));
    Serial.println(F("Distance: Out of Range"));
  } else {
    display.print(distance, 1);
    display.print(F(" cm"));
    Serial.print(F("Distance: "));
    Serial.print(distance, 1);
    Serial.println(F(" cm"));
  }

  // Push updates to the physical screen
  display.display();

  // HC-SR04 requires at least 60ms between measurements to prevent echo overlap
  delay(100);
}