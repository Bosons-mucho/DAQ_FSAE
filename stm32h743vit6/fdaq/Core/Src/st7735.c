/*
 * st7735.c
 *
 *  Created on: Jul 9, 2026
 *      Author: Yuexiang Wu
 */

#include "st7735.h"
#include "lcd_bus.h"

/*
 * ST7735S command values.
 */
#define ST7735_SWRESET  0x01 //software reset
#define ST7735_SLPOUT   0x11 //sleep out, wakes the controller up from sleep mode which saves power and not ready for normal drawing
#define ST7735_DISPON   0x29
#define ST7735_CASET    0x2A
#define ST7735_RASET    0x2B
#define ST7735_RAMWR    0x2C
#define ST7735_MADCTL   0x36
#define ST7735_COLMOD   0x3A

/*
 * Some small ST7735 modules have hidden offset because the controller RAM
 * is larger than the visible glass.
 *
 * Start with 0,0. If the image is shifted later, we will tune these.
 */
#define ST7735_XSTART   0
#define ST7735_YSTART   24

static void ST7735_WriteCommand(uint8_t command)
{
    LCD_Bus_WriteCommand(command);
}

static void ST7735_WriteData(uint8_t data)
{
    LCD_Bus_WriteDataByte(data);
}

static void ST7735_WriteDataBuffer(const uint8_t *data, uint16_t size)
{
    LCD_Bus_WriteDataBuffer(data, size);
}

void ST7735_Init(void)
{
    LCD_Bus_Init();
    LCD_Bus_Reset();

    /*
     * Software reset.
     */
    ST7735_WriteCommand(ST7735_SWRESET);
    HAL_Delay(150);

    /*
     * Sleep out.
     * The LCD starts in sleep mode after reset.
     */
    ST7735_WriteCommand(ST7735_SLPOUT);
    HAL_Delay(150);

    /*
     * Follow the vendor 0.96-inch BOE init sequence more closely.
     * The previous minimal sequence brought the panel up, but the image
     * orientation and colors were still off.
     */
    ST7735_WriteCommand(ST7735_MADCTL);
    ST7735_WriteData(0xA8);

    ST7735_WriteCommand(ST7735_COLMOD);
    ST7735_WriteData(0x05);

    ST7735_WriteCommand(0xB2);
    ST7735_WriteData(0x0C);
    ST7735_WriteData(0x0C);
    ST7735_WriteData(0x00);
    ST7735_WriteData(0x33);
    ST7735_WriteData(0x33);

    ST7735_WriteCommand(0xB7);
    ST7735_WriteData(0x35);

    ST7735_WriteCommand(0xBB);
    ST7735_WriteData(0x19);

    ST7735_WriteCommand(0xC0);
    ST7735_WriteData(0x2C);

    ST7735_WriteCommand(0xC2);
    ST7735_WriteData(0x01);

    ST7735_WriteCommand(0xC3);
    ST7735_WriteData(0x12);

    ST7735_WriteCommand(0xC4);
    ST7735_WriteData(0x20);

    ST7735_WriteCommand(0xC6);
    ST7735_WriteData(0x0F);

    ST7735_WriteCommand(0xD0);
    ST7735_WriteData(0xA4);
    ST7735_WriteData(0xA1);

    ST7735_WriteCommand(0xE0);
    ST7735_WriteData(0x07);
    ST7735_WriteData(0x0E);
    ST7735_WriteData(0x08);
    ST7735_WriteData(0x07);
    ST7735_WriteData(0x10);
    ST7735_WriteData(0x07);
    ST7735_WriteData(0x02);
    ST7735_WriteData(0x07);
    ST7735_WriteData(0x09);
    ST7735_WriteData(0x0F);
    ST7735_WriteData(0x25);
    ST7735_WriteData(0x36);
    ST7735_WriteData(0x00);
    ST7735_WriteData(0x08);
    ST7735_WriteData(0x04);
    ST7735_WriteData(0x10);

    ST7735_WriteCommand(0xE1);
    ST7735_WriteData(0x0A);
    ST7735_WriteData(0x0D);
    ST7735_WriteData(0x08);
    ST7735_WriteData(0x07);
    ST7735_WriteData(0x0F);
    ST7735_WriteData(0x07);
    ST7735_WriteData(0x02);
    ST7735_WriteData(0x07);
    ST7735_WriteData(0x09);
    ST7735_WriteData(0x0F);
    ST7735_WriteData(0x25);
    ST7735_WriteData(0x35);
    ST7735_WriteData(0x00);
    ST7735_WriteData(0x09);
    ST7735_WriteData(0x04);
    ST7735_WriteData(0x10);

    /*
     * Display ON.
     */
    ST7735_WriteCommand(ST7735_DISPON);
    HAL_Delay(100);
}

