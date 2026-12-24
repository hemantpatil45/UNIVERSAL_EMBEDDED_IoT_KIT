#include "ti_msp_dl_config.h"
#include "SH1106.h"
#include <stdint.h>
#include <string.h>

#define MAX_DISPLAY_LINES  6U
#define LINE_WIDTH         16U
#define NMEA_BUF_SIZE      128U

static volatile uint32_t ms_ticks = 0;

/* 6-line scrolling OLED buffer (16 chars + null terminator) */
static char display_lines[MAX_DISPLAY_LINES][LINE_WIDTH + 1U];
static uint8_t line_count = 0;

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
 * SCROLLING OLED DISPLAY HELPER
 * ===================================== */
static void push_display_line(const char *chunk)
{
    if (line_count < MAX_DISPLAY_LINES) {
        strncpy(display_lines[line_count], chunk, LINE_WIDTH);
        display_lines[line_count][LINE_WIDTH] = '\0';
        line_count++;
    } else {
        /* Shift all lines up by 1 */
        for (uint8_t i = 0; i < (MAX_DISPLAY_LINES - 1U); i++) {
            memcpy(display_lines[i], display_lines[i + 1U], LINE_WIDTH + 1U);
        }
        strncpy(display_lines[MAX_DISPLAY_LINES - 1U], chunk, LINE_WIDTH);
        display_lines[MAX_DISPLAY_LINES - 1U][LINE_WIDTH] = '\0';
    }
}

static void update_oled(const char *nmea_line)
{
    size_t len = strlen(nmea_line);
    if (len == 0U) {
        return;
    }

    /* Split long NMEA sentence into 16-character chunks */
    for (size_t i = 0; i < len; i += LINE_WIDTH) {
        char chunk[LINE_WIDTH + 1U];
        size_t copy_len = len - i;
        if (copy_len > LINE_WIDTH) {
            copy_len = LINE_WIDTH;
        }
        memcpy(chunk, &nmea_line[i], copy_len);
        chunk[copy_len] = '\0';
        push_display_line(chunk);
    }

    /* Redraw OLED */
    OLED_Clear();
    OLED_SetCursor(0, 0);
    OLED_Print("GPS RAW DATA");
    OLED_SetCursor(0, 1);
    OLED_Print("---------------------");

    for (uint8_t i = 0; i < line_count; i++) {
        OLED_SetCursor(0, (uint8_t)(2U + i));
        OLED_Print(display_lines[i]);
    }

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

    /* Stabilize OLED and GPS power */
    delay_ms(1000);

    OLED_Init();
    OLED_Clear();

    /* Startup screen */
    OLED_SetCursor(0, 0);
    OLED_Print("MSPM0 GPS MONITOR");
    OLED_SetCursor(0, 1);
    OLED_Print("---------------------");
    OLED_SetCursor(0, 3);
    OLED_Print("GPS INITIALIZING");
    OLED_SetCursor(0, 5);
    OLED_Print("Waiting for data...");
    OLED_Update();

    delay_ms(1000);

    char nmea_buf[NMEA_BUF_SIZE];
    uint16_t idx = 0;

    /* Continuous GPS NMEA reception */
    while (1) {
        while (!DL_UART_Main_isRXFIFOEmpty(UART_0_INST)) {
            char c = (char)DL_UART_Main_receiveData(UART_0_INST);

            if (c == '\n') {
                nmea_buf[idx] = '\0';
                if (idx > 0U) {
                    update_oled(nmea_buf);
                }
                idx = 0;
            } else if (c != '\r') {
                if (idx < (NMEA_BUF_SIZE - 1U)) {
                    nmea_buf[idx++] = c;
                }
            }
        }
    }
}