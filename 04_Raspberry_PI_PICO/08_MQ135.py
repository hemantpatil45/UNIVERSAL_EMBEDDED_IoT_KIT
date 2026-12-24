
from machine import Pin, ADC, I2C
import time
import sh1106

# =====================================
# OLED CONFIGURATION
# =====================================
i2c = I2C(0, scl=Pin(5), sda=Pin(4), freq=400000)
oled = sh1106.SH1106_I2C(128, 64, i2c, rotate=180)

# =====================================
# MQ135 SENSOR CONFIGURATION
# =====================================
mq135 = ADC(Pin(26))  # GP26 = ADC0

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

    centered_text("MQ-135 AIR QUALITY", 32)
    centered_text("Experiment", 48)

    oled.show()
    time.sleep(3)

# =====================================
# READ MQ135 SENSOR
# =====================================
def read_mq135():

    # Average 10 ADC samples
    total = 0

    for i in range(10):
        total += mq135.read_u16()
        time.sleep_ms(5)

    raw = total // 10

    # Convert ADC reading to millivolts
    millivolts = (raw * 3300) / 65535

    voltage = millivolts / 1000

    return raw, millivolts, voltage

# =====================================
# OLED DASHBOARD
# =====================================
def draw_dashboard(raw, voltage):

    oled.fill(0)

    # Header
    oled.text("AKADEMIKA LAB", 8, 0)
    oled.hline(0, 11, 128, 1)

    oled.text("MQ-135 AIR QUALITY", 0, 15)
    oled.hline(0, 26, 128, 1)

    # ADC value
    oled.text("Raw ADC:", 0, 30)
    oled.text(str(raw), 75, 30)

    # Voltage
    oled.text("Voltage:", 0, 41)
    oled.text("{:.2f} V".format(voltage), 75, 41)

    # Basic relative indication
    oled.text("Air Status:", 0, 53)

    if raw < 24000:
        oled.text("GOOD", 80, 53)

    elif raw < 49000:
        oled.text("MODERATE", 70, 53)

    else:
        oled.text("HIGH", 88, 53)

    oled.show()

# =====================================
# INITIALIZATION
# =====================================
oled.fill(0)
oled.show()

led.value(1)

print("================================")
print("AKADEMIKA LAB SOLUTIONS")
print("MQ-135 AIR QUALITY EXPERIMENT")
print("================================")

welcome_screen()
experiment_screen()

# =====================================
# MAIN PROGRAM
# =====================================
while True:

    raw, mv, voltage = read_mq135()

    print("--------------------------------")
    print("ADC Raw:", raw)
    print("Voltage:", round(voltage, 3), "V")

    if raw < 24000:
        print("Air Status: GOOD")
    elif raw < 49000:
        print("Air Status: MODERATE")
    else:
        print("Air Status: HIGH")

    draw_dashboard(raw, voltage)

    time.sleep(1)