void ST7735_SetAddressWindow(uint16_t x0,
                             uint16_t y0,
                             uint16_t x1,
                             uint16_t y1)
{
    uint8_t data[4];

    x0 += ST7735_XSTART;
    x1 += ST7735_XSTART;
    y0 += ST7735_YSTART;
    y1 += ST7735_YSTART;

    /*
     * Column address set.
     */
    ST7735_WriteCommand(ST7735_CASET);
    data[0] = (uint8_t)(x0 >> 8);
    data[1] = (uint8_t)(x0 & 0xFF);
    data[2] = (uint8_t)(x1 >> 8);
    data[3] = (uint8_t)(x1 & 0xFF);
    ST7735_WriteDataBuffer(data, 4);

    /*
     * Row address set.
     */
    ST7735_WriteCommand(ST7735_RASET);
    data[0] = (uint8_t)(y0 >> 8);
    data[1] = (uint8_t)(y0 & 0xFF);
    data[2] = (uint8_t)(y1 >> 8);
    data[3] = (uint8_t)(y1 & 0xFF);
    ST7735_WriteDataBuffer(data, 4);

    /*
     * Memory write.
     * After this command, pixel bytes go into the selected window.
     */
    ST7735_WriteCommand(ST7735_RAMWR);
}

void ST7735_DrawPixel(uint16_t x, uint16_t y, uint16_t color)
{
    uint8_t data[2];

    if (x >= ST7735_WIDTH || y >= ST7735_HEIGHT)
    {
        return;
    }

    ST7735_SetAddressWindow(x, y, x, y);

    data[0] = (uint8_t)(color >> 8);
    data[1] = (uint8_t)(color & 0xFF);

    ST7735_WriteDataBuffer(data, 2);
}

void ST7735_DrawRGB565(uint16_t x,
                       uint16_t y,
                       uint16_t w,
                       uint16_t h,
                       const uint8_t *pixels)
{
    uint32_t byte_count;

    if ((pixels == NULL) || (w == 0U) || (h == 0U) ||
        (x >= ST7735_WIDTH) || (y >= ST7735_HEIGHT) ||
        ((x + w) > ST7735_WIDTH) || ((y + h) > ST7735_HEIGHT))
    {
        return;
    }

    byte_count = (uint32_t)w * (uint32_t)h * 2U;
    ST7735_SetAddressWindow(x, y, x + w - 1U, y + h - 1U);

    /* HAL's polling SPI length is 16-bit; these UI blocks are much smaller. */
    ST7735_WriteDataBuffer(pixels, (uint16_t)byte_count);
}

void ST7735_FillRect(uint16_t x,
                     uint16_t y,
                     uint16_t w,
                     uint16_t h,
                     uint16_t color)
{
    uint32_t pixel_count;
    uint32_t chunk_pixels;
    uint16_t i;
    uint8_t data[128];

    if ((w == 0U) || (h == 0U) ||
        (x >= ST7735_WIDTH) || (y >= ST7735_HEIGHT))
    {
        return;
    }

    if ((x + w) > ST7735_WIDTH)
    {
        w = ST7735_WIDTH - x;
    }

    if ((y + h) > ST7735_HEIGHT)
    {
        h = ST7735_HEIGHT - y;
    }

    ST7735_SetAddressWindow(x, y, x + w - 1, y + h - 1);

    /* Build a reusable 64-pixel block. Sending one pixel per HAL call made a
       full-screen page change require 12,800 blocking SPI transactions. */
    for (i = 0U; i < (sizeof(data) / 2U); i++)
    {
        data[i * 2U] = (uint8_t)(color >> 8);
        data[(i * 2U) + 1U] = (uint8_t)(color & 0xFFU);
    }

    pixel_count = (uint32_t)w * (uint32_t)h;

    while (pixel_count > 0)
    {
        chunk_pixels = (pixel_count > (sizeof(data) / 2U)) ?
                       (sizeof(data) / 2U) : pixel_count;
        ST7735_WriteDataBuffer(data, (uint16_t)(chunk_pixels * 2U));
        pixel_count -= chunk_pixels;
    }
}

void ST7735_FillScreen(uint16_t color)
{
    ST7735_FillRect(0, 0, ST7735_WIDTH, ST7735_HEIGHT, color);
}

