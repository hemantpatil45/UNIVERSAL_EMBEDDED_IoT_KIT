
from machine import Pin, I2C
import time
import sh1106

# -----------------------------
# PIN CONFIGURATION
# -----------------------------

OLED_SDA = 4
OLED_SCL = 5
TOUCH_PIN = 26

# -----------------------------
# I2C CONFIGURATION
# -----------------------------

i2c = I2C(
    0,
    scl=Pin(OLED_SCL),
    sda=Pin(OLED_SDA),
    freq=100000
)

# -----------------------------
# OLED INITIALIZATION
# -----------------------------

oled = sh1106.SH1106_I2C(
    128, 64, i2c,
    rotate=180
)

# -----------------------------
# TOUCH SENSOR
# -----------------------------

touch = Pin(TOUCH_PIN, Pin.IN)

# -----------------------------
# STARTUP SCREEN
# -----------------------------

oled.fill(0)

oled.text("Raspberry Pi Pico", 0, 0)
oled.text("OLED: SH1106", 0, 16)

oled.show()
time.sleep(2)

# -----------------------------
# MAIN LOOP
# -----------------------------

while True:

    sensor_state = touch.value()

    # Clear previous status
    oled.fill_rect(0, 32, 128, 20, 0)

    if sensor_state == 1:

        oled.text("Touch Detected", 0, 32)
        print("Touch Detected")

    else:

        oled.text("No Touch Detected", 0, 32)
        print("No Touch Detected")

    oled.show()

    time.sleep(0.1)
