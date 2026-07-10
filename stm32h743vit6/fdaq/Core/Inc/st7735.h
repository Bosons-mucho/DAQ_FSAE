/*
 * st7735.h
 *
 *  Created on: Jul 9, 2026
 *      Author: Yuexiang Wu
 */

#ifndef INC_ST7735_H_
#define INC_ST7735_H_

#include "main.h"
#include <stdint.h>

/*
 * the LCD module is 80 x 160.
 * We start with portrait orientation.
 */
#define ST7735_WIDTH   160
#define ST7735_HEIGHT  80

/*
 * RGB565 color format:
 * 16 bits per pixel:
 * RRRRRGGG GGGBBBBB
 */
#define ST7735_BLACK   0x0000
#define ST7735_WHITE   0xFFFF
#define ST7735_RED     0xF800
#define ST7735_GREEN   0x07E0
#define ST7735_BLUE    0x001F
#define ST7735_YELLOW  0xFFE0
#define ST7735_CYAN    0x07FF
#define ST7735_MAGENTA 0xF81F

void ST7735_Init(void);

void ST7735_SetAddressWindow(uint16_t x0,
                             uint16_t y0,
                             uint16_t x1,
                             uint16_t y1);

void ST7735_DrawPixel(uint16_t x, uint16_t y, uint16_t color);
void ST7735_DrawRGB565(uint16_t x,
                       uint16_t y,
                       uint16_t w,
                       uint16_t h,
                       const uint8_t *pixels);
void ST7735_FillScreen(uint16_t color);
void ST7735_FillRect(uint16_t x,
                     uint16_t y,
                     uint16_t w,
                     uint16_t h,
                     uint16_t color);


#endif /* INC_ST7735_H_ */
