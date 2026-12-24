#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>

#define SCREEN_WIDTH   128
#define SCREEN-_HEIGHT  64
#define OLED_RESET     -1
#define SCREEN_ADDRESS 0x3C

#define SDA_PIN        8
#define SCL_PIN        9

#define SLP_PIN        4
#define IN1_PIN        5
#define IN2_PIN        6
#define IN3_PIN        7
#define IN4_PIN        15

#define PHASE_MS       1500
#define MOTOR_SPEED    180

Adafruit_SH1106G display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

unsigned long lastSwitchTime = 0;
uint8_t modeStep = 0;

void printCentered(const char *text, int y, int textSize) {
  display.setTextSize(textSize);
  int16_t x1, y1;
  uint16_t w, h;
  display.getTextBounds(text, 0, y, &x1, &y1, &w, &h);
  display.setCursor((SCREEN_WIDTH - w) / 2, y);
  display.println(text);
}

void welcomeScreen() {
  display.clearDisplay();
  display.setTextColor(SH110X_WHITE);

  printCentered("Welcome to", 2, 1);
  printCentered("Akademika", 17, 2);
  printCentered("Lab Solution", 37, 1);
  display.display();
  delay(5000);

  display.clearDisplay();
  printCentered("Embedded IoT Kit", 8, 1);
  display.drawLine(10, 23, 118, 23, SH110X_WHITE);
  printCentered("DRV8833 DC Motor", 32, 1);
  printCentered("ESP32-S3 Exp", 49, 1);
  display.display();
  delay(2500);
}

void setMotors(int pwmA, int pwmB) {
  if (pwmA > 0) {
    analogWrite(IN1_PIN, (uint8_t)pwmA);
    analogWrite(IN2_PIN, 0);
  } else if (pwmA < 0) {
    analogWrite(IN1_PIN, 0);
    analogWrite(IN2_PIN, (uint8_t)(-pwmA));
  } else {
    analogWrite(IN1_PIN, 0);
    analogWrite(IN2_PIN, 0);
  }

  if (pwmB > 0) {
    analogWrite(IN3_PIN, (uint8_t)pwmB);
    analogWrite(IN4_PIN, 0);
  } else if (pwmB < 0) {
    analogWrite(IN3_PIN, 0);
    analogWrite(IN4_PIN, (uint8_t)(-pwmB));
  } else {
    analogWrite(IN3_PIN, 0);
    analogWrite(IN4_PIN, 0);
  }
}

void updateDcScreen(const char *stateLabel, int spd) {
  display.clearDisplay();
  display.setTextColor(SH110X_WHITE);

  printCentered("DRV8833 DC Motor", 2, 1);
  display.drawLine(8, 13, 120, 13, SH110X_WHITE);

  display.setTextSize(1);
  display.setCursor(4, 18);
  display.println("Board: ESP32-S3");

  display.setCursor(4, 30);
  display.print("Mode : ");
  display.println(stateLabel);

  display.setCursor(4, 42);
  display.print("PWM  : ");
  display.println(spd);

  display.setCursor(4, 54);
  display.println("SLP  : HIGH (Active)");

  display.display();
}

void applyStep(uint8_t step) {
  switch (step % 4) {
    case 0:
      setMotors(MOTOR_SPEED, MOTOR_SPEED);
      updateDcScreen("FORWARD", MOTOR_SPEED);
      Serial.println("DC Motor: FORWARD");
      break;
    case 1:
      setMotors(-MOTOR_SPEED, -MOTOR_SPEED);
      updateDcScreen("REVERSE", MOTOR_SPEED);
      Serial.println("DC Motor: REVERSE");
      break;
    case 2:
      setMotors(MOTOR_SPEED, -MOTOR_SPEED);
      updateDcScreen("TURN A/B", MOTOR_SPEED);
      Serial.println("DC Motor: TURN");
      break;
    default:
      setMotors(0, 0);
      updateDcScreen("STOP", 0);
      Serial.println("DC Motor: STOP");
      break;
  }
}

void setup() {
  Serial.begin(9600);
  Wire.begin(SDA_PIN, SCL_PIN);

  pinMode(SLP_PIN, OUTPUT);
  pinMode(IN1_PIN, OUTPUT);
  pinMode(IN2_PIN, OUTPUT);
  pinMode(IN3_PIN, OUTPUT);
  pinMode(IN4_PIN, OUTPUT);

  digitalWrite(SLP_PIN, HIGH);
  setMotors(0, 0);

  if (!display.begin(SCREEN_ADDRESS, true)) {
    Serial.println("OLED initialization failed!");
    while (1) {
      delay(100);
    }
  }

  display.clearDisplay();
  display.display();
  welcomeScreen();

  applyStep(modeStep);
  lastSwitchTime = millis();
}

void loop() {
  if (millis() - lastSwitchTime >= PHASE_MS) {
    lastSwitchTime = millis();
    modeStep++;
    applyStep(modeStep);
  }
}