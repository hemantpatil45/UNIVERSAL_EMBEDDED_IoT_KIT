
from machine import Pin, ADC, I2C
import time
import sh1106

# =====================================
# OLED CONFIGURATION
# =====================================
i2c = I2C(0, scl=Pin(5), sda=Pin(4), freq=400000)
oled = sh1106.SH1106_I2C(128, 64, i2c, rotate=180)

# =====================================
# LM35 SENSOR CONFIGURATION
# =====================================
lm35 = ADC(Pin(26))     # GP26 / ADC0

# Onboard LED
led = Pin(25, Pin.OUT)

# =====================================
# CENTERED TEXT
# =====================================
def centered_text(text, y):
    x = (128 - len(text) * 8) // 2
    oled.text(text, x, y)

# =====================================
# WELCOME SCREEN
# =====================================
def welcome_screen():
    oled.fill(0)

    centered_text("Welcome to", 5)
    centered_text("AKADEMIKA", 21)
    centered_text("LAB SOLUTIONS", 33)
    centered_text("EMBEDDED IoT KIT", 49)

    oled.show()
    time.sleep(3)

# =====================================
# EXPERIMENT NAME SCREEN
# =====================================
def experiment_screen():
    oled.fill(0)

    centered_text("Embedded IoT Kit", 5)
    oled.hline(10, 20, 108, 1)

    centered_text("LM35 TEMPERATURE", 32)
    centered_text("Experiment", 48)

    oled.show()
    time.sleep(3)

# =====================================
# READ LM35 SENSOR
# =====================================
def read_temperature():

    # Average 10 ADC readings
    total = 0

    for i in range(10):
        total += lm35.read_u16()
        time.sleep_ms(5)

    raw = total // 10

    # Convert ADC reading into millivolts
    millivolts = (raw * 3300) / 65535

    # LM35 sensitivity = 10 mV per degree Celsius
    temperature_c = millivolts / 10.0

    # Celsius to Fahrenheit
    temperature_f = (temperature_c * 9 / 5) + 32

    return raw, millivolts, temperature_c, temperature_f

# =====================================
# OLED TEMPERATURE DASHBOARD
# =====================================
def draw_dashboard(raw, mv, temp_c, temp_f):

    oled.fill(0)

    # Header
    oled.text("AKADEMIKA LAB", 8, 0)
    oled.hline(0, 11, 128, 1)

    # Experiment title
    oled.text("LM35 TEMPERATURE", 0, 15)
    oled.hline(0, 26, 128, 1)

    # Temperature Celsius
    oled.text("Temp:", 0, 31)
    oled.text("{:.1f} C".format(temp_c), 65, 31)

    # Temperature Fahrenheit
    oled.text("Temp:", 0, 42)
    oled.text("{:.1f} F".format(temp_f), 65, 42)

    # Sensor voltage
    oled.text("Voltage: {:.0f} mV".format(mv), 0, 54)

    oled.show()

# =====================================
# INITIALIZATION
# =====================================
oled.fill(0)
oled.show()

led.value(1)

print("================================")
print(" AKADEMIKA LAB SOLUTIONS")
print(" LM35 TEMPERATURE EXPERIMENT")
print("================================")

welcome_screen()
experiment_screen()

# =====================================
# MAIN PROGRAM
# =====================================
while True:

    raw, mv, temp_c, temp_f = read_temperature()

    print("--------------------------------")
    print("ADC Raw:", raw)
    print("Voltage:", round(mv, 2), "mV")
    print("Temperature:", round(temp_c, 2), "C")
    print("Temperature:", round(temp_f, 2), "F")

    draw_dashboard(raw, mv, temp_c, temp_f)

    time.sleep(1)
