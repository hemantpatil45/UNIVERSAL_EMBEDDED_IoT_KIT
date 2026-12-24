#include "ti_msp_dl_config.h"
#include "SH1106.h"
#include <stdio.h>

#define ROWS 4
#define COLS 4

typedef struct {
    GPIO_Regs *port;
    uint32_t pin;
} KeypadPin_t;

/* Row pins (INPUT) mapped from ti_msp_dl_config.c */
static const KeypadPin_t row_pins[ROWS] = {
    { GPIO_GRP_1_PORT, GPIO_GRP_1_R1_PIN }, /* R1 */
    { GPIO_GRP_1_PORT, GPIO_GRP_1_R2_PIN }, /* R2 */
    { GPIO_GRP_0_PORT, GPIO_GRP_0_R3_PIN }, /* R3 */
    { GPIO_GRP_1_PORT, GPIO_GRP_1_R4_PIN }  /* R4 */
};

/* Column pins (OUTPUT) mapped from ti_msp_dl_config.c */
static const KeypadPin_t col_pins[COLS] = {
    { GPIO_GRP_0_PORT, GPIO_GRP_0_C1_PIN }, /* C1 */
    { GPIO_GRP_0_PORT, GPIO_GRP_0_C2_PIN }, /* C2 */
    { GPIO_GRP_1_PORT, GPIO_GRP_1_C3_PIN }, /* C3 */
    { GPIO_GRP_1_PORT, GPIO_GRP_1_C4_PIN }  /* C4 */
};

/* 4x4 Key Mapping */
static const char hexaKeys[ROWS][COLS] = {
    { '1', '2', '3', 'A' },
    { '4', '5', '6', 'B' },
    { '7', '8', '9', 'C' },
    { '*', '0', '#', 'D' }
};
/* Timing helpers (32 MHz CPUCLK) */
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

/* ==========================================
 * OLED DISPLAY SCREENS
 * ========================================== */
static void welcome_screen(void)
{
    /* Screen 1 */
    OLED_Clear();
    OLED_SetCursor(5, 1);
    OLED_Print("Welcome to");
    OLED_SetCursor(6, 3);
    OLED_Print("Akademika");
    OLED_SetCursor(4, 5);
    OLED_Print("Lab Solution");
    OLED_Update();

    delay_ms(2000);

    /* Screen 2 */
    OLED_Clear();
    OLED_SetCursor(4, 1);
    OLED_Print("Matrix Keypad");
    OLED_SetCursor(2, 2);
    OLED_Print("-----------------");
    OLED_SetCursor(5, 4);
    OLED_Print("4x4 Keypad");
    OLED_SetCursor(5, 6);
    OLED_Print("Experiment");
    OLED_Update();

    delay_ms(2000);
}

static void show_initial_screen(void)
{
    OLED_Clear();
    OLED_SetCursor(0, 0);
    OLED_Print("KEYPAD MONITOR");
    OLED_SetCursor(0, 1);
    OLED_Print("---------------------");
    OLED_SetCursor(0, 3);
    OLED_Print("Waiting for");
    OLED_SetCursor(0, 5);
    OLED_Print("input...");
    OLED_Update();
}

static void show_pressed_key(char key)
{
    char key_buf[8];
    snprintf(key_buf, sizeof(key_buf), "[ %c ]", key);

    OLED_Clear();
    OLED_SetCursor(0, 0);
    OLED_Print("KEYPAD MONITOR");
    OLED_SetCursor(0, 1);
    OLED_Print("---------------------");
    OLED_SetCursor(0, 3);
    OLED_Print("Pressed Key:");
    OLED_SetCursor(6, 5);
    OLED_Print(key_buf);
    OLED_Update();
}

/* ==========================================
 * MATRIX KEYPAD SCANNING
 * ========================================== */
static char scan_keypad(void)
{
    for (uint8_t c = 0; c < COLS; c++) {
        /* Set all columns HIGH */
        for (uint8_t i = 0; i < COLS; i++) {
            DL_GPIO_setPins(col_pins[i].port, col_pins[i].pin);
        }

        /* Drive current column LOW */
        DL_GPIO_clearPins(col_pins[c].port, col_pins[c].pin);
        delay_us(100);

        for (uint8_t r = 0; r < ROWS; r++) {
            /* Check if row is LOW */
            if (DL_GPIO_readPins(row_pins[r].port, row_pins[r].pin) == 0) {
                delay_ms(25); /* Debounce */

                if (DL_GPIO_readPins(row_pins[r].port, row_pins[r].pin) == 0) {
                    char pressed_key = hexaKeys[r][c];

                    /* Wait for key release */
                    while (DL_GPIO_readPins(row_pins[r].port, row_pins[r].pin) == 0) {
                        delay_ms(10);
                    }

                    /* Deactivate current column */
                    DL_GPIO_setPins(col_pins[c].port, col_pins[c].pin);
                    return pressed_key;
                }
            }
        }

        /* Deactivate current column */
        DL_GPIO_setPins(col_pins[c].port, col_pins[c].pin);
    }

    return 0; /* No key pressed */
}

/* ==========================================
 * MAIN
 * ========================================== */
int main(void)
{
    SYSCFG_DL_init();

    /* Set all keypad columns HIGH initially */
    for (uint8_t i = 0; i < COLS; i++) {
        DL_GPIO_setPins(col_pins[i].port, col_pins[i].pin);
    }

    /* Stabilize OLED power and I2C lines */
    delay_ms(1000);

    OLED_Init();
    OLED_Clear();

    welcome_screen();
    show_initial_screen();

    while (1) {
        char key = scan_keypad();
        if (key != 0) {
            show_pressed_key(key);
            delay_ms(20);
        }
    }
}