#ifndef MY_I2C_H
#define MY_I2C_H

#include "ti_msp_dl_config.h"
#include <stdint.h>
#include <stdbool.h>

/* 
 * Standard bulk write for displays and generic I2C devices.
 * Returns true if successful, false if the bus hangs or NACKs.
 */
bool I2C_Write(I2C_Regs *i2cInst, uint8_t targetAddr, uint8_t *data, uint16_t len);

/* 
 * Register-specific write, common for configuring sensors (e.g., MPU6050, BME280).
 */
bool I2C_WriteRegister(I2C_Regs *i2cInst, uint8_t targetAddr, uint8_t regAddr, uint8_t data);

#endif