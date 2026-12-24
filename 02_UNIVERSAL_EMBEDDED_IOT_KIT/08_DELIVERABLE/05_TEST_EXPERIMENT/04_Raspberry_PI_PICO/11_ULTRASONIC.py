
from machine import Pin, I2C, time_pulse_us
import time
import sh1106

# -----------------------------
# PIN CONFIGURATION
# -----------------------------

TRIG_PIN = 27
ECHO_PIN = 26

OLED_SDA = 4
OLED_SCL = 5

# -----------------------------
# ULTRASONIC INITIALIZATION
# -----------------------------

trig = Pin(TRIG_PIN, Pin.OUT)
echo = Pin(ECHO_PIN, Pin.IN)

trig.value(0)

# -----------------------------
# OLED INITIALIZATION
# -----------------------------

i2c = I2C(
    0,
    scl=Pin(OLED_SCL),
    sda=Pin(OLED_SDA),
    freq=100000
)

oled = sh1106.SH1106_I2C(
    128, 64, i2c,
    rotate=180
)

# -----------------------------
# DISTANCE MEASUREMENT
# -----------------------------

def get_distance():

    trig.value(0)
    time.sleep_us(5)

    trig.value(1)
    time.sleep_us(10)
    trig.value(0)

    try:
        duration = time_pulse_us(echo, 1, 25000)

        if duration <= 0:
            return -1

        distance = duration * 0.0343 / 2

        return distance

    except OSError:
        return -1

# -----------------------------
# STARTUP SCREEN
# -----------------------------

oled.fill(0)

oled.text("Ultrasonic", 24, 5)
oled.text("Distance Monitor", 8, 20)

oled.show()
time.sleep(1)

# -----------------------------
# MAIN LOOP
# -----------------------------

while True:

    distance = get_distance()

    oled.fill(0)

    oled.text("Ultrasonic Monitor", 0, 5)
    oled.hline(0, 18, 128, 1)

    oled.text("Current Distance:", 0, 27)

    if distance < 2 or distance > 400:

        oled.text("Out of Range", 0, 45)
        print("Out of Range")

    else:

        oled.text("{:.1f} cm".format(distance), 0, 45)
        print("Distance: {:.1f} cm".format(distance))

    oled.show()

    time.sleep(0.1)
