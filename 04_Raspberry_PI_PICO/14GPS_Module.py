
from machine import UART, Pin, I2C
import time
import sh1106

# =====================================
# GPS UART CONFIGURATION
# =====================================

gps = UART(
    0,
    baudrate=9600,
    tx=Pin(0),
    rx=Pin(1),
    bits=8,
    parity=None,
    stop=1,
    timeout=100
)

# =====================================
# OLED SH1106 CONFIGURATION
# =====================================

i2c = I2C(
    0,
    scl=Pin(5),
    sda=Pin(4),
    freq=100000
)

oled = sh1106.SH1106_I2C(
    128,
    64,
    i2c,
    rotate=180
)

oled.fill(0)
oled.text("PICO GPS MONITOR", 0, 0)
oled.hline(0, 10, 128, 1)
oled.text("GPS INITIALIZING", 0, 25)
oled.show()

# =====================================
# GPS DATA DISPLAY
# =====================================

display_lines = []

def update_oled(line):

    line = line.strip()

    if not line:
        return

    # Split long NMEA sentences
    for i in range(0, len(line), 16):
        display_lines.append(line[i:i+16])

    # Keep only recent lines
    if len(display_lines) > 6:
        display_lines.pop(0)

    oled.fill(0)

    oled.text("GPS RAW DATA", 0, 0)
    oled.hline(0, 10, 128, 1)

    for index, text in enumerate(display_lines):
        oled.text(text[:16], 0, 14 + index * 8)

    oled.show()


# =====================================
# STARTUP INFORMATION
# =====================================

print("================================")
print(" RASPBERRY PI PICO GPS MONITOR")
print("================================")
print("UART    : UART0")
print("RX      : GP1")
print("TX      : GP0")
print("BAUD    : 9600")
print("OLED    : SH1106")
print("SDA     : GP4")
print("SCL     : GP5")
print("--------------------------------")
print("Waiting for GPS data...")
print("--------------------------------")

time.sleep(1)

# =====================================
# CONTINUOUS GPS DATA RECEPTION
# =====================================

buffer = ""

while True:

    if gps.any():

        data = gps.read()

        if data:

            text = data.decode(
                "utf-8", "replace"
            )

            # Print original received data
            print(text, end="")

            # Process complete NMEA lines
            buffer += text

            while "\n" in buffer:

                line, buffer = buffer.split("\n", 1)

                line = line.strip()

                if line:
                    update_oled(line)

    time.sleep_ms(10)
