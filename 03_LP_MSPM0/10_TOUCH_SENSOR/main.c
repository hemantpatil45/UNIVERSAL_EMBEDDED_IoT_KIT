#include "ti_msp_dl_config.h"
#include "SH1106.h"
#include <stdint.h>

/* -----------------------------
 * PIN CONFIGURATION
 * ----------------------------- */
#define TOUCH_PORT  GPIO_GRP_0_PORT
#define TOUCH_PIN   GPIO_GRP_0_TOUCH_PIN

static void delay_ms(uint32_t ms)
{
    while (ms--) {
        delay_cycles(CPUCLK_FREQ / 1000U);
    }
}

int main(void)
{
    /* Initialize hardware configured via TI SysConfig (I2C + GPIO) */
    SYSCFG_DL_init();

    /* Give OLED power and I2C lines a moment to stabilize */
    delay_ms(1000);

    /* -----------------------------
     * OLED INITIALIZATION
     * ----------------------------- */
    OLED_Init();
    OLED_Clear();

    /* -----------------------------
     * STARTUP SCREEN
     * ----------------------------- */
    OLED_SetCursor(0, 0);
    OLED_Print("TI MSPM0G3507");
    OLED_SetCursor(0, 2);
    OLED_Print("OLED: SH1106");
    OLED_Update();

    delay_ms(2000);

    /* -----------------------------
     * MAIN LOOP
     * ----------------------------- */
    while (1) {
        uint8_t sensor_state = (DL_GPIO_readPins(TOUCH_PORT, TOUCH_PIN) != 0U) ? 1U : 0U;

        /* Clear previous status line (equivalent to fill_rect at y=32) */
        OLED_SetCursor(0, 4);
        OLED_Print("                     ");

        OLED_SetCursor(0, 4);
        if (sensor_state == 1U) {
            OLED_Print("Touch Detected");
        } else {
            OLED_Print("No Touch Detected");
        }

        OLED_Update();

        delay_ms(100);
    }
}