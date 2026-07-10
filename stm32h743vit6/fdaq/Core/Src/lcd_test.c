/*
 * lcd_test.c
 *
 *  Created on: Jul 9, 2026
 *      Author: Yuexiang Wu
 */

#include "lcd_test.h"
#include "st7735.h"
#include <stdio.h>
#include <string.h>

typedef struct
{
    char ch;
    uint8_t rows[8];
} Glyph8x8;

static const Glyph8x8 glyphs[] = {
    {' ', {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}},
    {'%', {0x00, 0x63, 0x64, 0x08, 0x10, 0x26, 0x46, 0x00}},
    {'-', {0x00, 0x00, 0x00, 0x7E, 0x00, 0x00, 0x00, 0x00}},
    {'.', {0x00, 0x00, 0x00, 0x00, 0x00, 0x18, 0x18, 0x00}},
    {':', {0x00, 0x18, 0x18, 0x00, 0x18, 0x18, 0x00, 0x00}},
    {'0', {0x3C, 0x66, 0x6E, 0x76, 0x66, 0x66, 0x3C, 0x00}},
    {'1', {0x18, 0x38, 0x18, 0x18, 0x18, 0x18, 0x7E, 0x00}},
    {'2', {0x3C, 0x66, 0x06, 0x1C, 0x30, 0x66, 0x7E, 0x00}},
    {'3', {0x3C, 0x66, 0x06, 0x1C, 0x06, 0x66, 0x3C, 0x00}},
    {'4', {0x0C, 0x1C, 0x3C, 0x6C, 0x7E, 0x0C, 0x1E, 0x00}},
    {'5', {0x7E, 0x60, 0x7C, 0x06, 0x06, 0x66, 0x3C, 0x00}},
    {'6', {0x1C, 0x30, 0x60, 0x7C, 0x66, 0x66, 0x3C, 0x00}},
    {'7', {0x7E, 0x66, 0x06, 0x0C, 0x18, 0x18, 0x18, 0x00}},
    {'8', {0x3C, 0x66, 0x66, 0x3C, 0x66, 0x66, 0x3C, 0x00}},
    {'9', {0x3C, 0x66, 0x66, 0x3E, 0x06, 0x0C, 0x38, 0x00}},
    {'A', {0x18, 0x3C, 0x66, 0x66, 0x7E, 0x66, 0x66, 0x00}},
    {'B', {0x7C, 0x66, 0x66, 0x7C, 0x66, 0x66, 0x7C, 0x00}},
    {'C', {0x3C, 0x66, 0x60, 0x60, 0x60, 0x66, 0x3C, 0x00}},
    {'D', {0x78, 0x6C, 0x66, 0x66, 0x66, 0x6C, 0x78, 0x00}},
    {'E', {0x7E, 0x60, 0x60, 0x7C, 0x60, 0x60, 0x7E, 0x00}},
    {'G', {0x3C, 0x66, 0x60, 0x6E, 0x66, 0x66, 0x3C, 0x00}},
    {'H', {0x66, 0x66, 0x66, 0x7E, 0x66, 0x66, 0x66, 0x00}},
    {'I', {0x3C, 0x18, 0x18, 0x18, 0x18, 0x18, 0x3C, 0x00}},
    {'K', {0x66, 0x6C, 0x78, 0x70, 0x78, 0x6C, 0x66, 0x00}},
    {'L', {0x60, 0x60, 0x60, 0x60, 0x60, 0x60, 0x7E, 0x00}},
    {'M', {0x63, 0x77, 0x7F, 0x6B, 0x63, 0x63, 0x63, 0x00}},
    {'N', {0x66, 0x76, 0x7E, 0x7E, 0x6E, 0x66, 0x66, 0x00}},
    {'O', {0x3C, 0x66, 0x66, 0x66, 0x66, 0x66, 0x3C, 0x00}},
    {'P', {0x7C, 0x66, 0x66, 0x7C, 0x60, 0x60, 0x60, 0x00}},
    {'Q', {0x3C, 0x66, 0x66, 0x66, 0x6E, 0x3C, 0x0E, 0x00}},
    {'R', {0x7C, 0x66, 0x66, 0x7C, 0x78, 0x6C, 0x66, 0x00}},
    {'S', {0x3C, 0x66, 0x70, 0x3C, 0x0E, 0x66, 0x3C, 0x00}},
    {'T', {0x7E, 0x5A, 0x18, 0x18, 0x18, 0x18, 0x3C, 0x00}},
    {'U', {0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x3C, 0x00}},
    {'V', {0x66, 0x66, 0x66, 0x66, 0x66, 0x3C, 0x18, 0x00}},
    {'W', {0x63, 0x63, 0x63, 0x6B, 0x7F, 0x77, 0x63, 0x00}},
    {'X', {0x66, 0x66, 0x3C, 0x18, 0x3C, 0x66, 0x66, 0x00}},
    {'Y', {0x66, 0x66, 0x66, 0x3C, 0x18, 0x18, 0x3C, 0x00}},
};

