#include "ti_msp_dl_config.h"
#include "SH1106.h"
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

/* =====================================
 * MOBILE NUMBER
 * ===================================== */
#define MOBILE_NUMBER   "+917410747983"

#define RX_BUF_SIZE     512

static volatile uint32_t ms_ticks = 0;
static char rx_buf[RX_BUF_SIZE];

void SysTick_Handler(void)
{
    ms_ticks++;
}

static void delay_ms(uint32_t ms)
{
    uint32_t start = ms_ticks;
    while ((ms_ticks - start) < ms) {
    }
}

/* =====================================
 * OLED SCREENS
 * ===================================== */
static void show_screen(const char *l1, const char *l2, const char *l3, const char *l4)
{
    OLED_Clear();
    if (l1) { OLED_SetCursor(0, 0); OLED_Print(l1); }
    if (l2) { OLED_SetCursor(0, 2); OLED_Print(l2); }
    if (l3) { OLED_SetCursor(0, 4); OLED_Print(l3); }
    if (l4) { OLED_SetCursor(0, 6); OLED_Print(l4); }
    OLED_Update();
}

static void welcome_screen(void)
{
    OLED_Clear();
    OLED_SetCursor(5, 0);
    OLED_Print("Welcome to");
    OLED_SetCursor(6, 2);
    OLED_Print("AKADEMIKA");
    OLED_SetCursor(4, 4);
    OLED_Print("LAB SOLUTIONS");
    OLED_SetCursor(2, 6);
    OLED_Print("EMBEDDED IoT KIT");
    OLED_Update();

    delay_ms(3000);
}

static void title_screen(void)
{
    OLED_Clear();
    OLED_SetCursor(3, 2);
    OLED_Print("GSM EXPERIMENT");
    OLED_SetCursor(4, 4);
    OLED_Print("VOICE CALLING");
    OLED_Update();

    delay_ms(3000);
}

/* =====================================
 * UART0 HELPERS (GSM MODEM)
 * ===================================== */
static void uart_send_str(const char *str)
{
    while (*str != '\0') {
        DL_UART_Main_transmitDataBlocking(UART_0_INST, (uint8_t)(*str));
        str++;
    }
}

static void clear_uart(void)
{
    while (!DL_UART_Main_isRXFIFOEmpty(UART_0_INST)) {
        (void)DL_UART_Main_receiveData(UART_0_INST);
    }
}

static uint16_t read_response(uint32_t wait_ms)
{
    uint16_t idx = 0;
    uint32_t start = ms_ticks;

    memset(rx_buf, 0, sizeof(rx_buf));

    while ((ms_ticks - start) < wait_ms) {
        while (!DL_UART_Main_isRXFIFOEmpty(UART_0_INST)) {
            char c = (char)DL_UART_Main_receiveData(UART_0_INST);
            if (idx < (RX_BUF_SIZE - 1U)) {
                rx_buf[idx++] = c;
                rx_buf[idx] = '\0';
            }
        }
    }

    return idx;
}

static uint16_t send_at(const char *cmd, uint32_t wait_ms)
{
    clear_uart();
    uart_send_str(cmd);
    uart_send_str("\r\n");
    return read_response(wait_ms);
}

/* =====================================
 * MAIN PROGRAM
 * ===================================== */
int main(void)
{
    SYSCFG_DL_init();

    /* 1 ms SysTick timer */
    SysTick_Config(CPUCLK_FREQ / 1000U);

    /* Stabilize OLED and GSM power */
    delay_ms(1000);

    OLED_Init();
    OLED_Clear();

    welcome_screen();
    title_screen();

    /* STEP 1: INITIALIZATION */
    show_screen("GSM INITIALIZING", "Please wait...", NULL, NULL);
    delay_ms(2000);
    clear_uart();

    /* STEP 2: CHECK MODEM */
    send_at("AT", 2000);
    if (strstr(rx_buf, "OK") == NULL) {
        show_screen("GSM ERROR", "No AT response", "Check TX/RX wiring", NULL);
        while (1) {
        }
    }

    /* STEP 3: DISABLE ECHO */
    send_at("ATE0", 1000);

    /* STEP 4: SIM STATUS */
    send_at("AT+CPIN?", 2000);
    if (strstr(rx_buf, "READY") == NULL) {
        show_screen("SIM NOT READY", "Check SIM card", NULL, NULL);
        while (1) {
        }
    }

    /* STEP 5: SIGNAL STRENGTH */
    send_at("AT+CSQ", 1500);

    /* STEP 6: NETWORK REGISTRATION (4G CEREG, fallback to 2G/3G CREG) */
    send_at("AT+CEREG?", 2000);
    bool registered = (strstr(rx_buf, "+CEREG: 0,1") != NULL ||
                       strstr(rx_buf, "+CEREG: 0,5") != NULL ||
                       strstr(rx_buf, "+CEREG: 1,1") != NULL ||
                       strstr(rx_buf, "+CEREG: 1,5") != NULL);

    if (!registered) {
        send_at("AT+CREG?", 1500);
        registered = (strstr(rx_buf, "+CREG: 0,1") != NULL ||
                      strstr(rx_buf, "+CREG: 0,5") != NULL ||
                      strstr(rx_buf, "+CREG: 1,1") != NULL ||
                      strstr(rx_buf, "+CREG: 1,5") != NULL);
    }

    if (!registered) {
        show_screen("NETWORK ERROR", "Not registered", "Check antenna/SIM", NULL);
        while (1) {
        }
    }

    /* STEP 7: DIAL NUMBER */
    show_screen("NETWORK READY", "CALLING...", MOBILE_NUMBER, "Please wait");
    clear_uart();
    uart_send_str("ATD" MOBILE_NUMBER ";\r\n");

    delay_ms(1000);

    /* STEP 8: MONITOR CALL */
    show_screen("CALL INITIATED", "Waiting for", "call status...", NULL);

    while (1) {
        if (read_response(1000) > 0U) {
            if (strstr(rx_buf, "NO CARRIER") != NULL) {
                show_screen("CALL ENDED", "Disconnected", NULL, NULL);
                break;
            } else if (strstr(rx_buf, "BUSY") != NULL) {
                show_screen("LINE BUSY", "Call rejected", NULL, NULL);
                break;
            } else if (strstr(rx_buf, "NO ANSWER") != NULL) {
                show_screen("NO ANSWER", "Call timeout", NULL, NULL);
                break;
            } else if (strstr(rx_buf, "CONNECT") != NULL ||
                       strstr(rx_buf, "VOICE CALL: BEGIN") != NULL) {
                show_screen("CALL CONNECTED", "Voice active", NULL, NULL);
            }
        }
    }

    while (1) {
        delay_ms(1000);
    }
}