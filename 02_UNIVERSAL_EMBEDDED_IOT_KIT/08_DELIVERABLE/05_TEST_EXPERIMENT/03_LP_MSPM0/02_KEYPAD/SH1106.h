#ifndef SH1106_H
#define SH1106_H

#include "ti_msp_dl_config.h"
#include <stdint.h>
#include <stdbool.h>

#define OLED_WIDTH    128
#define OLED_HEIGHT   64
#define OLED_I2C_ADDR 0x3C

void OLED_Init(void);
void OLED_Clear(void);
void OLED_Update(void);
void OLED_SetCursor(uint8_t x, uint8_t y);
void OLED_Print(const char *str);

#endif