static const uint8_t *LCD_FindGlyphRows(char ch)
{
    uint32_t i;

    for (i = 0; i < (sizeof(glyphs) / sizeof(glyphs[0])); i++)
    {
        if (glyphs[i].ch == ch)
        {
            return glyphs[i].rows;
        }
    }

    return glyphs[0].rows;
}

static void LCD_DrawChar8x8(uint16_t x,
                            uint16_t y,
                            char ch,
                            uint16_t fg,
                            uint16_t bg,
                            uint8_t scale)
{
    uint8_t row;
    uint8_t col;
    uint8_t bits;
    uint8_t pixels[8U * 8U * 2U];
    uint16_t pixel_index = 0U;
    const uint8_t *rows = LCD_FindGlyphRows(ch);

    /* Render the complete scale-1 glyph in one SPI data transfer. */
    if (scale == 1U)
    {
        for (row = 0U; row < 8U; row++)
        {
            bits = rows[row];
            for (col = 0U; col < 8U; col++)
            {
                uint16_t color = (bits & (0x80U >> col)) ? fg : bg;
                pixels[pixel_index++] = (uint8_t)(color >> 8);
                pixels[pixel_index++] = (uint8_t)(color & 0xFFU);
            }
        }

        ST7735_DrawRGB565(x, y, 8U, 8U, pixels);
        return;
    }

    for (row = 0; row < 8; row++)
    {
        bits = rows[row];

        for (col = 0; col < 8; col++)
        {
            uint16_t color = (bits & (0x80U >> col)) ? fg : bg;

            ST7735_FillRect((uint16_t)(x + (col * scale)),
                            (uint16_t)(y + (row * scale)),
                            scale,
                            scale,
                            color);
        }
    }
}

static void LCD_DrawText8x8(uint16_t x,
                            uint16_t y,
                            const char *text,
                            uint16_t fg,
                            uint16_t bg,
                            uint8_t scale)
{
    uint16_t cursor_x = x;

    while (*text != '\0')
    {
        LCD_DrawChar8x8(cursor_x, y, *text, fg, bg, scale);
        cursor_x = (uint16_t)(cursor_x + (9U * scale));
        text++;
    }
}

static void LCD_UpdateTextLine(uint16_t x,
                               uint16_t y,
                               const char *text,
                               char *previous,
                               uint16_t fg,
                               uint16_t bg,
                               uint8_t scale)
{
    size_t new_len = strlen(text);
    size_t old_len = strlen(previous);
    size_t max_len = (new_len > old_len) ? new_len : old_len;
    size_t i;
    char ch;

    for (i = 0; i < max_len; i++)
    {
        ch = (i < new_len) ? text[i] : ' ';

        if (previous[i] != ch)
        {
            LCD_DrawChar8x8((uint16_t)(x + (i * 9U * scale)),
                            y,
                            ch,
                            fg,
                            bg,
                            scale);
        }
    }

    strncpy(previous, text, 31U);
    previous[31] = '\0';
}

static void LCD_ResetLineCache(char *line)
{
    line[0] = '\0';
}

static void LCD_SetLineCache(char *line, const char *text)
{
    strncpy(line, text, 31U);
    line[31] = '\0';
}

static void LCD_ResetAllCaches(char *line1,
                               char *line2,
                               char *line3,
                               char *line4,
                               char *line5)
{
    LCD_ResetLineCache(line1);
    LCD_ResetLineCache(line2);
    LCD_ResetLineCache(line3);
    LCD_ResetLineCache(line4);
    LCD_ResetLineCache(line5);
}

