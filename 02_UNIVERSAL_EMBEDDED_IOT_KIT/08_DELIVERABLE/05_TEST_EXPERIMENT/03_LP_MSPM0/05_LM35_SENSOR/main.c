#include "ti_msp_dl_config.h"
#include "SH1106.h"
#include <stdio.h>
#include <stdint.h>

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
 * READ AVERAGED LM35 TEMPERATURE
 * ===================================== */
static void read_temperature(uint32_t *mv_out, uint32_t *temp_c_x10, uint32_t *temp_f_x10)
{
    uint32_t total = 0;

    /* Average 10 ADC readings with 5 ms spacing */
    for (uint8_t i = 0; i < 10U; i++) {
        total += read_adc_pa25();
        delay_ms(5);
    }

    uint32_t raw = total / 10UL;

    /* Convert 12-bit ADC (0..4095) to millivolts (0..3300 mV) */
    uint32_t mv = (raw * 3300UL) / 4095UL;

    /* LM35 = 10 mV/C -> 1 mV = 0.1 C (so mv equals temp_c * 10) */
    uint32_t c_x10 = mv;
    uint32_t f_x10 = ((c_x10 * 9UL) / 5UL) + 320UL;

    *mv_out     = mv;
    *temp_c_x10 = c_x10;
    *temp_f_x10 = f_x10;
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
    OLED_SetCursor(2, 4);
    OLED_Print("LM35 TEMPERATURE");
    OLED_SetCursor(5, 6);
    OLED_Print("Experiment");
    OLED_Update();

    delay_ms(3000);
}

/* =====================================
 * OLED TEMPERATURE DASHBOARD
 * ===================================== */
static void draw_dashboard(uint32_t mv, uint32_t temp_c_x10, uint32_t temp_f_x10)
{
    char line[22];

    OLED_Clear();

    /* Header */
    OLED_SetCursor(4, 0);
    OLED_Print("AKADEMIKA LAB");
    OLED_SetCursor(0, 1);
    OLED_Print("---------------------");

    /* Experiment title */
    OLED_SetCursor(2, 2);
    OLED_Print("LM35 TEMPERATURE");

    /* Temperature Celsius */
    snprintf(line, sizeof(line), "Temp: %lu.%lu C",
             (unsigned long)(temp_c_x10 / 10UL),
             (unsigned long)(temp_c_x10 % 10UL));
    OLED_SetCursor(0, 4);
    OLED_Print(line);

    /* Temperature Fahrenheit */
    snprintf(line, sizeof(line), "Temp: %lu.%lu F",
             (unsigned long)(temp_f_x10 / 10UL),
             (unsigned long)(temp_f_x10 % 10UL));
    OLED_SetCursor(0, 5);
    OLED_Print(line);

    /* Sensor voltage */
    snprintf(line, sizeof(line), "Voltage: %lu mV", (unsigned long)mv);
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
        uint32_t mv = 0;
        uint32_t temp_c_x10 = 0;
        uint32_t temp_f_x10 = 0;

        read_temperature(&mv, &temp_c_x10, &temp_f_x10);
        draw_dashboard(mv, temp_c_x10, temp_f_x10);

        delay_ms(1000);
    }
}