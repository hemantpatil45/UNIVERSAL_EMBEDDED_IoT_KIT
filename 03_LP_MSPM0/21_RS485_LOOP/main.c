#include "ti_msp_dl_config.h"
#include "SH1106.h"
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

/* ============================================================================
 * SOFTWARE UART & RS-485 PIN DEFINITIONS (PA8 FOR DI + GPIO_GRP_0_CONTROL)
 * ============================================================================ */
#define SW_UART_TX_PORT      GPIOA
#define SW_UART_TX_PIN       (DL_GPIO_PIN_8 | GPIO_GRP_0_TX1_PIN)

#define SW_UART_RX_PORT      GPIO_GRP_0_PORT
#define SW_UART_RX_PIN       GPIO_GRP_0_RX1_PIN      /* PA13 */

#define RS485_CTRL_PORT      GPIO_GRP_0_PORT
#define RS485_CTRL_PIN       GPIO_GRP_0_CONTROL_PIN  /* RS-485 DE / CONTROL */

#define SW_UART_BAUD         9600UL
#define BIT_CYCLES           (CPUCLK_FREQ / SW_UART_BAUD)
#define HALF_BIT_CYCLES      (BIT_CYCLES / 2U)

typedef struct {
    const uint8_t *data;
    uint16_t len;
} Rs485TestCase_t;

#define NUM_TESTS 5U

static volatile uint32_t ms_ticks = 0U;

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

/* ============================================================================
 * TEST DATA (INCLUDING BINARY 0x55 / 0xAA / 0x00 / 0xFF)
 * ============================================================================ */
static const uint8_t test_bin[] = { 0x55U, 0xAAU, 0x00U, 0xFFU };

static const Rs485TestCase_t test_cases[NUM_TESTS] = {
    { (const uint8_t *)"HELLO",        5U  },
    { (const uint8_t *)"AKADEMIKA",    9U  },
    { (const uint8_t *)"RS485 TEST 1", 12U },
    { (const uint8_t *)"1234567890",   10U },
    { test_bin,                        4U  }
};

/* ============================================================================
 * OLED SCREENS
 * ============================================================================ */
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

    delay_ms(3000U);
}

static void title_screen(void)
{
    OLED_Clear();
    OLED_SetCursor(3, 2);
    OLED_Print("RS485 SW-UART");
    OLED_SetCursor(4, 4);
    OLED_Print("LOOPBACK TEST");
    OLED_Update();

    delay_ms(2000U);
}

/* ============================================================================
 * SOFTWARE UART + RS-485 LOOPBACK DRIVER (9600 8N1, PA8 = DI)
 * ============================================================================ */
static void sw_uart_rs485_init(void)
{
    /* Ensure PA8 (IOMUX_PINCM19) is configured as output for DI */
    DL_GPIO_initDigitalOutput(IOMUX_PINCM19);
    DL_GPIO_enableOutput(SW_UART_TX_PORT, SW_UART_TX_PIN);

    /* Enable internal pull-up on RX1 (PA13) so RO never floats when tri-stated */
    DL_GPIO_initDigitalInputFeatures(GPIO_GRP_0_RX1_IOMUX,
        DL_GPIO_INVERSION_DISABLE, DL_GPIO_RESISTOR_PULL_UP,
        DL_GPIO_HYSTERESIS_DISABLE, DL_GPIO_WAKEUP_DISABLE);

    /* Disable SysConfig's RX1 edge interrupt during polled bit-bang RX */
    DL_GPIO_disableInterrupt(SW_UART_RX_PORT, SW_UART_RX_PIN);
    DL_GPIO_clearInterruptStatus(SW_UART_RX_PORT, SW_UART_RX_PIN);

    /* UART idle state = HIGH (requires external pull-up on PA8); CONTROL = LOW */
    DL_GPIO_setPins(SW_UART_TX_PORT, SW_UART_TX_PIN);
    DL_GPIO_clearPins(RS485_CTRL_PORT, RS485_CTRL_PIN);
}