static void LCD_DrawStatusPage(const LCD_StatusData *status,
                               uint8_t full_redraw,
                               char *prev_rtc_value,
                               char *prev_can_value,
                               char *prev_usb,
                               char *prev_temp,
                               char *prev_err_value)
{
    char value[32];

    if (full_redraw != 0U)
    {
        ST7735_FillScreen(ST7735_BLACK);
        LCD_DrawText8x8(2, 2, "RTC", ST7735_YELLOW, ST7735_BLACK, 1);
        LCD_DrawText8x8(2, 18, "CAN", ST7735_YELLOW, ST7735_BLACK, 1);
        LCD_DrawText8x8(2, 34, "USB", ST7735_YELLOW, ST7735_BLACK, 1);
        LCD_DrawText8x8(2, 50, "TEMP", ST7735_YELLOW, ST7735_BLACK, 1);
        LCD_DrawText8x8(2, 66, "ERR", ST7735_YELLOW, ST7735_BLACK, 1);
    }

    if (status->rtc_ok != 0U)
    {
        snprintf(value,
                 sizeof(value),
                 "%02u:%02u:%02u",
                 status->rtc_hours,
                 status->rtc_minutes,
                 status->rtc_seconds);
    }
    else
    {
        snprintf(value, sizeof(value), "--:--:--");
    }
    if (full_redraw != 0U)
    {
        LCD_DrawText8x8(38, 2, value, ST7735_WHITE, ST7735_BLACK, 1);
        LCD_SetLineCache(prev_rtc_value, value);
    }
    else
    {
        LCD_UpdateTextLine(38, 2, value, prev_rtc_value, ST7735_WHITE, ST7735_BLACK, 1);
    }

    snprintf(value,
             sizeof(value),
             "%s RX:%luK",
             (status->can_ok != 0U) ? "OK" : "BAD",
             (unsigned long)(status->can_rx_count / 1000U));
    if (full_redraw != 0U)
    {
        LCD_DrawText8x8(38, 18, value, ST7735_WHITE, ST7735_BLACK, 1);
        LCD_SetLineCache(prev_can_value, value);
    }
    else
    {
        LCD_UpdateTextLine(38, 18, value, prev_can_value, ST7735_WHITE, ST7735_BLACK, 1);
    }

    snprintf(value,
             sizeof(value),
             "S%u O%lu B%lu",
             status->usb_state,
             status->usb_open_count,
             status->usb_rx_byte_count);
    if (full_redraw != 0U)
    {
        LCD_DrawText8x8(38, 34, value, ST7735_CYAN, ST7735_BLACK, 1);
        LCD_SetLineCache(prev_usb, value);
    }
    else
    {
        LCD_UpdateTextLine(38, 34, value, prev_usb, ST7735_CYAN, ST7735_BLACK, 1);
    }

    if (status->temp_valid != 0U)
    {
        snprintf(value,
                 sizeof(value),
                 "%d.%dC",
                 status->temp_celsius_x10 / 10,
                 ((status->temp_celsius_x10 >= 0) ? status->temp_celsius_x10 : -status->temp_celsius_x10) % 10);
    }
    else
    {
        snprintf(value, sizeof(value), "N/A");
    }
    if (full_redraw != 0U)
    {
        LCD_DrawText8x8(56, 50, value, ST7735_CYAN, ST7735_BLACK, 1);
        LCD_SetLineCache(prev_temp, value);
    }
    else
    {
        LCD_UpdateTextLine(56, 50, value, prev_temp, ST7735_CYAN, ST7735_BLACK, 1);
    }

    snprintf(value,
             sizeof(value),
             "C%u T%u R%u S%lu",
             status->can_last_error,
             status->can_tx_error_count,
             status->can_rx_error_count,
             status->spi_error_code);
    if (full_redraw != 0U)
    {
        LCD_DrawText8x8(56, 66, value, ST7735_GREEN, ST7735_BLACK, 1);
        LCD_SetLineCache(prev_err_value, value);
    }
    else
    {
        LCD_UpdateTextLine(56, 66, value, prev_err_value, ST7735_GREEN, ST7735_BLACK, 1);
    }
}

