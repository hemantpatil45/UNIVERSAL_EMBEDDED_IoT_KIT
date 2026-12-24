#include "sh1106.h"
#include <string.h>

static I2C_HandleTypeDef *s_hi2c = NULL;
static uint8_t s_fb[SH1106_BUF_SIZE];
static uint8_t s_col_offset = 2U;

/* Compact 5x7 ASCII glyph set covering characters used in the welcome screens.
 * Extend with full CP437/ASCII table if displaying arbitrary strings. */
typedef struct {
    char ch;
    uint8_t cols[5];
} Glyph5x7_t;

static const Glyph5x7_t s_font5x7[] = {
    /* Basic symbols */
    { ' ', { 0x00, 0x00, 0x00, 0x00, 0x00 } },
    { '-', { 0x08, 0x08, 0x08, 0x08, 0x08 } },
    { '.', { 0x00, 0x60, 0x60, 0x00, 0x00 } },
    { ':', { 0x00, 0x36, 0x36, 0x00, 0x00 } },
	{ '"', { 0x00, 0x07, 0x00, 0x07, 0x00 } },
	{ '+', { 0x08, 0x08, 0x3E, 0x08, 0x08 } },
    { ',', { 0x00, 0x50, 0x30, 0x00, 0x00 } },
    { '=', { 0x14, 0x14, 0x14, 0x14, 0x14 } },
	{ '_', { 0x40, 0x40, 0x40, 0x40, 0x40 } },
	{ '$', { 0x24, 0x2A, 0x7F, 0x2A, 0x12 } },

    /* Digits 0-9 */
    { '0', { 0x3E, 0x51, 0x49, 0x45, 0x3E } },
    { '1', { 0x00, 0x42, 0x7F, 0x40, 0x00 } },
    { '2', { 0x42, 0x61, 0x51, 0x49, 0x46 } },
    { '3', { 0x21, 0x41, 0x45, 0x4B, 0x31 } },
    { '4', { 0x18, 0x14, 0x12, 0x7F, 0x10 } },
    { '5', { 0x27, 0x45, 0x45, 0x45, 0x39 } },
    { '6', { 0x3C, 0x4A, 0x49, 0x49, 0x30 } },
    { '7', { 0x01, 0x71, 0x09, 0x05, 0x03 } },
    { '8', { 0x36, 0x49, 0x49, 0x49, 0x36 } },
    { '9', { 0x06, 0x49, 0x49, 0x29, 0x1E } },

    /* Uppercase A-Z */
    { 'A', { 0x7E, 0x11, 0x11, 0x11, 0x7E } },
    { 'B', { 0x7F, 0x49, 0x49, 0x49, 0x36 } },
    { 'C', { 0x3E, 0x41, 0x41, 0x41, 0x22 } },
    { 'D', { 0x7F, 0x41, 0x41, 0x22, 0x1C } },
    { 'E', { 0x7F, 0x49, 0x49, 0x49, 0x41 } },
    { 'F', { 0x7F, 0x09, 0x09, 0x09, 0x01 } },
    { 'G', { 0x3E, 0x41, 0x49, 0x49, 0x7A } },
    { 'H', { 0x7F, 0x08, 0x08, 0x08, 0x7F } },
    { 'I', { 0x00, 0x41, 0x7F, 0x41, 0x00 } },
    { 'J', { 0x20, 0x40, 0x41, 0x3F, 0x01 } },
    { 'K', { 0x7F, 0x08, 0x14, 0x22, 0x41 } },
    { 'L', { 0x7F, 0x40, 0x40, 0x40, 0x40 } },
    { 'M', { 0x7F, 0x02, 0x0C, 0x02, 0x7F } },
    { 'N', { 0x7F, 0x04, 0x08, 0x10, 0x7F } },
    { 'O', { 0x3E, 0x41, 0x41, 0x41, 0x3E } },
    { 'P', { 0x7F, 0x09, 0x09, 0x09, 0x06 } },
    { 'Q', { 0x3E, 0x41, 0x51, 0x21, 0x5E } },
    { 'R', { 0x7F, 0x09, 0x19, 0x29, 0x46 } },
    { 'S', { 0x46, 0x49, 0x49, 0x49, 0x31 } },
    { 'T', { 0x01, 0x01, 0x7F, 0x01, 0x01 } },
    { 'U', { 0x3F, 0x40, 0x40, 0x40, 0x3F } },
    { 'V', { 0x1F, 0x20, 0x40, 0x20, 0x1F } },
    { 'W', { 0x3F, 0x40, 0x38, 0x40, 0x3F } },
    { 'X', { 0x63, 0x14, 0x08, 0x14, 0x63 } },
    { 'Y', { 0x07, 0x08, 0x70, 0x08, 0x07 } },
    { 'Z', { 0x61, 0x51, 0x49, 0x45, 0x43 } },

    /* Lowercase a-z */
    { 'a', { 0x20, 0x54, 0x54, 0x54, 0x78 } },
    { 'b', { 0x7F, 0x48, 0x44, 0x44, 0x38 } },
    { 'c', { 0x38, 0x44, 0x44, 0x44, 0x20 } },
    { 'd', { 0x38, 0x44, 0x44, 0x48, 0x7F } },
    { 'e', { 0x38, 0x54, 0x54, 0x54, 0x18 } },
    { 'f', { 0x08, 0x7E, 0x09, 0x01, 0x02 } },
    { 'g', { 0x0C, 0x52, 0x52, 0x52, 0x3E } },
    { 'h', { 0x7F, 0x08, 0x04, 0x04, 0x78 } },
    { 'i', { 0x00, 0x44, 0x7D, 0x40, 0x00 } },
    { 'j', { 0x20, 0x40, 0x44, 0x3D, 0x00 } },
    { 'k', { 0x7F, 0x10, 0x28, 0x44, 0x00 } },
    { 'l', { 0x00, 0x41, 0x7F, 0x40, 0x00 } },
    { 'm', { 0x7C, 0x04, 0x18, 0x04, 0x78 } },
    { 'n', { 0x7C, 0x08, 0x04, 0x04, 0x78 } },
    { 'o', { 0x38, 0x44, 0x44, 0x44, 0x38 } },
    { 'p', { 0x7C, 0x14, 0x14, 0x14, 0x08 } },
    { 'q', { 0x08, 0x14, 0x14, 0x18, 0x7C } },
    { 'r', { 0x7C, 0x08, 0x04, 0x04, 0x08 } },
    { 's', { 0x48, 0x54, 0x54, 0x54, 0x20 } },
    { 't', { 0x04, 0x3F, 0x44, 0x40, 0x20 } },
    { 'u', { 0x3C, 0x40, 0x40, 0x20, 0x7C } },
    { 'v', { 0x1C, 0x20, 0x40, 0x20, 0x1C } },
    { 'w', { 0x3C, 0x40, 0x30, 0x40, 0x3C } },
    { 'x', { 0x44, 0x28, 0x10, 0x28, 0x44 } },
    { 'y', { 0x0C, 0x50, 0x50, 0x50, 0x3C } },
    { 'z', { 0x44, 0x64, 0x54, 0x4C, 0x44 } },
	{ '#', { 0x14, 0x7F, 0x14, 0x7F, 0x14 } },
    { '*', { 0x14, 0x08, 0x3E, 0x08, 0x14 } },
    { '[', { 0x00, 0x7F, 0x41, 0x41, 0x00 } },
	{ ']', { 0x00, 0x41, 0x41, 0x7F, 0x00 } }
};

