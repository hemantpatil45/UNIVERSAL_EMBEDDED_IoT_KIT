
import time
from machine import Pin, UART, I2C
import sh1106

# ---------- OLED ----------
i2c = I2C(0, scl=Pin(5), sda=Pin(4), freq=400000)
oled = sh1106.SH1106_I2C(128, 64, i2c, rotate=180)

def centered_text(text, y):
    x = max(0, (128 - len(text) * 8) // 2)
    oled.text(text, x, y)

# ---------- WELCOME ----------
def welcome_screen():
    oled.fill(0)
    centered_text("Welcome to", 5)
    centered_text("AKADEMIKA", 21)
    centered_text("LAB SOLUTIONS", 33)
    centered_text("EMBEDDED IoT KIT", 49)
    oled.show()
    time.sleep(3)

welcome_screen()

# ---------- TITLE ----------
oled.fill(0)
centered_text("UART LOOPBACK", 20)
centered_text("TEST", 36)
oled.show()
time.sleep(2)

# ---------- UART0 ----------
uart = UART(
    0,
    baudrate=9600,
    tx=Pin(0),
    rx=Pin(1),
    bits=8,
    parity=None,
    stop=1
)

# Test data
test_data = [
    b"HELLO",
    b"AKADEMIKA",
    b"UART TEST 123",
    b"1234567890",
    bytes([0x55, 0xAA, 0x00, 0xFF]),
]

passed = 0
failed = 0

# ---------- LOOPBACK TEST ----------
for index, data in enumerate(test_data):

    # Clear previous receive data
    while uart.any():
        uart.read()

    # Transmit
    print("\nTEST:", index + 1)
    print("TX:", data)

    uart.write(data)
    time.sleep_ms(100)

    # Receive
    received = uart.read()

    print("RX:", received)

    # Compare
    if received == data:
        passed += 1
        status = "PASS"
    else:
        failed += 1
        status = "FAIL"

    print("RESULT:", status)

    # OLED display
    oled.fill(0)
    centered_text("UART LOOPBACK", 0)
    oled.text("TEST: " + str(index + 1), 0, 17)
    oled.text("TX: " + str(len(data)) + " BYTES", 0, 29)
    oled.text("RX: " + str(len(received or b"")), 0, 41)
    centered_text(status, 53)
    oled.show()

    time.sleep(1)

# ---------- FINAL RESULT ----------
oled.fill(0)
centered_text("TEST COMPLETE", 0)
oled.text("PASSED: " + str(passed), 0, 22)
oled.text("FAILED: " + str(failed), 0, 36)

if failed == 0:
    centered_text("UART PASS", 53)
else:
    centered_text("UART FAIL", 53)

oled.show()

print("\n--------------------")
print("UART LOOPBACK RESULT")
print("--------------------")
print("PASSED:", passed)
print("FAILED:", failed)