static void LCD_DrawShockPage(const LCD_StatusData *status,
                              uint8_t full_redraw,
                              char *prev_title,
                              char *prev_voltage,
                              char *prev_bits,
                              char *prev_hint)
{
    char value[32];

    if (full_redraw != 0U)
    {
        ST7735_FillScreen(ST7735_BLACK);
    }

    LCD_UpdateTextLine(2, 2, "ADC", prev_title, ST7735_YELLOW, ST7735_BLACK, 1);

    if (status->shock_valid != 0U)
    {
        int32_t mv = status->shock_voltage_mv;
        uint32_t magnitude = (uint32_t)((mv < 0) ? -mv : mv);
        snprintf(value, sizeof(value), "VOLT %s%lu.%03luV",
                 (mv < 0) ? "-" : "",
                 (unsigned long)(magnitude / 1000U),
                 (unsigned long)(magnitude % 1000U));
    }
    else
    {
        snprintf(value, sizeof(value), "VOLT ---.---V");
    }
    if (full_redraw != 0U)
    {
        LCD_DrawText8x8(2, 22, value, ST7735_WHITE, ST7735_BLACK, 1);
        LCD_SetLineCache(prev_voltage, value);
    }
    else
    {
        LCD_UpdateTextLine(2, 22, value, prev_voltage, ST7735_WHITE, ST7735_BLACK, 1);
    }

    if (status->shock_valid != 0U)
    {
        snprintf(value, sizeof(value), "RAW %d", status->shock_bits);
    }
    else
    {
        snprintf(value, sizeof(value), "RAW -----");
    }
    if (full_redraw != 0U)
    {
        LCD_DrawText8x8(2, 42, value, ST7735_CYAN, ST7735_BLACK, 1);
        LCD_SetLineCache(prev_bits, value);
    }
    else
    {
        LCD_UpdateTextLine(2, 42, value, prev_bits, ST7735_CYAN, ST7735_BLACK, 1);
    }

    if (full_redraw != 0U)
    {
        snprintf(value, sizeof(value), "SEQ %u %s", status->shock_sequence,
                 (status->shock_valid != 0U) ? "VALID" : "INVALID");
        LCD_DrawText8x8(2, 62, value, ST7735_GREEN, ST7735_BLACK, 1);
        LCD_SetLineCache(prev_hint, value);
    }
    else
    {
        snprintf(value, sizeof(value), "SEQ %u %s", status->shock_sequence,
                 (status->shock_valid != 0U) ? "VALID" : "INVALID");
        LCD_UpdateTextLine(2, 62, value, prev_hint, ST7735_GREEN, ST7735_BLACK, 1);
    }
}

void LCD_StatusTask(const LCD_StatusData *status)
{
    static uint32_t last_update_ms = 0;
    static uint8_t current_page = 0xFFU;
    static char prev_rtc_value[32] = "";
    static char prev_can_value[32] = "";
    static char prev_usb[32] = "";
    static char prev_bus[32] = "";
    static char prev_err_value[32] = "";
    static char prev_page2_title[32] = "";
    static char prev_page2_voltage[32] = "";
    static char prev_page2_bits[32] = "";
    static char prev_page2_hint[32] = "";
    uint32_t now = HAL_GetTick();
    uint8_t full_redraw = 0U;

    if (status == 0)
    {
        return;
    }

    if ((status->page_changed == 0U) && ((now - last_update_ms) < 33U))
    {
        return;
    }

    last_update_ms = now;

    if ((current_page != status->active_page) || (status->page_changed != 0U))
    {
        current_page = status->active_page;
        full_redraw = 1U;
        LCD_ResetAllCaches(prev_rtc_value,
                           prev_can_value,
                           prev_usb,
                           prev_bus,
                           prev_err_value);
        LCD_ResetLineCache(prev_page2_title);
        LCD_ResetLineCache(prev_page2_voltage);
        LCD_ResetLineCache(prev_page2_bits);
        LCD_ResetLineCache(prev_page2_hint);
    }

    if (current_page == 0U)
    {
        LCD_DrawStatusPage(status,
                           full_redraw,
                           prev_rtc_value,
                           prev_can_value,
                           prev_usb,
                           prev_bus,
                           prev_err_value);
    }
    else
    {
        LCD_DrawShockPage(status,
                          full_redraw,
                          prev_page2_title,
                          prev_page2_voltage,
                          prev_page2_bits,
                          prev_page2_hint);
    }
}
