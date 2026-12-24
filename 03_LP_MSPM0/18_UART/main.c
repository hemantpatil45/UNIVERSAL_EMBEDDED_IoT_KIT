#include "ti_msp_dl_config.h"
#include "SH1106.h"
#include <stdio.h>
#include <stdint.h>
#include <string.h>

typedef struct {
    const uint8_t *data;
    uint8_t len;
} TestCase_t;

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

/* ==========================================
 * TEST DATA (including binary 0x00 / 0xFF)
 * ========================================== */
static const uint8_t test1[] = "HELLO";
static const uint8_t test2[] = "AKADEMIKA";
static const uint8_t test3[] = "UART TEST 123";
static const uint8_t test4[] = "1234567890";
static const uint8_t test5[] = { 0x55, 0xAA, 0x00, 0xFF };

static const TestCase_t test_cases[] = {
    { test1, 5  },
    { test2, 9  },
    { test3, 13 },
    { test4, 10 },
    { test5, 4  }
};

#define NUM_TESTS (sizeof(test_cases) / sizeof(test_cases[0]))

/* ==========================================
 * OLED SCREENS
 * ========================================== */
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
    OLED_SetCursor(4, 2);
    OLED_Print("UART LOOPBACK");
    OLED_SetCursor(8, 4);
    OLED_Print("TEST");
    OLED_Update();

    delay_ms(2000);
}

/* ==========================================
 * UART0 LOOPBACK HELPER
 * ========================================== */
static void uart_flush_rx(void)
{
    while (!DL_UART_Main_isRXFIFOEmpty(UART_0_INST)) {
        (void)DL_UART_Main_receiveData(UART_0_INST);
    }
}

static uint8_t uart_loopback_transfer(const uint8_t *tx_buf, uint8_t *rx_buf, uint8_t len)
{
    uint8_t rx_count = 0;

    uart_flush_rx();

    for (uint8_t i = 0; i < len; i++) {
        /* Transmit 1 byte */
        DL_UART_Main_transmitDataBlocking(UART_0_INST, tx_buf[i]);

        /* Wait up to 20 ms for the looped-back byte to arrive */
        uint32_t start = ms_ticks;
        while (DL_UART_Main_isRXFIFOEmpty(UART_0_INST)) {
            if ((ms_ticks - start) >= 20U) {
                break;
            }
        }

        if (!DL_UART_Main_isRXFIFOEmpty(UART_0_INST)) {
            rx_buf[rx_count++] = DL_UART_Main_receiveData(UART_0_INST);
        }
    }

    return rx_count;
}

/* ==========================================
 * MAIN PROGRAM
 * ========================================== */
int main(void)
{
    SYSCFG_DL_init();

    /* 1 ms SysTick timer */
    SysTick_Config(CPUCLK_FREQ / 1000U);

    /* Stabilize OLED power and I2C lines */
    delay_ms(1000);

    OLED_Init();
    OLED_Clear();

    welcome_screen();
    title_screen();

    uint8_t passed = 0;
    uint8_t failed = 0;
    uint8_t rx_buf[32];
    char line[22];

    for (uint8_t i = 0; i < NUM_TESTS; i++) {
        uint8_t tx_len = test_cases[i].len;
        memset(rx_buf, 0, sizeof(rx_buf));

        uint8_t rx_len = uart_loopback_transfer(test_cases[i].data, rx_buf, tx_len);

        const char *status;
        if (rx_len == tx_len && memcmp(rx_buf, test_cases[i].data, tx_len) == 0) {
            passed++;
            status = "PASS";
        } else {
            failed++;
            status = "FAIL";
        }

        /* Display per-test result */
        OLED_Clear();
        OLED_SetCursor(4, 0);
        OLED_Print("UART LOOPBACK");
        OLED_SetCursor(0, 1);
        OLED_Print("---------------------");

        snprintf(line, sizeof(line), "TEST: %u", (unsigned)(i + 1U));
        OLED_SetCursor(0, 2);
        OLED_Print(line);

        snprintf(line, sizeof(line), "TX: %u BYTES", (unsigned)tx_len);
        OLED_SetCursor(0, 3);
        OLED_Print(line);

        snprintf(line, sizeof(line), "RX: %u BYTES", (unsigned)rx_len);
        OLED_SetCursor(0, 4);
        OLED_Print(line);

        OLED_SetCursor(8, 6);
        OLED_Print(status);
        OLED_Update();

        delay_ms(1000);
    }

    /* Final Result Screen */
    OLED_Clear();
    OLED_SetCursor(4, 0);
    OLED_Print("TEST COMPLETE");
    OLED_SetCursor(0, 1);
    OLED_Print("---------------------");

    snprintf(line, sizeof(line), "PASSED: %u", (unsigned)passed);
    OLED_SetCursor(0, 3);
    OLED_Print(line);

    snprintf(line, sizeof(line), "FAILED: %u", (unsigned)failed);
    OLED_SetCursor(0, 4);
    OLED_Print(line);

    OLED_SetCursor(6, 6);
    if (failed == 0U) {
        OLED_Print("UART PASS");
    } else {
        OLED_Print("UART FAIL");
    }
    OLED_Update();

    while (1) {
        delay_ms(1000);
    }
}