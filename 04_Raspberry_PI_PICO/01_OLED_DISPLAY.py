
from machine import Pin, I2C
import time
import sh1106

# I2C configuration
i2c = I2C(0, scl=Pin(5), sda=Pin(4), freq=400000)

# OLED configuration
oled = sh1106.SH1106_I2C(128, 64, i2c, rotate=180)
def centered_text(text, y):
    x = (128 - len(text) * 8) // 2
    oled.text(text, x, y)

def welcome_screen():

    oled.fill(0)

    # Screen 1
    centered_text("Welcome to", 5)
    centered_text("Akademika", 23)
    centered_text("Lab Solution", 43)

    oled.show()
    time.sleep(2)

    # Screen 2
    oled.fill(0)

    centered_text("Embedded IoT Kit", 8)
    oled.hline(10, 23, 108, 1)
    centered_text("I2C OLED Display", 34)
    centered_text("Experiment", 50)

    oled.show()

# Initialize display
oled.fill(0)
oled.show()

# Run welcome sequence
welcome_screen()

# Keep display active
while True:
    time.sleep(1)
