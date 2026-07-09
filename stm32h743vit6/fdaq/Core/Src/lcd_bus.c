/*
 * lcd_bus.c
 *
 *  Created on: Jul 9, 2026
 *      Author: Yuexiang Wu
 */

#include "lcd_bus.h"
extern SPI_HandleTypeDef hspi1;

#define LCD_DC_COMMAND()  HAL_GPIO_WritePin(LCD_DC_GPIO_Port,  LCD_DC_Pin,  GPIO_PIN_RESET) // reset means low, set mean high
#define LCD_DC_DATA()     HAL_GPIO_WritePin(LCD_DC_GPIO_Port,  LCD_DC_Pin,  GPIO_PIN_SET) //from the data sheet of st7735, low is command and high is data

#define LCD_RST_LOW()     HAL_GPIO_WritePin(LCD_RST_GPIO_Port, LCD_RST_Pin, GPIO_PIN_RESET) //low is reseting the lcd
#define LCD_RST_HIGH()    HAL_GPIO_WritePin(LCD_RST_GPIO_Port, LCD_RST_Pin, GPIO_PIN_SET) // high is normal operatoin

#define LCD_PWR_LOW()     HAL_GPIO_WritePin(LCD_PWR_GPIO_Port, LCD_PWR_Pin, GPIO_PIN_RESET)
#define LCD_PWR_HIGH()    HAL_GPIO_WritePin(LCD_PWR_GPIO_Port, LCD_PWR_Pin, GPIO_PIN_SET)

void LCD_Bus_Init(void)
{
    LCD_Bus_PowerOn();

    LCD_DC_DATA();
    LCD_RST_HIGH();

    HAL_Delay(10);
}

void LCD_Bus_PowerOn(void)
{
    LCD_PWR_HIGH();
}

void LCD_Bus_PowerOff(void)
{
    LCD_PWR_LOW();
}

void LCD_Bus_Reset(void)
{
    LCD_RST_HIGH();
    HAL_Delay(10);

    LCD_RST_LOW();
    HAL_Delay(20);

    LCD_RST_HIGH();
    HAL_Delay(120);
}

void LCD_Bus_WriteCommand(uint8_t command)
{
    LCD_DC_COMMAND();
    HAL_SPI_Transmit(&hspi1, &command, 1, HAL_MAX_DELAY);
}

void LCD_Bus_WriteDataByte(uint8_t data)
{
    LCD_DC_DATA();
    HAL_SPI_Transmit(&hspi1, &data, 1, HAL_MAX_DELAY);
}

void LCD_Bus_WriteDataBuffer(const uint8_t *data, uint16_t size)
{
    if (data == 0 || size == 0)
    {
        return;
    }

    LCD_DC_DATA();
    HAL_SPI_Transmit(&hspi1, (uint8_t *)data, size, HAL_MAX_DELAY);
}
