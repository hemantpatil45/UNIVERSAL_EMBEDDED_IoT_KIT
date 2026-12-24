
from machine import Pin, I2C
import time
import sh1106

# ==========================================
# RASPBERRY PI PICO
# 4x4 MATRIX KEYPAD + SH1106 OLED
# ==========================================

# ==========================================
# OLED CONFIGURATION
# ==========================================

i2c = I2C(
    0,
    scl=Pin(5),
    sda=Pin(4),
    freq=400000
)

oled = sh1106.SH1106_I2C(
    128,
    64,
    i2c,
    rotate=180
)

# ==========================================
# KEYPAD CONFIGURATION
# ROWS = INPUT
# COLUMNS = OUTPUT
# ==========================================

ROWS = 4
COLS = 4

# Row pins - INPUT
row_pins = [3, 2, 15, 14]

# Column pins - OUTPUT
col_pins = [17, 28, 11, 10]

# Key mapping
hexaKeys = [
    ['D', '#', '0', '*'],
    ['C', '9', '8', '7'],
    ['B', '6', '5', '4'],
    ['A', '3', '2', '1']
]

# ==========================================
# INITIALIZE ROW INPUTS
# ==========================================

rows = []

for pin_number in row_pins:

    pin = Pin(
        pin_number,
        Pin.IN,
        Pin.PULL_UP
    )

    rows.append(pin)

# ==========================================
# INITIALIZE COLUMN OUTPUTS
# ==========================================

cols = []

for pin_number in col_pins:

    pin = Pin(
        pin_number,
        Pin.OUT
    )

    pin.value(1)

    cols.append(pin)

# ==========================================
# OLED DISPLAY FUNCTIONS
# ==========================================

def centered_text(text, y):

    x = (128 - len(text) * 8) // 2

    oled.text(text, x, y)


def welcome_screen():

    oled.fill(0)

    centered_text("Welcome to", 5)
    centered_text("Akademika", 23)
    centered_text("Lab Solution", 43)

    oled.show()

    time.sleep(2)

    oled.fill(0)

    centered_text("Matrix Keypad", 8)
    oled.hline(10, 23, 108, 1)
    centered_text("4x4 Keypad", 34)
    centered_text("Experiment", 50)

    oled.show()

    time.sleep(2)


# ==========================================
# INITIAL DISPLAY
# ==========================================

oled.fill(0)
oled.show()

welcome_screen()


def show_initial_screen():

    oled.fill(0)

    oled.text("KEYPAD MONITOR", 0, 0)
    oled.hline(0, 12, 128, 1)

    oled.text("Waiting for", 0, 27)
    oled.text("input...", 0, 39)

    oled.show()


# ==========================================
# DISPLAY PRESSED KEY
# ==========================================

def show_pressed_key(key):

    oled.fill(0)

    oled.text("KEYPAD MONITOR", 0, 0)
    oled.hline(0, 12, 128, 1)

    oled.text("Pressed Key:", 0, 24)

    # Large key display
    oled.text("[ " + key + " ]", 32, 42)

    oled.show()


# ==========================================
# MATRIX KEYPAD SCANNING
# ROWS = INPUT
# COLUMNS = OUTPUT
# ==========================================

def scan_keypad():

    for c in range(COLS):

        # Set all columns HIGH
        for col in cols:
            col.value(1)

        # Activate current column LOW
        cols[c].value(0)

        time.sleep_us(100)

        for r in range(ROWS):

            # Check if row is LOW
            if rows[r].value() == 0:

                # Debounce
                time.sleep_ms(25)

                if rows[r].value() == 0:

                    pressed_key = hexaKeys[r][c]

                    print("Pressed Key:", pressed_key)

                    # Wait for key release
                    while rows[r].value() == 0:
                        time.sleep_ms(10)

                    cols[c].value(1)

                    return pressed_key

        # Deactivate current column
        cols[c].value(1)

    return None


# ==========================================
# STARTUP INFORMATION
# ==========================================

print("================================")
print(" RASPBERRY PI PICO")
print(" MATRIX KEYPAD MONITOR")
print("================================")

print("ROW INPUT PINS:", row_pins)
print("COLUMN OUTPUT PINS:", col_pins)

print("OLED SDA: GP4")
print("OLED SCL: GP5")

print("--------------------------------")
print("Waiting for keypad input...")
print("--------------------------------")

show_initial_screen()

# ==========================================
# MAIN LOOP
# ==========================================

while True:

    key = scan_keypad()

    if key is not None:

        show_pressed_key(key)

        time.sleep_ms(20)
