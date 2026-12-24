#include "dht22.h"

static void dwt_init(void)
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0U;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}

static void delay_us(uint32_t us)
{
    uint32_t start = DWT->CYCCNT;
    uint32_t ticks = us * (SystemCoreClock / 1000000U);
    while ((DWT->CYCCNT - start) < ticks) { }
}

static void set_pin_output(DHT22_HandleTypeDef *dht)
{
    GPIO_InitTypeDef gpio = {0};
    gpio.Pin = dht->pin;
    gpio.Mode = GPIO_MODE_OUTPUT_OD;
    gpio.Pull = GPIO_PULLUP;
    gpio.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(dht->port, &gpio);
}

static void set_pin_input(DHT22_HandleTypeDef *dht)
{
    GPIO_InitTypeDef gpio = {0};
    gpio.Pin = dht->pin;
    gpio.Mode = GPIO_MODE_INPUT;
    gpio.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(dht->port, &gpio);
}

static bool wait_for_level(DHT22_HandleTypeDef *dht, GPIO_PinState state, uint32_t timeout_us)
{
    uint32_t start = DWT->CYCCNT;
    uint32_t max_ticks = timeout_us * (SystemCoreClock / 1000000U);

    while (HAL_GPIO_ReadPin(dht->port, dht->pin) != state) {
        if ((DWT->CYCCNT - start) > max_ticks) {
            return false;
        }
    }
    return true;
}

void DHT22_Init(DHT22_HandleTypeDef *dht, GPIO_TypeDef *port, uint16_t pin)
{
    dht->port = port;
    dht->pin = pin;

    dwt_init();
    set_pin_input(dht);
}

bool DHT22_Read(DHT22_HandleTypeDef *dht, DHT22_Data_t *out)
{
    uint8_t data[5] = {0};
    uint32_t ticks_per_us = SystemCoreClock / 1000000U;

    /* 1. Start signal: pull LOW for >= 1 ms */
    set_pin_output(dht);
    HAL_GPIO_WritePin(dht->port, dht->pin, GPIO_PIN_RESET);
    HAL_Delay(2U);

    /* Release line and switch to input */
    HAL_GPIO_WritePin(dht->port, dht->pin, GPIO_PIN_SET);
    delay_us(30U);
    set_pin_input(dht);

    /* Disable interrupts during the ~4 ms 40-bit transfer */
    __disable_irq();

    /* 2. Wait for DHT22 response: ~80 us LOW, then ~80 us HIGH */
    if (!wait_for_level(dht, GPIO_PIN_RESET, 100U) ||
        !wait_for_level(dht, GPIO_PIN_SET,   100U) ||
        !wait_for_level(dht, GPIO_PIN_RESET, 100U)) {
        __enable_irq();
        return false;
    }

    /* 3. Read 40 bits (5 bytes) */
    for (uint8_t byte_idx = 0U; byte_idx < 5U; byte_idx++) {
        for (uint8_t bit_idx = 0U; bit_idx < 8U; bit_idx++) {
            /* Wait for rising edge (end of ~50 us LOW) */
            if (!wait_for_level(dht, GPIO_PIN_SET, 100U)) {
                __enable_irq();
                return false;
            }

            uint32_t t_high_start = DWT->CYCCNT;

            /* Wait for falling edge (end of HIGH pulse) */
            if (!wait_for_level(dht, GPIO_PIN_RESET, 100U)) {
                __enable_irq();
                return false;
            }

            uint32_t high_us = (DWT->CYCCNT - t_high_start) / ticks_per_us;

            data[byte_idx] <<= 1;
            if (high_us > 45U) { /* ~26-28 us = 0, ~70 us = 1 */
                data[byte_idx] |= 1U;
            }
        }
    }

    __enable_irq();

    /* 4. Verify checksum */
    uint8_t sum = (uint8_t)(data[0] + data[1] + data[2] + data[3]);
    if (sum != data[4]) {
        return false;
    }

    /* 5. Convert to tenths of % and tenths of C */
    out->hum_x10 = (uint16_t)(((uint16_t)data[0] << 8) | data[1]);

    int16_t raw_temp = (int16_t)((((uint16_t)(data[2] & 0x7FU)) << 8) | data[3]);
    if (data[2] & 0x80U) {
        raw_temp = (int16_t)(-raw_temp);
    }
    out->temp_x10 = raw_temp;

    return true;
}
