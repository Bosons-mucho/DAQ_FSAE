/*
 * lcd_bus.h
 *
 *  Created on: Jul 9, 2026
 *      Author: Yuexiang Wu
 */

#ifndef INC_LCD_BUS_H_
#define INC_LCD_BUS_H_

#include "main.h"
#include "stdint.h"

void LCD_Bus_Init(void);
void LCD_Bus_Reset(void);

void LCD_Bus_WriteCommand(uint8_t command);
void LCD_Bus_WriteDataByte(uint8_t data);
void LCD_Bus_WriteDataBuffer(const uint8_t *data, uint16_t size);

void LCD_Bus_PowerOn(void);
void LCD_Bus_PowerOff(void);


#endif /* INC_LCD_BUS_H_ */
