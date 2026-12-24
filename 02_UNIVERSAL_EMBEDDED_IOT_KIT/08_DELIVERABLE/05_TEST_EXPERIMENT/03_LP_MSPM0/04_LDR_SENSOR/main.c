#include "ti_msp_dl_config.h"
#include "SH1106.h"
#include <stdio.h>
#include <stdint.h>

/* 12-bit ADC equivalents of Pico's 57694 and 65535 */
#define DARK_ADC    3605U
#define BRIGHT_ADC  4095U

static void delay_ms(uint32_t ms)
{
    while (ms--) {
        delay_cycles(CPUCLK_FREQ / 1000U);
    }
}

/* =====================================
 * READ LDR SENSOR ON PA25 (ADC0_A2)
 * ===================================== */
static uint16_t read_adc_pa25(void)
{
    DL_ADC12_enableConversions(ADC12_0_INST);
    DL_ADC12_startConversion(ADC12_0_INST);

    while (DL_ADC12_getStatus(ADC12_0_INST) & DL_ADC12_STATUS_CONVERSION_ACTIVE) {
    }

    return DL_ADC12_getMemResult(ADC12_0_INST, DL_ADC12_MEM_IDX_0);
}

/* =====================================
 * WELCOME SCREEN (3 SECONDS)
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

/* =====================================
 * EXPERIMENT NAME (3 SECONDS)
 * ===================================== */
static void experiment_screen(void)
{
    OLED_Clear();
    OLED_SetCursor(2, 0);
    OLED_Print("Embedded IoT Kit");
    OLED_SetCursor(1, 1);
    OLED_Print("------------------");
    OLED_SetCursor(2, 4);
    OLED_Print("LDR LIGHT SENSOR");
    OLED_SetCursor(5, 6);
    OLED_Print("Experiment");
    OLED_Update();

    delay_ms(3000);
}

/* =====================================
 * LIVE OLED DASHBOARD
 * ===================================== */
static void draw_dashboard(uint16_t percent_x10, uint32_t millivolts)
{
    char line[22];
    uint16_t whole = percent_x10 / 10U;
    uint16_t frac  = percent_x10 % 10U;

    OLED_Clear();

    /* Header */
    OLED_SetCursor(4, 0);
    OLED_Print("AKADEMIKA LAB");
    OLED_SetCursor(0, 1);
    OLED_Print("---------------------");

    /* Experiment name */
    OLED_SetCursor(2, 2);
    OLED_Print("LDR LIGHT SENSOR");

    /* Light intensity (0.0 to 100.0 %) */
    snprintf(line, sizeof(line), "Intensity: %u.%u %%", whole, frac);
    OLED_SetCursor(0, 4);
    OLED_Print(line);

    /* Status */
    OLED_SetCursor(0, 5);
    if (percent_x10 < 300U) {
        OLED_Print("Status: Dark / Night");
    } else if (percent_x10 < 700U) {
        OLED_Print("Status: Moderate");
    } else {
        OLED_Print("Status: Bright");
    }

    /* Voltage */
    snprintf(line, sizeof(line), "Voltage: %lu mV", (unsigned long)millivolts);
    OLED_SetCursor(0, 7);
    OLED_Print(line);

    OLED_Update();
}

/* =====================================
 * MAIN PROGRAM
 * ===================================== */
int main(void)
{
    SYSCFG_DL_init();

    /* Give OLED power and I2C lines a moment to stabilize */
    delay_ms(1000);

    OLED_Init();
    OLED_Clear();

    welcome_screen();
    experiment_screen();

    while (1) {
        uint16_t raw = read_adc_pa25();
        uint32_t millivolts = ((uint32_t)raw * 3300UL) / 4095UL;

        /* Calculate light percentage in tenths (0 to 1000 = 0.0% to 100.0%) */
        uint16_t percent_x10;
        if (raw <= DARK_ADC) {
            percent_x10 = 0U;
        } else if (raw >= BRIGHT_ADC) {
            percent_x10 = 1000U;
        } else {
            percent_x10 = (uint16_t)(((uint32_t)(raw - DARK_ADC) * 1000UL) /
                                     (BRIGHT_ADC - DARK_ADC));
        }

        draw_dashboard(percent_x10, millivolts);

        delay_ms(1000);
    }
}