static bool sw_uart_loopback_byte(uint8_t tx_byte, uint8_t *rx_byte)
{
    uint8_t rx_val = 0U;

    /* Mask interrupts for ~1.04 ms so SysTick does not jitter 9600-baud timing */
    __disable_irq();

    /* 1. Start Bit (Logic 0) */
    DL_GPIO_clearPins(SW_UART_TX_PORT, SW_UART_TX_PIN);
    delay_cycles(HALF_BIT_CYCLES);
    uint32_t start_bit = DL_GPIO_readPins(SW_UART_RX_PORT, SW_UART_RX_PIN);
    delay_cycles(HALF_BIT_CYCLES);

    /* 2. 8 Data Bits (LSB First) */
    for (uint8_t bit = 0U; bit < 8U; bit++) {
        if (((tx_byte >> bit) & 0x01U) != 0U) {
            DL_GPIO_setPins(SW_UART_TX_PORT, SW_UART_TX_PIN);
        } else {
            DL_GPIO_clearPins(SW_UART_TX_PORT, SW_UART_TX_PIN);
        }

        delay_cycles(HALF_BIT_CYCLES);
        if (DL_GPIO_readPins(SW_UART_RX_PORT, SW_UART_RX_PIN) != 0U) {
            rx_val |= (uint8_t)(1U << bit);
        }
        delay_cycles(HALF_BIT_CYCLES);
    }

    /* 3. Stop Bit (Logic 1) */
    DL_GPIO_setPins(SW_UART_TX_PORT, SW_UART_TX_PIN);
    delay_cycles(HALF_BIT_CYCLES);
    uint32_t stop_bit = DL_GPIO_readPins(SW_UART_RX_PORT, SW_UART_RX_PIN);
    delay_cycles(HALF_BIT_CYCLES);

    __enable_irq();

    /* Verify Start = 0 and Stop = 1 so missing pull-up on PA8 fails cleanly */
    if ((start_bit != 0U) || (stop_bit == 0U)) {
        return false;
    }

    *rx_byte = rx_val;
    return true;
}

static uint16_t rs485_transfer_loopback(const uint8_t *tx_data, uint8_t *rx_buf, uint16_t len)
{
    uint16_t rx_count = 0U;

    /* Enable RS-485 Driver (CONTROL / DE = HIGH) */
    DL_GPIO_setPins(RS485_CTRL_PORT, RS485_CTRL_PIN);
    delay_cycles(320U); /* ~10 us transceiver enable settle time */

    for (uint16_t i = 0U; i < len; i++) {
        uint8_t rx_byte = 0U;
        if (sw_uart_loopback_byte(tx_data[i], &rx_byte)) {
            rx_buf[rx_count++] = rx_byte;
        } else {
            break;
        }
    }

    /* Return RS-485 transceiver to Receive/Idle mode (CONTROL / DE = LOW) */
    delay_cycles(320U);
    DL_GPIO_clearPins(RS485_CTRL_PORT, RS485_CTRL_PIN);

    return rx_count;
}

static void run_rs485_loopback_tests(void)
{
    uint8_t passed = 0U;
    uint8_t failed = 0U;
    uint8_t rx_buf[32];
    char line[22];

    for (uint8_t idx = 0U; idx < NUM_TESTS; idx++) {
        const uint8_t *tx_data = test_cases[idx].data;
        uint16_t tx_len = test_cases[idx].len;

        memset(rx_buf, 0, sizeof(rx_buf));

        uint16_t rx_len = rs485_transfer_loopback(tx_data, rx_buf, tx_len);

        const char *status;
        if ((rx_len == tx_len) && (memcmp(rx_buf, tx_data, tx_len) == 0)) {
            passed++;
            status = "PASS";
        } else {
            failed++;
            status = "FAIL";
        }

        OLED_Clear();
        OLED_SetCursor(3, 0);
        OLED_Print("RS485 LOOPBACK");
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

        delay_ms(1000U);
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

    OLED_SetCursor(6, 6);
    if (failed == 0U) {
        OLED_Print("RS485 PASS");
    } else {
        OLED_Print("RS485 FAIL");
    }
    OLED_Update();
}

/* ============================================================================
 * MAIN PROGRAM
 * ============================================================================ */
int main(void)
{
    SYSCFG_DL_init();

    /* 1 ms SysTick timer */
    SysTick_Config(CPUCLK_FREQ / 1000U);

    sw_uart_rs485_init();

    /* Stabilize OLED power and I2C lines */
    delay_ms(1000U);

    OLED_Init();
    OLED_Clear();

    welcome_screen();
    title_screen();
    run_rs485_loopback_tests();

    while (1) {
        delay_ms(1000U);
    }
}