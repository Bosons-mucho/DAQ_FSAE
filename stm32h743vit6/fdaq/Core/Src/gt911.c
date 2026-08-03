#include "gt911.h"

#define GT911_ADDRESS_5D       (0x5DU << 1)
#define GT911_ADDRESS_14       (0x14U << 1)
#define GT911_REG_PRODUCT_ID   0x8140U
#define GT911_REG_STATUS       0x814EU
#define GT911_REG_POINT1       0x8150U

static I2C_HandleTypeDef *gt911_i2c;
static uint16_t gt911_address;
static char gt911_product_id[5];

static void GT911_SetInterruptPin(uint32_t mode, uint32_t pull)
{
    GPIO_InitTypeDef gpio = {0};

    gpio.Pin = T_INT_Pin;
    gpio.Mode = mode;
    gpio.Pull = pull;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(T_INT_GPIO_Port, &gpio);
}

static void GT911_ResetForAddress5D(void)
{
    HAL_NVIC_DisableIRQ(T_INT_EXTI_IRQn);
    GT911_SetInterruptPin(GPIO_MODE_OUTPUT_PP, GPIO_NOPULL);

    HAL_GPIO_WritePin(T_RST_GPIO_Port, T_RST_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(T_INT_GPIO_Port, T_INT_Pin, GPIO_PIN_RESET);
    HAL_Delay(10U);

    HAL_GPIO_WritePin(T_RST_GPIO_Port, T_RST_Pin, GPIO_PIN_SET);
    HAL_Delay(10U);

    GT911_SetInterruptPin(GPIO_MODE_IT_FALLING, GPIO_PULLUP);
    __HAL_GPIO_EXTI_CLEAR_IT(T_INT_Pin);
    HAL_NVIC_EnableIRQ(T_INT_EXTI_IRQn);
    HAL_Delay(50U);
}

HAL_StatusTypeDef GT911_Init(I2C_HandleTypeDef *hi2c)
{
    HAL_StatusTypeDef status;

    if (hi2c == NULL)
    {
        return HAL_ERROR;
    }

    gt911_i2c = hi2c;
    GT911_ResetForAddress5D();

    if (HAL_I2C_IsDeviceReady(gt911_i2c, GT911_ADDRESS_5D, 3U, 20U) == HAL_OK)
    {
        gt911_address = GT911_ADDRESS_5D;
    }
    else if (HAL_I2C_IsDeviceReady(gt911_i2c, GT911_ADDRESS_14, 3U, 20U) == HAL_OK)
    {
        gt911_address = GT911_ADDRESS_14;
    }
    else
    {
        gt911_address = 0U;
        return HAL_ERROR;
    }

    status = HAL_I2C_Mem_Read(gt911_i2c,
                              gt911_address,
                              GT911_REG_PRODUCT_ID,
                              I2C_MEMADD_SIZE_16BIT,
                              (uint8_t *)gt911_product_id,
                              4U,
                              50U);
    gt911_product_id[4] = '\0';

    /* Discard any coordinate-ready status left by reset/power-up. */
    if (status == HAL_OK)
    {
        uint8_t clear = 0U;
        (void)HAL_I2C_Mem_Write(gt911_i2c,
                                gt911_address,
                                GT911_REG_STATUS,
                                I2C_MEMADD_SIZE_16BIT,
                                &clear,
                                1U,
                                20U);
    }
    return status;
}

HAL_StatusTypeDef GT911_ReadTouch(GT911_Touch *touch)
{
    uint8_t status_byte;
    uint8_t point[8];
    uint8_t clear = 0U;
    HAL_StatusTypeDef status;

    if ((touch == NULL) || (gt911_i2c == NULL) || (gt911_address == 0U))
    {
        return HAL_ERROR;
    }

    touch->x = 0U;
    touch->y = 0U;
    touch->updated = 0U;
    touch->pressed = 0U;
    status = HAL_I2C_Mem_Read(gt911_i2c,
                              gt911_address,
                              GT911_REG_STATUS,
                              I2C_MEMADD_SIZE_16BIT,
                              &status_byte,
                              1U,
                              20U);
    if (status != HAL_OK)
    {
        return status;
    }

    if ((status_byte & 0x80U) == 0U)
    {
        return HAL_OK;
    }

    touch->updated = 1U;

    /* A ready status with zero points is the GT911 release event. Clear it
     * just like a press event so INT can return inactive and report the next
     * physical tap. */
    if ((status_byte & 0x0FU) == 0U)
    {
        (void)HAL_I2C_Mem_Write(gt911_i2c,
                                gt911_address,
                                GT911_REG_STATUS,
                                I2C_MEMADD_SIZE_16BIT,
                                &clear,
                                1U,
                                20U);
        return HAL_OK;
    }

    status = HAL_I2C_Mem_Read(gt911_i2c,
                              gt911_address,
                              GT911_REG_POINT1,
                              I2C_MEMADD_SIZE_16BIT,
                              point,
                              sizeof(point),
                              20U);
    if (status == HAL_OK)
    {
        touch->x = (uint16_t)point[1] | ((uint16_t)point[2] << 8);
        touch->y = (uint16_t)point[3] | ((uint16_t)point[4] << 8);
        /* GT911 raw coordinates may use the panel's native rotated axes
         * (for example 600x1024 rather than 1024x600). Do not reject a valid
         * contact using display-orientation bounds here. Coordinate rotation
         * belongs in the UI mapping layer. */
        touch->pressed = 1U;
    }

    (void)HAL_I2C_Mem_Write(gt911_i2c,
                            gt911_address,
                            GT911_REG_STATUS,
                            I2C_MEMADD_SIZE_16BIT,
                            &clear,
                            1U,
                            20U);
    return status;
}

const char *GT911_GetProductId(void)
{
    return gt911_product_id;
}
