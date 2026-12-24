#include "ti_msp_dl_config.h"
#include "SH1106.h"
#include <stdio.h>
#include <stdint.h>

/* 12-bit ADC equivalents of Pico's 24000 and 49000 thresholds */
#define AIR_GOOD_MAX      1500U
#define AIR_MODERATE_MAX  3062U

static void delay_ms(uint32_t ms)
{
    while (ms--) {
        delay_cycles(CPUCLK_FREQ / 1000U);
    }
}

/* =====================================
 * READ SINGLE 12-BIT ADC SAMPLE (PA25 / ADC0_A2)
 * ===================================== */
static uint16_t read_adc_pa25(void)
{
    DL_ADC12_clearInterruptStatus(ADC12_0_INST, DL_ADC12_INTERRUPT_MEM0_RESULT_LOADED);
    DL_ADC12_enableConversions(ADC12_0_INST);
    DL_ADC12_startConversion(ADC12_0_INST);

    while (!(DL_ADC12_getRawInterruptStatus(ADC12_0_INST,
             DL_ADC12_INTERRUPT_MEM0_RESULT_LOADED))) {
    }

    return DL_ADC12_getMemResult(ADC12_0_INST, DL_ADC12_MEM_IDX_0);
}

/* =====================================
 * READ AVERAGED MQ-135 SENSOR
 * ===================================== */
static void read_mq135(uint32_t *raw_out, uint32_t *mv_out)
{
    uint32_t total = 0;

    /* Average 10 ADC samples with 5 ms spacing */
    for (uint8_t i = 0; i < 10U; i++) {
        total += read_adc_pa25();
        delay_ms(5);
    }

    uint32_t raw = total / 10UL;
    uint32_t mv  = (raw * 3300UL) / 4095UL;

    *raw_out = raw;
    *mv_out  = mv;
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
 * EXPERIMENT NAME SCREEN (3 SECONDS)
 * ===================================== */
static void experiment_screen(void)
{
    OLED_Clear();
    OLED_SetCursor(2, 0);
    OLED_Print("Embedded IoT Kit");
    OLED_SetCursor(1, 1);
    OLED_Print("------------------");
    OLED_SetCursor(1, 4);
    OLED_Print("MQ-135 AIR QUALITY");
    OLED_SetCursor(5, 6);
    OLED_Print("Experiment");
    OLED_Update();

    delay_ms(3000);
}

/* =====================================
 * OLED DASHBOARD
 * ===================================== */
static void draw_dashboard(uint32_t raw, uint32_t mv)
{
    char line[22];

    OLED_Clear();

    /* Header */
    OLED_SetCursor(4, 0);
    OLED_Print("AKADEMIKA LAB");
    OLED_SetCursor(0, 1);
    OLED_Print("---------------------");

    /* Experiment title */
    OLED_SetCursor(1, 2);
    OLED_Print("MQ-135 AIR QUALITY");

    /* Raw ADC value */
    snprintf(line, sizeof(line), "Raw ADC: %lu", (unsigned long)raw);
    OLED_SetCursor(0, 4);
    OLED_Print(line);

    /* Voltage (X.XX V) */
    snprintf(line, sizeof(line), "Voltage: %lu.%02lu V",
             (unsigned long)(mv / 1000UL),
             (unsigned long)((mv % 1000UL) / 10UL));
    OLED_SetCursor(0, 5);
    OLED_Print(line);

    /* Air status */
    OLED_SetCursor(0, 7);
    if (raw < AIR_GOOD_MAX) {
        OLED_Print("Air Status: GOOD");
    } else if (raw < AIR_MODERATE_MAX) {
        OLED_Print("Air Status: MODERATE");
    } else {
        OLED_Print("Air Status: HIGH");
    }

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
        uint32_t raw = 0;
        uint32_t mv  = 0;

        read_mq135(&raw, &mv);
        draw_dashboard(raw, mv);

        delay_ms(1000);
    }
}