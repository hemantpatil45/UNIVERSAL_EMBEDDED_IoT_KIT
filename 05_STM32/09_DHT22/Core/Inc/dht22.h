#ifndef DHT22_H
#define DHT22_H

#include "main.h"
#include <stdint.h>
#include <stdbool.h>

typedef struct {
    GPIO_TypeDef *port;
    uint16_t pin;
} DHT22_HandleTypeDef;

typedef struct {
    int16_t temp_x10;   /* Temperature in 0.1 C (e.g., 254 = 25.4 C, supports negative) */
    uint16_t hum_x10;   /* Humidity in 0.1 % (e.g., 612 = 61.2 %) */
} DHT22_Data_t;

void DHT22_Init(DHT22_HandleTypeDef *dht, GPIO_TypeDef *port, uint16_t pin);
bool DHT22_Read(DHT22_HandleTypeDef *dht, DHT22_Data_t *out);

#endif /* DHT22_H */
