
from machine import Pin, I2C
import time
import dht
import sh1106

# -----------------------------
# PIN CONFIGURATION
# -----------------------------

DHT_PIN = 26

OLED_SDA = 4
OLED_SCL = 5

# -----------------------------
# DHT22 INITIALIZATION
# -----------------------------

sensor = dht.DHT22(Pin(DHT_PIN))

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
# STARTUP SCREEN
# -----------------------------

oled.fill(0)

oled.text("Raspberry Pi Pico", 0, 5)
oled.text("DHT22 Monitor", 16, 25)

oled.show()

time.sleep(2)

# -----------------------------
# MAIN LOOP
# -----------------------------

while True:

    try:

        # Read DHT22 sensor
        sensor.measure()

        temperature = sensor.temperature()
        humidity = sensor.humidity()

        # Serial monitor output
        print("----------------------")
        print("Temperature:", temperature, "C")
        print("Humidity:", humidity, "%")

        # Clear OLED
        oled.fill(0)

        # Header
        oled.text("DHT22 Monitor", 16, 3)
        oled.hline(0, 17, 128, 1)

        # Temperature
        oled.text("Temperature:", 0, 25)
        oled.text("{:.1f} C".format(temperature), 0, 38)

        # Humidity
        oled.text("Humidity:", 0, 50)
        oled.text("{:.1f} %".format(humidity), 75, 50)

        oled.show()

    except OSError as error:

        print("DHT22 Sensor Error:", error)

        oled.fill(0)
        oled.text("DHT22 Monitor", 16, 5)
        oled.hline(0, 18, 128, 1)
        oled.text("Sensor Error!", 8, 32)
        oled.text("Check Wiring", 8, 45)

        oled.show()

    # DHT22 minimum recommended reading interval
    time.sleep(2)
