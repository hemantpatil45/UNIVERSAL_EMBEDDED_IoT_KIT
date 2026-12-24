#include "ti_msp_dl_config.h"
#include "SH1106.h"
#include <stdio.h>
#include <stdint.h>

static volatile uint32_t ms_ticks = 0;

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
 * UART0 TRANSMIT HELPER (ZB / XBEE)
 * ===================================== */
static void zigbee_send_str(const char *str)
{
    while (*str != '\0') {
        DL_UART_Main_transmitDataBlocking(UART_0_INST, (uint8_t)(*str));
        str++;
    }
}

/* =====================================
 * OLED SCREENS
 * ===================================== */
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
    OLED_SetCursor(7, 2);
    OLED_Print("ZIGBEE");
    OLED_SetCursor(4, 4);
    OLED_Print("BROADCAST TX");
    OLED_Update();

    delay_ms(3000);
}

static void draw_tx_screen(uint32_t count)
{
    char line[22];

    OLED_Clear();
    OLED_SetCursor(2, 0);
    OLED_Print("ZIGBEE BROADCAST");
    OLED_SetCursor(0, 1);
    OLED_Print("---------------------");

    OLED_SetCursor(0, 2);
    OLED_Print("MODE: TX");

    OLED_SetCursor(0, 4);
    OLED_Print("DEST: FFFF");

    snprintf(line, sizeof(line), "PACKET: %lu", (unsigned long)count);
    OLED_SetCursor(0, 5);
    OLED_Print(line);

    OLED_SetCursor(0, 7);
    OLED_Print("SENT OK");

    OLED_Update();
}

/* =====================================
 * MAIN PROGRAM
 * ===================================== */
int main(void)
{
    SYSCFG_DL_init();

    /* 1 ms SysTick timer */
    SysTick_Config(CPUCLK_FREQ / 1000U);

    /* Stabilize OLED and ZigBee / XBee power */
    delay_ms(1000);

    OLED_Init();
    OLED_Clear();

    welcome_screen();
    title_screen();

    uint32_t count = 0;
    char payload[48];

    while (1) {
        count++;

        snprintf(payload, sizeof(payload), "HELLO FROM MSPM0 %lu\r\n", (unsigned long)count);
        zigbee_send_str(payload);

        draw_tx_screen(count);

        delay_ms(1000);
    }
}