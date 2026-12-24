#include "ti_msp_dl_config.h"
#include "SH1106.h"
#include <stdio.h>
#include <stdbool.h>

#define NUM_CHANNELS 4

typedef struct {
    GPIO_Regs *port;
    uint32_t pin;
} GpioPin_t;

/* Switches (INPUT) - reusing R1..R4 from ti_msp_dl_config.c */
static const GpioPin_t sw_pins[NUM_CHANNELS] = {
    { GPIO_GRP_1_PORT, GPIO_GRP_1_R1_PIN }, /* SW1 */
    { GPIO_GRP_1_PORT, GPIO_GRP_1_R2_PIN }, /* SW2 */
    { GPIO_GRP_0_PORT, GPIO_GRP_0_R3_PIN }, /* SW3 */
    { GPIO_GRP_1_PORT, GPIO_GRP_1_R4_PIN }  /* SW4 */
};

/* LEDs (OUTPUT) - reusing C1..C4 from ti_msp_dl_config.c */
static const GpioPin_t led_pins[NUM_CHANNELS] = {
    { GPIO_GRP_0_PORT, GPIO_GRP_0_C1_PIN }, /* LED1 */
    { GPIO_GRP_0_PORT, GPIO_GRP_0_C2_PIN }, /* LED2 */
    { GPIO_GRP_1_PORT, GPIO_GRP_1_C3_PIN }, /* LED3 */
    { GPIO_GRP_1_PORT, GPIO_GRP_1_C4_PIN }  /* LED4 */
};

static void delay_ms(uint32_t ms)
{
    while (ms--) {
        delay_cycles(CPUCLK_FREQ / 1000U);
    }
}

/* =====================================
 * WELCOME SCREEN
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
 * EXPERIMENT NAME SCREEN
 * ===================================== */
static void experiment_screen(void)
{
    OLED_Clear();
    OLED_SetCursor(2, 0);
    OLED_Print("Embedded IoT Kit");
    OLED_SetCursor(1, 1);
    OLED_Print("------------------");
    OLED_SetCursor(3, 4);
    OLED_Print("SWITCH AND LED");
    OLED_SetCursor(5, 6);
    OLED_Print("Experiment");
    OLED_Update();

    delay_ms(3000);
}

/* =====================================
 * ACTUAL EXPERIMENT DASHBOARD
 * ===================================== */
static void draw_dashboard(const uint8_t states[NUM_CHANNELS])
{
    char line[22];

    OLED_Clear();
    OLED_SetCursor(4, 0);
    OLED_Print("AKADEMIKA LAB");
    OLED_SetCursor(0, 1);
    OLED_Print("---------------------");
    OLED_SetCursor(0, 2);
    OLED_Print("SWITCH STATUS");

    for (uint8_t i = 0; i < NUM_CHANNELS; i++) {
        if (states[i] == 0) {
            snprintf(line, sizeof(line), "SW%u: PRESSED (ON)", (unsigned)(i + 1));
        } else {
            snprintf(line, sizeof(line), "SW%u: OPEN (OFF)", (unsigned)(i + 1));
        }
        OLED_SetCursor(0, (uint8_t)(4 + i));
        OLED_Print(line);
    }

    OLED_Update();
}

/* =====================================
 * MAIN PROGRAM
 * ===================================== */
int main(void)
{
    SYSCFG_DL_init();

    /* Turn all LEDs OFF initially */
    for (uint8_t i = 0; i < NUM_CHANNELS; i++) {
        DL_GPIO_clearPins(led_pins[i].port, led_pins[i].pin);
    }

    /* Give OLED power and I2C lines a moment to stabilize */
    delay_ms(1000);

    OLED_Init();
    OLED_Clear();

    welcome_screen();
    experiment_screen();

    uint8_t states[NUM_CHANNELS] = {1, 1, 1, 1};
    uint8_t prev_states[NUM_CHANNELS] = {2, 2, 2, 2}; /* Force initial draw */

    while (1) {
        bool changed = false;

        for (uint8_t i = 0; i < NUM_CHANNELS; i++) {
            /* Read switch: 0 = Pressed (LOW), 1 = Released (HIGH) */
            states[i] = (DL_GPIO_readPins(sw_pins[i].port, sw_pins[i].pin) == 0) ? 0 : 1;

            /* LED ON when switch is pressed */
            if (states[i] == 0) {
                DL_GPIO_setPins(led_pins[i].port, led_pins[i].pin);
            } else {
                DL_GPIO_clearPins(led_pins[i].port, led_pins[i].pin);
            }

            if (states[i] != prev_states[i]) {
                prev_states[i] = states[i];
                changed = true;
            }
        }

        /* Redraw OLED only when a switch changes to prevent flicker */
        if (changed) {
            draw_dashboard(states);
        }

        delay_ms(50);
    }
}