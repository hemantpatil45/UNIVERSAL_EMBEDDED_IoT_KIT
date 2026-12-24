#include "ti_msp_dl_config.h"
#include "SH1106.h"
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

typedef struct {
    const uint8_t *data;
    uint16_t len;
} SpiTestCase_t;

#define NUM_TESTS 5U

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
static const uint8_t test_bin[] = { 0x55U, 0xAAU, 0x00U, 0xFFU };

static const SpiTestCase_t test_cases[NUM_TESTS] = {
    { (const uint8_t *)"HELLO",        5U  },
    { (const uint8_t *)"AKADEMIKA",    9U  },
    { (const uint8_t *)"SPI TEST 123", 12U },
    { (const uint8_t *)"1234567890",   10U },
    { test_bin,                        4U  }
};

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
    OLED_Print("SPI LOOPBACK");
    OLED_SetCursor(8, 4);
    OLED_Print("TEST");
    OLED_Update();

    delay_ms(2000);
}

/* ==========================================
 * SPI_0 FULL-DUPLEX LOOPBACK HELPER
 * ========================================== */
static void spi_flush_rx(void)
{
    while (!DL_SPI_isRXFIFOEmpty(SPI_0_INST)) {
        (void)DL_SPI_receiveData8(SPI_0_INST);
    }
}

static uint16_t spi_transfer_loopback(const uint8_t *tx_data, uint8_t *rx_buf, uint16_t len)
{
    uint16_t rx_count = 0U;

    spi_flush_rx();

    /* Assert manual CS pin configured in GPIO_GRP_1_CS */
    DL_GPIO_clearPins(GPIO_GRP_1_PORT, GPIO_GRP_1_CS_PIN);

    for (uint16_t i = 0U; i < len; i++) {
        while (!DL_SPI_isTXFIFOFull(SPI_0_INST)) {
            /* Wait until TX FIFO has space */
            break;
        }
        DL_SPI_transmitDataBlocking8(SPI_0_INST, tx_data[i]);

        uint32_t start = ms_ticks;
        while (DL_SPI_isRXFIFOEmpty(SPI_0_INST)) {
            if ((ms_ticks - start) >= 50U) {
                break;
            }
        }

        if (!DL_SPI_isRXFIFOEmpty(SPI_0_INST)) {
            rx_buf[rx_count++] = DL_SPI_receiveData8(SPI_0_INST);
        }
    }

    /* Wait until SPI controller finishes shifting out all bits */
    while (DL_SPI_isBusy(SPI_0_INST)) {
    }

    /* De-assert CS pin */
    DL_GPIO_setPins(GPIO_GRP_1_PORT, GPIO_GRP_1_CS_PIN);

    return rx_count;
}

static void run_spi_loopback_tests(void)
{
    uint8_t passed = 0U;
    uint8_t failed = 0U;
    uint8_t rx_buf[32];
    char line[22];

    for (uint8_t idx = 0U; idx < NUM_TESTS; idx++) {
        const uint8_t *tx_data = test_cases[idx].data;
        uint16_t tx_len = test_cases[idx].len;

        memset(rx_buf, 0, sizeof(rx_buf));

        uint16_t rx_len = spi_transfer_loopback(tx_data, rx_buf, tx_len);

        const char *status;
        if (rx_len == tx_len && memcmp(rx_buf, tx_data, tx_len) == 0) {
            passed++;
            status = "PASS";
        } else {
            failed++;
            status = "FAIL";
        }

        OLED_Clear();
        OLED_SetCursor(4, 0);
        OLED_Print("SPI LOOPBACK");
        OLED_SetCursor(0, 1);
        OLED_Print("---------------------");

        snprintf(line, sizeof(line), "TEST: %u", (unsigned int)(idx + 1U));
        OLED_SetCursor(0, 2);
        OLED_Print(line);

        snprintf(line, sizeof(line), "TX: %u BYTES", (unsigned int)tx_len);
        OLED_SetCursor(0, 3);
        OLED_Print(line);

        snprintf(line, sizeof(line), "RX: %u BYTES", (unsigned int)rx_len);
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

    snprintf(line, sizeof(line), "PASSED: %u", (unsigned int)passed);
    OLED_SetCursor(0, 3);
    OLED_Print(line);

    snprintf(line, sizeof(line), "FAILED: %u", (unsigned int)failed);
    OLED_SetCursor(0, 4);
    OLED_Print(line);

    OLED_SetCursor(7, 6);
    if (failed == 0U) {
        OLED_Print("SPI PASS");
    } else {
        OLED_Print("SPI FAIL");
    }
    OLED_Update();
}

/* ==========================================
 * MAIN PROGRAM
 * ========================================== */
int main(void)
{
    SYSCFG_DL_init();

    /* 1 ms SysTick timer */
    SysTick_Config(CPUCLK_FREQ / 1000U);

    /* Default manual CS high (inactive) */
    DL_GPIO_setPins(GPIO_GRP_1_PORT, GPIO_GRP_1_CS_PIN);

    /* Stabilize OLED power and I2C lines */
    delay_ms(1000);

    OLED_Init();
    OLED_Clear();

    welcome_screen();
    title_screen();
    run_spi_loopback_tests();

    while (1) {
        delay_ms(1000);
    }
}