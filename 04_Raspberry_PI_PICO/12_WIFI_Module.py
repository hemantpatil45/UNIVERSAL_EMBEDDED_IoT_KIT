
from machine import Pin, UART, I2C
import time
import sh1106

# ==========================================
# RASPBERRY PI PICO + ESP-01 WIFI AP
# ==========================================

BAUD_RATE = 115200

AP_SSID = "Akademika_AP"
AP_PASS = "12345678"

# UART0
esp = UART(
    0,
    baudrate=BAUD_RATE,
    tx=Pin(0),
    rx=Pin(1),
    bits=8,
    parity=None,
    stop=1,
    timeout=100
)

# OLED SH1106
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

led = Pin(25, Pin.OUT)

# ==========================================
# OLED DISPLAY
# ==========================================

def display(title, lines=None):

    oled.fill(0)

    oled.text(title[:16], 0, 0)
    oled.hline(0, 10, 128, 1)

    if lines:
        for i, line in enumerate(lines[:6]):
            oled.text(str(line)[:16], 0, 14 + i * 8)

    oled.show()


def display_message(message):

    lines = []

    for i in range(0, len(message), 16):
        lines.append(message[i:i+16])

    display("WIFI STATUS", lines[-6:])


# ==========================================
# READ ESP RESPONSE
# ==========================================

def receive_response(timeout_ms=3000):

    response = ""
    buffer = ""

    start = time.ticks_ms()

    while time.ticks_diff(time.ticks_ms(), start) < timeout_ms:

        if esp.any():

            data = esp.read()

            if data:

                text = data.decode("utf-8", "replace")

                response += text
                buffer += text

                print(text, end="")

                while "\n" in buffer:

                    line, buffer = buffer.split("\n", 1)
                    line = line.strip()

                    if line:

                        display_message(line)

        time.sleep_ms(10)

    return response


# ==========================================
# SEND AT COMMAND
# ==========================================

def send_command(command, timeout_ms=3000):

    print("\nPICO TX >>", command)

    display("SENDING AT CMD", [
        command[i:i+16]
        for i in range(0, min(len(command), 96), 16)
    ])

    # Clear previous UART data
    while esp.any():
        esp.read()

    esp.write(command + "\r\n")

    print("ESP-01 RX <<")

    response = receive_response(timeout_ms)

    if "OK" in response:
        print("\n[SUCCESS]")
    elif response:
        print("\n[RESPONSE RECEIVED]")
    else:
        print("\n[NO RESPONSE]")

    return response


# ==========================================
# INITIALIZATION
# ==========================================

print("\n================================")
print(" AKADEMIKA LAB SOLUTIONS")
print(" PICO ESP-01 WIFI AP")
print("================================")

led.value(0)

display("WIFI INITIALIZING", [
    "ESP-01 MODULE",
    "UART: 9600",
    "Please wait..."
])

time.sleep(2)

# STEP 1: AT TEST
display("STEP 1/5", ["Testing ESP-01"])

r1 = send_command("AT", 2000)

if "OK" not in r1:
    display("ESP ERROR", ["No AT response", "Check wiring"])
    print("ESP communication failed.")
    raise Exception("ESP-01 not responding")

time.sleep(1)

# STEP 2: AP MODE
display("STEP 2/5", ["Setting AP mode"])

r2 = send_command("AT+CWMODE=2", 3000)

time.sleep(1)

# STEP 3: ACCESS POINT
display("STEP 3/5", ["Setting SSID"])

ap_command = (
    'AT+CWSAP="' +
    AP_SSID +
    '","' +
    AP_PASS +
    '",5,4'
)

r3 = send_command(ap_command, 5000)

time.sleep(1)

# STEP 4: MULTIPLE CONNECTIONS
display("STEP 4/5", ["Multiple clients"])

r4 = send_command("AT+CIPMUX=1", 3000)

time.sleep(1)

# STEP 5: IP ADDRESS
display("STEP 5/5", ["Getting IP"])

ip_info = send_command("AT+CIFSR", 3000)

# ==========================================
# WIFI READY
# ==========================================

led.value(1)

display("WIFI AP READY", [
    "Akademika_AP",
    "192.168.4.1",
    "Password:",
    "12345678",
    "PICO LED: ON"
])

print("\n================================")
print(" WIFI ACCESS POINT READY")
print("================================")
print("SSID     :", AP_SSID)
print("PASSWORD :", AP_PASS)
print("IP       : 192.168.4.1")
print("================================")

# ==========================================
# MANUAL AT COMMAND TERMINAL
# ==========================================

while True:

    try:

        command = input("\nWIFI AT> ").strip()

        if command:

            send_command(command, 5000)

            # Return to AP status after command
            time.sleep(1)

            display("WIFI AP READY", [
                AP_SSID,
                "192.168.4.1",
                "Password:",
                AP_PASS,
                "LED: ON"
            ])

    except KeyboardInterrupt:

        led.value(0)

        display("WIFI STOPPED", [
            "ESP-01 test ended"
        ])

        print("\nWiFi test stopped.")

        break
