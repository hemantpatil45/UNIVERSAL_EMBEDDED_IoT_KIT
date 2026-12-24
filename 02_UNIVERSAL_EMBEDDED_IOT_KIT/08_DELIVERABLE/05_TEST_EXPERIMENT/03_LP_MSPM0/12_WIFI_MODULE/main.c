#include "ti_msp_dl_config.h"
#include "SH1106.h"
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

/* ==========================================
 * WIFI AP CONFIGURATION
 * ========================================== */
#define AP_SSID     "Akad_AP"
#define AP_PASS     "12345678"

#define RX_BUF_SIZE 512

static volatile uint32_t ms_ticks = 0;
static char rx_buf[RX_BUF_SIZE];

/* 1 ms SysTick Interrupt */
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

/* ==========================================
 * OLED DISPLAY HELPER
 * ========================================== */
static void display_screen(const char *title,
                           const char *l1,
                           const char *l2,
                           const char *l3,
                           const char *l4,
                           const char *l5)
{
    OLED_Clear();

    if (title) {
        OLED_SetCursor(0, 0);
        OLED_Print(title);
    }
    OLED_SetCursor(0, 1);
    OLED_Print("---------------------");

    if (l1) { OLED_SetCursor(0, 2); OLED_Print(l1); }
    if (l2) { OLED_SetCursor(0, 3); OLED_Print(l2); }
    if (l3) { OLED_SetCursor(0, 4); OLED_Print(l3); }
    if (l4) { OLED_SetCursor(0, 5); OLED_Print(l4); }
    if (l5) { OLED_SetCursor(0, 6); OLED_Print(l5); }

    OLED_Update();
}

/* ==========================================
 * UART0 HELPERS (ESP-01)
 * ========================================== */
static void uart_send_str(const char *str)
{
    while (*str != '\0') {
        DL_UART_Main_transmitDataBlocking(UART_0_INST, (uint8_t)(*str));
        str++;
    }
}

static void uart_flush_rx(void)
{
    while (!DL_UART_Main_isRXFIFOEmpty(UART_0_INST)) {
        (void)DL_UART_Main_receiveData(UART_0_INST);
    }
}

static uint16_t esp_receive_response(uint32_t timeout_ms)
{
    uint16_t idx = 0;
    uint32_t start = ms_ticks;

    memset(rx_buf, 0, sizeof(rx_buf));

    while ((ms_ticks - start) < timeout_ms) {
        while (!DL_UART_Main_isRXFIFOEmpty(UART_0_INST)) {
            char c = (char)DL_UART_Main_receiveData(UART_0_INST);
            if (idx < (RX_BUF_SIZE - 1U)) {
                rx_buf[idx++] = c;
                rx_buf[idx] = '\0';
            }
        }

        /* Exit early once ESP-01 confirms OK or ERROR */
        if (strstr(rx_buf, "OK\r\n") != NULL || strstr(rx_buf, "ERROR\r\n") != NULL) {
            delay_ms(50);
            break;
        }
    }

    return idx;
}

static bool esp_send_command(const char *cmd, uint32_t timeout_ms)
{
    display_screen("SENDING AT CMD", cmd, NULL, NULL, NULL, NULL);

    uart_flush_rx();
    uart_send_str(cmd);
    uart_send_str("\r\n");

    esp_receive_response(timeout_ms);

    return (strstr(rx_buf, "OK") != NULL);
}

/* ==========================================
 * MAIN PROGRAM
 * ========================================== */
int main(void)
{
    SYSCFG_DL_init();

    /* Configure SysTick for 1 ms ticks (32 MHz / 1000 = 32000) */
    SysTick_Config(CPUCLK_FREQ / 1000U);

    /* Stabilize OLED and ESP-01 power */
    delay_ms(1000);

    OLED_Init();
    OLED_Clear();

    display_screen("WIFI INITIALIZING",
                   "ESP-01 MODULE",
                   "UART: 115200",
                   "Please wait...",
                   NULL, NULL);
    delay_ms(2000);

    /* STEP 1: AT TEST */
    display_screen("STEP 1/5", "Testing ESP-01", NULL, NULL, NULL, NULL);
    if (!esp_send_command("AT", 2000)) {
        display_screen("ESP ERROR",
                       "No AT response",
                       "Check TX/RX wiring",
                       "and 3.3V power",
                       NULL, NULL);
        while (1) {
        }
    }
    delay_ms(1000);

    /* STEP 2: AP MODE */
    display_screen("STEP 2/5", "Setting AP mode", NULL, NULL, NULL, NULL);
    esp_send_command("AT+CWMODE=2", 3000);
    delay_ms(1000);

    /* STEP 3: ACCESS POINT */
    display_screen("STEP 3/5", "Setting SSID", AP_SSID, NULL, NULL, NULL);
    esp_send_command("AT+CWSAP=\"" AP_SSID "\",\"" AP_PASS "\",5,4", 5000);
    delay_ms(1000);

    /* STEP 4: MULTIPLE CONNECTIONS */
    display_screen("STEP 4/5", "Multiple clients", NULL, NULL, NULL, NULL);
    esp_send_command("AT+CIPMUX=1", 3000);
    delay_ms(1000);

    /* STEP 5: IP ADDRESS */
    display_screen("STEP 5/5", "Getting IP", NULL, NULL, NULL, NULL);
    esp_send_command("AT+CIFSR", 3000);

    /* WIFI READY */
    display_screen("WIFI AP READY",
                   AP_SSID,
                   "192.168.4.1",
                   "Password:",
                   AP_PASS,
                   "STATUS: ONLINE");

    while (1) {
        delay_ms(1000);
    }
}