static HAL_StatusTypeDef sh1106_write_cmd(uint8_t cmd)
{
    /* Control byte 0x00 indicates a single command byte follows */
    return HAL_I2C_Mem_Write(s_hi2c, SH1106_I2C_ADDR, 0x00U,
                             I2C_MEMADD_SIZE_8BIT, &cmd, 1U, HAL_MAX_DELAY);
}

static HAL_StatusTypeDef sh1106_write_data(const uint8_t *data, uint16_t len)
{
    /* Control byte 0x40 indicates display RAM data bytes follow */
    return HAL_I2C_Mem_Write(s_hi2c, SH1106_I2C_ADDR, 0x40U,
                             I2C_MEMADD_SIZE_8BIT, (uint8_t *)data, len, HAL_MAX_DELAY);
}

static const uint8_t *lookup_glyph(char ch)
{
    size_t count = sizeof(s_font5x7) / sizeof(s_font5x7[0]);
    for (size_t i = 0; i < count; i++) {
        if (s_font5x7[i].ch == ch) {
            return s_font5x7[i].cols;
        }
    }
    return s_font5x7[0].cols; /* Space fallback */
}

void SH1106_Init(I2C_HandleTypeDef *hi2c, bool rotate_180)
{
    s_hi2c = hi2c;
    s_col_offset = rotate_180 ? 0U : 2U;

    HAL_Delay(100);

    sh1106_write_cmd(0xAEU); /* Display OFF */
    sh1106_write_cmd(0xD5U); /* Set display clock divide ratio / oscillator freq */
    sh1106_write_cmd(0x80U);
    sh1106_write_cmd(0xA8U); /* Set multiplex ratio (1 to 64) */
    sh1106_write_cmd(0x3FU);
    sh1106_write_cmd(0xD3U); /* Set display offset */
    sh1106_write_cmd(0x00U);
    sh1106_write_cmd(0x40U); /* Set display start line = 0 */
    sh1106_write_cmd(0xADU); /* DC-DC control mode set */
    sh1106_write_cmd(0x8BU); /* DC-DC ON */

    if (rotate_180) {
            sh1106_write_cmd(0xA1U); /* Segment remap reverse (180 rotated on this panel) */
            sh1106_write_cmd(0xC8U); /* COM output scan remapped (180 rotated on this panel) */
            s_col_offset = 2U;
        } else {
            sh1106_write_cmd(0xA0U); /* Segment remap normal (upright on this panel) */
            sh1106_write_cmd(0xC0U); /* COM output scan normal (upright on this panel) */
            s_col_offset = 2U;
        }

    sh1106_write_cmd(0xDAU); /* COM pins hardware configuration */
    sh1106_write_cmd(0x12U);
    sh1106_write_cmd(0x81U); /* Set contrast control */
    sh1106_write_cmd(0x80U);
    sh1106_write_cmd(0xD9U); /* Set pre-charge period */
    sh1106_write_cmd(0x1FU);
    sh1106_write_cmd(0xDBU); /* Set VCOMH deselect level */
    sh1106_write_cmd(0x40U);
    sh1106_write_cmd(0xA4U); /* Entire display ON follows RAM content */
    sh1106_write_cmd(0xA6U); /* Normal display (not inverted) */

    SH1106_Fill(0U);
    SH1106_Update();

    sh1106_write_cmd(0xAFU); /* Display ON */
}

