#ifndef SH1106_H
#define SH1106_H

#include "stm32g4xx_hal.h"   /* Change to your family header, e.g. stm32f4xx_hal.h or stm32f1xx_hal.h */
#include <stdint.h>
#include <stdbool.h>

#define SH1106_WIDTH        128U
#define SH1106_HEIGHT       64U
#define SH1106_PAGES        (SH1106_HEIGHT / 8U)
#define SH1106_BUF_SIZE     (SH1106_WIDTH * SH1106_PAGES)

/* Default 7-bit address 0x3C shifted left for HAL (0x78). Use 0x7A if SA0/ADDR is HIGH. */
#define SH1106_I2C_ADDR     (0x3CU << 1)

void SH1106_Init(I2C_HandleTypeDef *hi2c, bool rotate_180);
void SH1106_Fill(uint8_t color);
void SH1106_DrawPixel(int16_t x, int16_t y, uint8_t color);
void SH1106_DrawHLine(int16_t x, int16_t y, int16_t w, uint8_t color);
void SH1106_DrawChar(char ch, int16_t x, int16_t y, uint8_t color);
void SH1106_DrawText(const char *str, int16_t x, int16_t y, uint8_t color);
void SH1106_DrawCenteredText(const char *str, int16_t y, uint8_t color);
void SH1106_Update(void);

#endif /* SH1106_H */
