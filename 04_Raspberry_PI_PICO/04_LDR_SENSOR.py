
from machine import Pin, ADC, I2C
import time
import sh1106

# =====================================
# OLED CONFIGURATION
# =====================================
i2c = I2C(0, scl=Pin(5), sda=Pin(4), freq=400000)
oled = sh1106.SH1106_I2C(128, 64, i2c, rotate=180)

# =====================================
# LDR SENSOR CONFIGURATION
# =====================================
ldr = ADC(Pin(26))       # GP26 = ADC0

# =====================================
# ONBOARD LED
# =====================================
led = Pin(25, Pin.OUT)

# =====================================
# DISPLAY HELPER
# =====================================
def centered_text(text, y):
    x = (128 - len(text) * 8) // 2
    oled.text(text, x, y)

# =====================================
# WELCOME SCREEN (3 SECONDS)
# =====================================
def welcome_screen():
    oled.fill(0)

  
def welcome_screen():
    oled.fill(0)

  
def welcome_screen():
    oled.fill(0)

    centered_text("Welcome to", 5)
    centered_text("AKADEMIKA", 21)
    centered_text("LAB SOLUTIONS", 33)
    centered_text("EMBEDDED IoT KIT", 49)

  


    oled.show()
    time.sleep(3)

# =====================================
# EXPERIMENT NAME (3 SECONDS)
# =====================================
def experiment_screen():
    oled.fill(0)

    centered_text("Embedded IoT Kit", 5)
    oled.hline(10, 20, 108, 1)

    centered_text("LDR LIGHT SENSOR", 32)
    centered_text("Experiment", 48)

    oled.show()
    time.sleep(3)

# =====================================
# READ LDR SENSOR
# =====================================

def read_ldr():
    raw = ldr.read_u16()

    millivolts = (raw * 3300) // 65535

    DARK_ADC = 57694
    BRIGHT_ADC = 65535

    light_percent = (
        (raw - DARK_ADC) * 100 /
        (BRIGHT_ADC - DARK_ADC)
    )

    light_percent = max(0, min(100, light_percent))

    return raw, millivolts, light_percent

# =====================================
# LIVE OLED DASHBOARD
# =====================================
def draw_dashboard(light_percent, millivolts, raw):

    oled.fill(0)

    # Header
    oled.text("AKADEMIKA LAB", 8, 0)
    oled.hline(0, 11, 128, 1)

    # Experiment name
    oled.text("LDR LIGHT SENSOR", 0, 15)
    oled.hline(0, 26, 128, 1)

    # Light intensity
    oled.text("Intensity:", 0, 30)
    oled.text("{:.1f} %".format(light_percent), 75, 30)

    # Status
    oled.text("Status:", 0, 42)

    if light_percent < 30:
        oled.text("Dark / Night", 50, 42)

    elif light_percent < 70:
        oled.text("Moderate", 50, 42)

    else:
        oled.text("Bright", 50, 42)

    # Voltage
    oled.text("Voltage: {} mV".format(millivolts), 0, 54)

    oled.show()

# =====================================
# INITIALIZATION
# =====================================
oled.fill(0)
oled.show()

led.value(1)

print("================================")
print(" AKADEMIKA LAB SOLUTIONS")
print(" LDR LIGHT SENSOR EXPERIMENT")
print("================================")

welcome_screen()
experiment_screen()

# =====================================
# MAIN PROGRAM
# =====================================
while True:

    raw, millivolts, light_percent = read_ldr()

    print("--------------------------------")
    print("ADC Raw:", raw)
    print("Voltage:", millivolts, "mV")
    print("Light Intensity:", round(light_percent, 1), "%")

    draw_dashboard(light_percent, millivolts, raw)

    time.sleep(1)
