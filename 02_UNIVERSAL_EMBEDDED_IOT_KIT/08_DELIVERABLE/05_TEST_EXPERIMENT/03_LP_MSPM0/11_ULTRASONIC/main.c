#include "ti_msp_dl_config.h"
#include "SH1106.h"
#include <stdio.h>
#include <stdint.h>

/* -----------------------------
 * PIN CONFIGURATION
 * ----------------------------- */
#define TRIG_PORT   GPIO_GRP_1_PORT
#define TRIG_PIN    GPIO_GRP_1_TRIG_PIN

#define ECHO_PORT   GPIO_GRP_0_PORT
#define ECHO_PIN    GPIO_GRP_0_ECHO_PIN

#define TICKS_PER_US      (CPUCLK_FREQ / 1000000UL)
#define ECHO_TIMEOUT_US   25000UL
#define ECHO_TIMEOUT_TICKS (ECHO_TIMEOUT_US * TICKS_PER_US)

static void delay_ms(uint32_t ms)
{
    while (ms--) {
        delay_cycles(CPUCLK_FREQ / 1000U);
    }
}

static void delay_us(uint32_t us)
{
    delay_cycles(TICKS_PER_US * us);
}

/* Initialize 24-bit free-running SysTick counter for microsecond timing */
static void systick_timer_init(void)
{
    SysTick->CTRL = 0U;
    SysTick->LOAD = 0x00FFFFFFUL;
    SysTick->VAL  = 0U;
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_ENABLE_Msk;
}

static inline uint32_t elapsed_ticks(uint32_t start)
{
    return (start - SysTick->VAL) & 0x00FFFFFFUL;
}

/* -----------------------------
 * DISTANCE MEASUREMENT (in 0.1 cm)
 * Returns -1 on timeout
 * ----------------------------- */
static int32_t get_distance_x10(void)
{
    /* Send 10 us trigger pulse */
    DL_GPIO_clearPins(TRIG_PORT, TRIG_PIN);
    delay_us(5);

    DL_GPIO_setPins(TRIG_PORT, TRIG_PIN);
    delay_us(10);
    DL_GPIO_clearPins(TRIG_PORT, TRIG_PIN);

    /* Wait for ECHO to go HIGH */
    uint32_t wait_start = SysTick->VAL;
    while (DL_GPIO_readPins(ECHO_PORT, ECHO_PIN) == 0U) {
        if (elapsed_ticks(wait_start) > ECHO_TIMEOUT_TICKS) {
            return -1;
        }
    }

    /* Measure ECHO HIGH pulse duration */
    uint32_t pulse_start = SysTick->VAL;
    while (DL_GPIO_readPins(ECHO_PORT, ECHO_PIN) != 0U) {
        if (elapsed_ticks(pulse_start) > ECHO_TIMEOUT_TICKS) {
            return -1;
        }
    }

    uint32_t duration_us = elapsed_ticks(pulse_start) / TICKS_PER_US;
    if (duration_us == 0UL) {
        return -1;
    }

    /* distance_cm = duration_us * 0.0343 / 2  ->  in tenths of cm: (duration_us * 343) / 2000 */
    return (int32_t)((duration_us * 343UL) / 2000UL);
}

/* -----------------------------
 * MAIN PROGRAM
 * ----------------------------- */
int main(void)
{
    SYSCFG_DL_init();
    systick_timer_init();

    DL_GPIO_clearPins(TRIG_PORT, TRIG_PIN);

    /* Stabilize OLED power and I2C lines */
    delay_ms(1000);

    OLED_Init();
    OLED_Clear();

    /* Startup screen */
    OLED_SetCursor(5, 1);
    OLED_Print("Ultrasonic");
    OLED_SetCursor(2, 3);
    OLED_Print("Distance Monitor");
    OLED_Update();

    delay_ms(1000);

    char line[22];

    while (1) {
        int32_t dist_x10 = get_distance_x10();

        OLED_Clear();
        OLED_SetCursor(1, 0);
        OLED_Print("Ultrasonic Monitor");
        OLED_SetCursor(0, 1);
        OLED_Print("---------------------");
        OLED_SetCursor(0, 3);
        OLED_Print("Current Distance:");

        OLED_SetCursor(0, 5);
        if (dist_x10 < 20 || dist_x10 > 4000) {
            OLED_Print("Out of Range");
        } else {
            snprintf(line, sizeof(line), "%ld.%ld cm",
                     (long)(dist_x10 / 10),
                     (long)(dist_x10 % 10));
            OLED_Print(line);
        }

        OLED_Update();

        delay_ms(100);
    }
}