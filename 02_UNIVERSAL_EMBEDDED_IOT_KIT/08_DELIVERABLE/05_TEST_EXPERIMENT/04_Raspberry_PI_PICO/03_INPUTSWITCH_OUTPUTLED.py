
from machine import Pin, I2C
import time
import sh1106

# =====================================
# OLED CONFIGURATION
# =====================================
i2c = I2C(0, scl=Pin(5), sda=Pin(4), freq=400000)
oled = sh1106.SH1106_I2C(128, 64, i2c, rotate=180)

# =====================================
# SWITCH AND LED PINS
# Reusing previous keypad GPIO pins
# =====================================
sw_pins = [3, 2, 15, 14]
led_pins = [17, 28, 11, 10]

# Switches: Input with internal pull-up
switches = [
    Pin(pin, Pin.IN, Pin.PULL_UP)
    for pin in sw_pins
]

# LEDs: Output
leds = [
    Pin(pin, Pin.OUT)
    for pin in led_pins
]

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

    centered_text("SWITCH AND LED", 32)
    centered_text("Experiment", 48)

    oled.show()
    time.sleep(3)

# =====================================
# ACTUAL EXPERIMENT SCREEN
# =====================================
def draw_dashboard(states):
    oled.fill(0)

    oled.text("AKADEMIKA LAB", 8, 0)
    oled.hline(0, 11, 128, 1)

    oled.text("SWITCH STATUS", 0, 14)
    oled.hline(0, 25, 128, 1)

    for i in range(4):
        y = 29 + (i * 9)

        oled.text("SW{}:".format(i + 1), 0, y)

        if states[i] == 0:
            oled.text("PRESSED (ON)", 48, y)
        else:
            oled.text("OPEN (OFF)", 48, y)

    oled.show()

# =====================================
# INITIALIZATION
# =====================================
for led in leds:
    led.value(0)

print("================================")
print("AKADEMIKA LAB SOLUTIONS")
print("4 SWITCH AND LED EXPERIMENT")
print("================================")

welcome_screen()
experiment_screen()

# =====================================
# MAIN PROGRAM
# =====================================
while True:

    states = []

    for i in range(4):

        # Read switch
        sw_state = switches[i].value()

        # LOW = Pressed, HIGH = Released
        states.append(sw_state)

        # LED ON when switch is pressed
        leds[i].value(1 if sw_state == 0 else 0)

    # Serial Monitor output
    for i in range(4):
        if states[i] == 0:
            print("SW{}: PRESSED | LED{}: ON".format(i + 1, i + 1))
        else:
            print("SW{}: OPEN | LED{}: OFF".format(i + 1, i + 1))

    print("--------------------------------")

    # Update OLED
    draw_dashboard(states)

    time.sleep_ms(100)
