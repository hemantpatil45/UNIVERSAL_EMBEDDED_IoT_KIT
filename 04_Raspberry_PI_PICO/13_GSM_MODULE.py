
from machine import Pin, UART, I2C
import time
import sh1106

# =====================================
# OLED CONFIGURATION
# =====================================

i2c = I2C(0, scl=Pin(5), sda=Pin(4), freq=400000)

oled = sh1106.SH1106_I2C(
    128, 64, i2c, rotate=180
)

def centered_text(text, y):
    x = max(0, (128 - len(text) * 8) // 2)
    oled.text(text, x, y)

def show_screen(lines):
    oled.fill(0)

    for text, y in lines:
        oled.text(text, 0, y)

    oled.show()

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
# EXPERIMENT TITLE
# =====================================

def title_screen():
    oled.fill(0)

    centered_text("GSM EXPERIMENT", 15)
    centered_text("VOICE CALLING", 35)

    oled.show()
    time.sleep(3)

# =====================================
# GSM UART CONFIGURATION
# =====================================

gsm = UART(
    0,
    baudrate=115200,
    tx=Pin(0),
    rx=Pin(1),
    bits=8,
    parity=None,
    stop=1,
    timeout=100
)

# ENTER YOUR MOBILE NUMBER
MOBILE_NUMBER = "+917410747983"

# =====================================
# RESPONSE FUNCTIONS
# =====================================

def safe_decode(data):
    try:
        return data.decode()
    except:
        return str(data)

def clear_uart():
    while gsm.any():
        gsm.read()

def read_response(wait_ms=1500):

    response = b""
    start = time.ticks_ms()

    while time.ticks_diff(
        time.ticks_ms(), start
    ) < wait_ms:

        if gsm.any():

            data = gsm.read()

            if data:
                response += data

        time.sleep_ms(20)

    return response

def send_at(command, wait_ms=1500):

    print("\n>>", command)

    gsm.write((command + "\r\n").encode())

    response = read_response(wait_ms)

    print("<<", safe_decode(response))

    return response

# =====================================
# MAIN PROGRAM
# =====================================

welcome_screen()
title_screen()

try:

    # STEP 1: INITIALIZATION

    show_screen([
        ("GSM INITIALIZING", 5),
        ("Please wait...", 25)
    ])

    time.sleep(2)

    clear_uart()

    # STEP 2: CHECK MODEM

    response = send_at("AT", 2000)

    if b"OK" not in response:

        show_screen([
            ("GSM ERROR", 5),
            ("No AT response", 25)
        ])

        raise Exception("Modem not responding")

    # STEP 3: DISABLE ECHO

    send_at("ATE0", 1000)

    # STEP 4: SIM STATUS

    response = send_at("AT+CPIN?", 2000)

    if b"READY" not in response:

        show_screen([
            ("SIM NOT READY", 5),
            ("Check SIM card", 25)
        ])

        raise Exception("SIM not ready")

    # STEP 5: SIGNAL STRENGTH

    response = send_at("AT+CSQ", 1500)

    # STEP 6: NETWORK REGISTRATION

    response = send_at("AT+CEREG?", 2000)

    registered = (
        b"+CEREG: 0,1" in response or
        b"+CEREG: 0,5" in response or
        b"+CEREG: 1,1" in response or
        b"+CEREG: 1,5" in response
    )

    if not registered:

        response = send_at("AT+CREG?", 1500)

        registered = (
            b"+CREG: 0,1" in response or
            b"+CREG: 0,5" in response or
            b"+CREG: 1,1" in response or
            b"+CREG: 1,5" in response
        )

    if not registered:

        show_screen([
            ("NETWORK ERROR", 5),
            ("Not registered", 25)
        ])

        raise Exception("Network not registered")

    # STEP 7: DIAL NUMBER

    show_screen([
        ("NETWORK READY", 0),
        ("CALLING...", 18),
        (MOBILE_NUMBER[-13:], 35),
        ("Please wait", 51)
    ])

    print("\nCALLING:", MOBILE_NUMBER)

    clear_uart()

    gsm.write(
        ("ATD" + MOBILE_NUMBER + ";\r\n").encode()
    )

    # STEP 8: MONITOR CALL

    show_screen([
        ("CALL INITIATED", 5),
        ("Waiting for", 25),
        ("call status...", 40)
    ])

    while True:

        response = read_response(1000)

        if response:

            text = safe_decode(response)

            print("GSM:", text)

            if "NO CARRIER" in text:

                show_screen([
                    ("CALL ENDED", 10),
                    ("Disconnected", 30)
                ])

                break

            elif "BUSY" in text:

                show_screen([
                    ("LINE BUSY", 15),
                    ("Call rejected", 35)
                ])

                break

            elif "NO ANSWER" in text:

                show_screen([
                    ("NO ANSWER", 15),
                    ("Call timeout", 35)
                ])

                break

            elif "CONNECT" in text:

                show_screen([
                    ("CALL CONNECTED", 10),
                    ("Voice active", 30),
                    ("Ctrl+C to hangup", 48)
                ])

except KeyboardInterrupt:

    print("Hanging up...")

    gsm.write(b"AT+CHUP\r\n")

    time.sleep(1)

    show_screen([
        ("CALL DISCONNECTED", 10),
        ("Hangup successful", 35)
    ])

except Exception as e:

    print("ERROR:", e)

    show_screen([
        ("GSM ERROR", 10),
        ("Check Thonny", 30)
    ])

finally:

    print("GSM experiment stopped")
