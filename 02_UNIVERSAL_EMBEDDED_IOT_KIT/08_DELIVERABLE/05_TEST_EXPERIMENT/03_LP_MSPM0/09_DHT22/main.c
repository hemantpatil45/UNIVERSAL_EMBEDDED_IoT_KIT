#include "ti_msp_dl_config.h"
#include "SH1106.h"
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

static void delay_ms(uint32_t ms)
{
    while (ms--) {
        delay_cycles(CPUCLK_FREQ / 1000U);
    }
}

static void delay_us(uint32_t us)
{
    delay_cycles((CPUCLK_FREQ / 1000000U) * us);
}

/* =====================================
 * DHT22 1-WIRE BIT-BANG DRIVER
 * ===================================== */
static void dht22_set_output(void)
{
    DL_GPIO_initDigitalOutput(GPIO_GRP_0_DHT22_IOMUX);
    DL_GPIO_enableOutput(GPIO_GRP_0_PORT, GPIO_GRP_0_DHT22_PIN);
}

static void dht22_set_input(void)
{
    DL_GPIO_disableOutput(GPIO_GRP_0_PORT, GPIO_GRP_0_DHT22_PIN);
    DL_GPIO_initDigitalInputFeatures(GPIO_GRP_0_DHT22_IOMUX,
        DL_GPIO_INVERSION_DISABLE, DL_GPIO_RESISTOR_PULL_UP,
        DL_GPIO_HYSTERESIS_DISABLE, DL_GPIO_WAKEUP_DISABLE);
}

static inline uint8_t dht22_read_pin(void)
{
    return (DL_GPIO_readPins(GPIO_GRP_0_PORT, GPIO_GRP_0_DHT22_PIN) != 0U) ? 1U : 0U;
}

/* Wait until pin reaches target state; returns elapsed us (0xFFFF on timeout) */
static uint16_t dht22_wait_state(uint8_t state, uint16_t timeout_us)
{
    uint16_t elapsed = 0;
    while (dht22_read_pin() != state) {
        if (elapsed >= timeout_us) {
            return 0xFFFFU;
        }
        delay_us(1);
        elapsed++;
    }
    return elapsed;
}

/* Reads DHT22 into tenths (e.g., 254 = 25.4 C, 605 = 60.5 %) */
static bool DHT22_Read(int16_t *temp_x10, uint16_t *hum_x10)
{
    uint8_t data[5] = {0, 0, 0, 0, 0};

    /* 1. Send start signal: LOW for 2 ms, then HIGH for 30 us */
    dht22_set_output();
    DL_GPIO_clearPins(GPIO_GRP_0_PORT, GPIO_GRP_0_DHT22_PIN);
    delay_ms(2);
    DL_GPIO_setPins(GPIO_GRP_0_PORT, GPIO_GRP_0_DHT22_PIN);
    delay_us(30);

    /* 2. Switch to input and wait for DHT22 response (80us LOW -> 80us HIGH -> LOW) */
    dht22_set_input();

    if (dht22_wait_state(0U, 100U) == 0xFFFFU) return false;
    if (dht22_wait_state(1U, 120U) == 0xFFFFU) return false;
    if (dht22_wait_state(0U, 120U) == 0xFFFFU) return false;

    /* 3. Read 40 bits (5 bytes) */
    for (uint8_t i = 0; i < 40U; i++) {
        /* Each bit starts with ~50 us LOW */
        if (dht22_wait_state(1U, 100U) == 0xFFFFU) return false;

        /* Measure HIGH pulse duration: ~26 us = 0, ~70 us = 1 */
        uint16_t high_us = dht22_wait_state(0U, 120U);
        if (high_us == 0xFFFFU) return false;

        data[i / 8U] <<= 1;
        if (high_us > 40U) {
            data[i / 8U] |= 1U;
        }
    }

    /* 4. Verify checksum */
    uint8_t checksum = (uint8_t)(data[0] + data[1] + data[2] + data[3]);
    if (checksum != data[4]) {
        return false;
    }

    /* 5. Decode humidity and temperature */
    *hum_x10 = (uint16_t)(((uint16_t)data[0] << 8) | data[1]);

    int16_t raw_temp = (int16_t)((((uint16_t)(data[2] & 0x7FU)) << 8) | data[3]);
    if (data[2] & 0x80U) {
        raw_temp = -raw_temp;
    }
    *temp_x10 = raw_temp;

    return true;
}

/* =====================================
 * OLED DISPLAY SCREENS
 * ===================================== */
static void show_startup_screen(void)
{
    OLED_Clear();
    OLED_SetCursor(3, 1);
    OLED_Print("TI MSPM0G3507");
    OLED_SetCursor(3, 4);
    OLED_Print("DHT22 Monitor");
    OLED_Update();

    delay_ms(2000);
}

static void show_readings(int16_t temp_x10, uint16_t hum_x10)
{
    char line[22];

    OLED_Clear();
    OLED_SetCursor(3, 0);
    OLED_Print("DHT22 Monitor");
    OLED_SetCursor(0, 1);
    OLED_Print("---------------------");

    /* Temperature */
    OLED_SetCursor(0, 3);
    OLED_Print("Temperature:");

    if (temp_x10 < 0) {
        int16_t abs_t = -temp_x10;
        snprintf(line, sizeof(line), "-%d.%d C", abs_t / 10, abs_t % 10);
    } else {
        snprintf(line, sizeof(line), "%d.%d C", temp_x10 / 10, temp_x10 % 10);
    }
    OLED_SetCursor(0, 4);
    OLED_Print(line);

    /* Humidity */
    snprintf(line, sizeof(line), "Humidity: %u.%u %%",
             (unsigned)(hum_x10 / 10U), (unsigned)(hum_x10 % 10U));
    OLED_SetCursor(0, 6);
    OLED_Print(line);

    OLED_Update();
}

static void show_error_screen(void)
{
    OLED_Clear();
    OLED_SetCursor(3, 0);
    OLED_Print("DHT22 Monitor");
    OLED_SetCursor(0, 1);
    OLED_Print("---------------------");
    OLED_SetCursor(2, 4);
    OLED_Print("Sensor Error!");
    OLED_SetCursor(2, 6);
    OLED_Print("Check Wiring");
    OLED_Update();
}

/* =====================================
 * MAIN PROGRAM
 * ===================================== */
int main(void)
{
    SYSCFG_DL_init();

    /* Stabilize OLED and DHT22 power */
    delay_ms(1000);

    OLED_Init();
    OLED_Clear();

    show_startup_screen();

    while (1) {
        int16_t temp_x10 = 0;
        uint16_t hum_x10 = 0;

        if (DHT22_Read(&temp_x10, &hum_x10)) {
            show_readings(temp_x10, hum_x10);
        } else {
            show_error_screen();
        }

        /* DHT22 minimum recommended reading interval: 2 seconds */
        delay_ms(2000);
    }
}