void SH1106_Fill(uint8_t color)
{
    memset(s_fb, color ? 0xFFU : 0x00U, sizeof(s_fb));
}

void SH1106_DrawPixel(int16_t x, int16_t y, uint8_t color)
{
    if (x < 0 || x >= (int16_t)SH1106_WIDTH || y < 0 || y >= (int16_t)SH1106_HEIGHT) {
        return;
    }

    uint16_t idx = (uint16_t)((y / 8) * (int16_t)SH1106_WIDTH + x);
    uint8_t mask = (uint8_t)(1U << (y % 8));

    if (color) {
        s_fb[idx] |= mask;
    } else {
        s_fb[idx] &= (uint8_t)(~mask);
    }
}

void SH1106_DrawHLine(int16_t x, int16_t y, int16_t w, uint8_t color)
{
    for (int16_t i = 0; i < w; i++) {
        SH1106_DrawPixel((int16_t)(x + i), y, color);
    }
}

void SH1106_DrawChar(char ch, int16_t x, int16_t y, uint8_t color)
{
    const uint8_t *glyph = lookup_glyph(ch);

    /* Render 5 columns + 1 spacing column inside an 8x8 cell */
    for (int16_t col = 0; col < 5; col++) {
        uint8_t line = glyph[col];
        for (int16_t row = 0; row < 7; row++) {
            uint8_t on = (line & (1U << row)) ? color : (uint8_t)(!color);
            SH1106_DrawPixel((int16_t)(x + col), (int16_t)(y + row), on);
        }
        SH1106_DrawPixel((int16_t)(x + col), (int16_t)(y + 7), (uint8_t)(!color));
    }
    for (int16_t row = 0; row < 8; row++) {
        SH1106_DrawPixel((int16_t)(x + 5), (int16_t)(y + row), (uint8_t)(!color));
    }
}

void SH1106_DrawText(const char *str, int16_t x, int16_t y, uint8_t color)
{
    int16_t cursor_x = x;
    while (*str != '\0') {
        SH1106_DrawChar(*str, cursor_x, y, color);
        cursor_x = (int16_t)(cursor_x + 8); /* 8px advance matching len(text) * 8 */
        str++;
    }
}

void SH1106_DrawCenteredText(const char *str, int16_t y, uint8_t color)
{
    size_t len = strlen(str);
    int16_t x = (int16_t)(((int32_t)SH1106_WIDTH - (int32_t)(len * 8U)) / 2);
    SH1106_DrawText(str, x, y, color);
}

void SH1106_Update(void)
{
    for (uint8_t page = 0U; page < SH1106_PAGES; page++) {
        uint8_t col = s_col_offset;
        sh1106_write_cmd((uint8_t)(0xB0U | page));                  /* Set page address */
        sh1106_write_cmd((uint8_t)(0x00U | (col & 0x0FU)));         /* Lower column nibble */
        sh1106_write_cmd((uint8_t)(0x10U | ((col >> 4) & 0x0FU)));  /* Higher column nibble */

        sh1106_write_data(&s_fb[(uint16_t)page * SH1106_WIDTH], SH1106_WIDTH);
    }
}
