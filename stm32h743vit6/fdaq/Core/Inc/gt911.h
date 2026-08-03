#ifndef INC_GT911_H_
#define INC_GT911_H_

#include "main.h"

typedef struct
{
    uint16_t x;
    uint16_t y;
    uint8_t updated;
    uint8_t pressed;
} GT911_Touch;

HAL_StatusTypeDef GT911_Init(I2C_HandleTypeDef *hi2c);
HAL_StatusTypeDef GT911_ReadTouch(GT911_Touch *touch);
const char *GT911_GetProductId(void);

#endif
