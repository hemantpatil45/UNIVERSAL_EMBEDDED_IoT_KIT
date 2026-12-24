#include "MY_I2C.h"

/* Arbitrary timeout limits to prevent infinite blocking loops */
#define I2C_TX_TIMEOUT   10000
#define I2C_BUS_TIMEOUT  50000

bool I2C_Write(I2C_Regs *i2cInst, uint8_t targetAddr, uint8_t *data, uint16_t len)
{
    /* Initialize the transfer */
    DL_I2C_startControllerTransfer(i2cInst, targetAddr, DL_I2C_CONTROLLER_DIRECTION_TX, len);

    /* Fill the FIFO buffer */
    for (uint16_t i = 0; i < len; i++) {
        uint32_t timeout = I2C_TX_TIMEOUT;
        
        /* Wait while the TX FIFO is full, exit if it takes too long */
        while (DL_I2C_isControllerTXFIFOFull(i2cInst)) {
            if (--timeout == 0) {
                return false; /* Timeout: Bus stuck */
            }
        }
        DL_I2C_transmitControllerData(i2cInst, data[i]);
    }

    /* Wait for the bus to finish transmitting */
    uint32_t timeout = I2C_BUS_TIMEOUT;
    while (DL_I2C_getControllerStatus(i2cInst) & DL_I2C_CONTROLLER_STATUS_BUSY_BUS) {
        if (--timeout == 0) {
            return false; /* Timeout: Transfer didn't finish */
        }
    }

    /* Check if a NACK (Not Acknowledge) or other error occurred */
    if (DL_I2C_getControllerStatus(i2cInst) & DL_I2C_CONTROLLER_STATUS_ERROR) {
        return false; /* Error: Device didn't respond (wrong address or disconnected) */
    }

    return true; /* Success */
}

bool I2C_WriteRegister(I2C_Regs *i2cInst, uint8_t targetAddr, uint8_t regAddr, uint8_t data)
{
    /* Many sensors expect the register address followed immediately by the data */
    uint8_t payload[2];
    payload[0] = regAddr;
    payload[1] = data;
    
    return I2C_Write(i2cInst, targetAddr, payload, 2);
}