#include "ti_msp_dl_config.h"
#include "SH1106.h"

int main(void)
{
    // Initialize hardware configured via TI SysConfig
    SYSCFG_DL_init();

    // Give the OLED power and I2C lines a moment to stabilize
    delay_cycles(32000000);

    // Boot up the display
    OLED_Init();
    OLED_Clear();

    // Screen 1
    OLED_SetCursor(5, 1);
    OLED_Print("Welcome to");
    OLED_SetCursor(6, 3);
    OLED_Print("Akademika");
    OLED_SetCursor(4, 5);
    OLED_Print("Lab Solution");
    OLED_Update();

    // Wait 2 seconds (at 32 MHz CPUCLK)
    delay_cycles(64000000);

    // Screen 2
    OLED_Clear();
    OLED_SetCursor(2, 1);
    OLED_Print("Embedded IoT Kit");
    OLED_SetCursor(2, 2);
    OLED_Print("------------------");
    OLED_SetCursor(2, 4);
    OLED_Print("I2C OLED Display");
    OLED_SetCursor(5, 6);
    OLED_Print("Experiment");
    OLED_Update();

    // Keep display active
    while (1) {
    }
}