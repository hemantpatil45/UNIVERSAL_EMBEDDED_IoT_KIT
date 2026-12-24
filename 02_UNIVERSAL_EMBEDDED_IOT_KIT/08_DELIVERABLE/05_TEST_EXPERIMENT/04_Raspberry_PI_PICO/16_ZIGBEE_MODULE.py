
from machine import UART, Pin, I2C
import time
import sh1106

# OLED
i2c = I2C(0, scl=Pin(5), sda=Pin(4), freq=400000)
oled = sh1106.SH1106_I2C(128, 64, i2c, rotate=180)

def centered_text(text, y):
    x = max(0, (128 - len(text) * 8) // 2)
    oled.text(text, x, y)

def welcome_screen():
    oled.fill(0)
    centered_text("Welcome to", 5)
    centered_text("AKADEMIKA", 21)
    centered_text("LAB SOLUTIONS", 33)
    centered_text("EMBEDDED IoT KIT", 49)
    oled.show()
    time.sleep(3)

def title_screen():
    oled.fill(0)
    centered_text("ZIGBEE", 15)
    centered_text("BROADCAST TX", 35)
    oled.show()
    time.sleep(3)

# XBee UART0
zigbee = UART(
    0,
    baudrate=9600,
    tx=Pin(0),
    rx=Pin(1),
    bits=8,
    parity=None,
    stop=1
)

welcome_screen()
title_screen()

count = 0

while True:
    count += 1

    message = "HELLO FROM PICO {}".format(count)

    # Send broadcast data
    zigbee.write((message + "\r\n").encode())

    oled.fill(0)
    oled.text("ZIGBEE BROADCAST", 0, 0)
    oled.hline(0, 12, 128, 1)
    oled.text("MODE: TX", 0, 20)
    oled.text("DEST: FFFF", 0, 32)
    oled.text("PACKET: {}".format(count), 0, 44)
    oled.text("SENT OK", 0, 56)
    oled.show()

    print("Broadcast:", message)

    time.sleep(1)
