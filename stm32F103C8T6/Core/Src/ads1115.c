/*
 * ads1115.c
 *
 *  Created on: Jul 10, 2026
 *      Author: Yuexiang Wu
 */


#include "ads1115.h"

/*
 * ADS1115 configuration:
 *
 * Bit 15     OS     = 1
 * Bits 14:12 MUX    = 100 : AIN0 versus GND
 * Bits 11:9  PGA    = 001 : +/-4.096 V range
 * Bit 8      MODE   = 0   : Continuous conversion
 * Bits 7:5   DR     = 111 : 860 samples per second
 * Bit 4      COMP_MODE = 0
 * Bit 3      COMP_POL  = 0
 * Bit 2      COMP_LAT  = 0
 * Bits 1:0   COMP_QUE  = 11 : Comparator disabled
 *
 * Result: 0xC2E3
 */
#define ADS1115_CONFIG_A0_CONTINUOUS  0xC2E3U

#define ADS1115_TIMEOUT_MS            100U

static HAL_StatusTypeDef ADS1115_WriteRegister(
    I2C_HandleTypeDef *hi2c,
    uint8_t register_address,
    uint16_t value)
{
    uint8_t data[2];

    /*
     * ADS1115 sends and receives the high byte first.
     */
    data[0] = (uint8_t)(value >> 8);
    data[1] = (uint8_t)(value & 0xFFU);

    return HAL_I2C_Mem_Write(
        hi2c,
        ADS1115_I2C_ADDR,
        register_address,
        I2C_MEMADD_SIZE_8BIT,
        data,
        2,
        ADS1115_TIMEOUT_MS
    );
}

static HAL_StatusTypeDef ADS1115_ReadRegister(
    I2C_HandleTypeDef *hi2c,
    uint8_t register_address,
    uint16_t *value)
{
    uint8_t data[2];

    if (value == NULL)
    {
        return HAL_ERROR;
    }

    HAL_StatusTypeDef status = HAL_I2C_Mem_Read(
        hi2c,
        ADS1115_I2C_ADDR,
        register_address,
        I2C_MEMADD_SIZE_8BIT,
        data,
        2,
        ADS1115_TIMEOUT_MS
    );

    if (status != HAL_OK)
    {
        return status;
    }

    *value = ((uint16_t)data[0] << 8) |
             ((uint16_t)data[1]);

    return HAL_OK;
}

ADS1115_Status ADS1115_IsReady(I2C_HandleTypeDef *hi2c)
{
    HAL_StatusTypeDef status;

    status = HAL_I2C_IsDeviceReady(
        hi2c,
        ADS1115_I2C_ADDR,
        3,
        ADS1115_TIMEOUT_MS
    );

    if (status == HAL_OK)
    {
        return ADS1115_OK;
    }

    return ADS1115_NOT_FOUND;
}

ADS1115_Status ADS1115_Init(I2C_HandleTypeDef *hi2c)
{
    if (ADS1115_IsReady(hi2c) != ADS1115_OK)
    {
        return ADS1115_NOT_FOUND;
    }

    if (ADS1115_WriteRegister(
            hi2c,
            ADS1115_REG_CONFIG,
            ADS1115_CONFIG_A0_CONTINUOUS) != HAL_OK)
    {
        return ADS1115_ERROR;
    }

    /*
     * Allow time for the first conversion.
     * At 860 SPS, one conversion takes about 1.16 ms.
     */
    HAL_Delay(2);

    return ADS1115_OK;
}

ADS1115_Status ADS1115_ReadConfig(
    I2C_HandleTypeDef *hi2c,
    uint16_t *config)
{
    if (ADS1115_ReadRegister(
            hi2c,
            ADS1115_REG_CONFIG,
            config) != HAL_OK)
    {
        return ADS1115_ERROR;
    }

    return ADS1115_OK;
}

ADS1115_Status ADS1115_ReadRaw(
    I2C_HandleTypeDef *hi2c,
    int16_t *raw_value)
{
    uint16_t register_value;

    if (raw_value == NULL)
    {
        return ADS1115_ERROR;
    }

    if (ADS1115_ReadRegister(
            hi2c,
            ADS1115_REG_CONVERSION,
            &register_value) != HAL_OK)
    {
        return ADS1115_ERROR;
    }

    /*
     * Reinterpret the 16-bit register as a signed value.
     */
    *raw_value = (int16_t)register_value;

    return ADS1115_OK;
}

float ADS1115_RawToVoltage(int16_t raw_value)
{
    /*
     * PGA range is +/-4.096 V.
     *
     * 4.096 / 32768 = 0.000125 V/count
     */
    return ((float)raw_value * 4.096f) / 32768.0f;
}
