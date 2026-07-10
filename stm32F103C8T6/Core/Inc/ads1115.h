/*
 * ads1115.h
 *
 *  Created on: Jul 10, 2026
 *      Author: Yuexiang Wu
 */

#ifndef INC_ADS1115_H_
#define INC_ADS1115_H_

#include "main.h"
#include <stdint.h>

/*
 * ADS1115 ADDR pin connected to GND:
 * 7-bit address = 0x48
 *
 * STM32 HAL expects the address shifted left by one bit.
 */
#define ADS1115_I2C_ADDR          (0x48U << 1)

/* ADS1115 register addresses */
#define ADS1115_REG_CONVERSION    0x00U
#define ADS1115_REG_CONFIG        0x01U
#define ADS1115_REG_LO_THRESH     0x02U
#define ADS1115_REG_HI_THRESH     0x03U

typedef enum
{
    ADS1115_OK = 0,
    ADS1115_ERROR,
    ADS1115_NOT_FOUND
} ADS1115_Status;

ADS1115_Status ADS1115_IsReady(I2C_HandleTypeDef *hi2c);
ADS1115_Status ADS1115_Init(I2C_HandleTypeDef *hi2c);
ADS1115_Status ADS1115_ReadRaw(I2C_HandleTypeDef *hi2c,
                               int16_t *raw_value);
ADS1115_Status ADS1115_ReadConfig(I2C_HandleTypeDef *hi2c,
                                  uint16_t *config);
float ADS1115_RawToVoltage(int16_t raw_value);


#endif /* INC_ADS1115_H_ */
