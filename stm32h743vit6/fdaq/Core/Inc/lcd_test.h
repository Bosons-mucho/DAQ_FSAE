/*
 * lcd.test.h
 *
 *  Created on: Jul 9, 2026
 *      Author: Yuexiang Wu
 */

#ifndef INC_LCD_TEST_H_
#define INC_LCD_TEST_H_

#include "main.h"

typedef struct
{
    uint8_t active_page;
    uint8_t page_changed;
    uint8_t rtc_hours;
    uint8_t rtc_minutes;
    uint8_t rtc_seconds;
    uint8_t rtc_ok;
    uint8_t can_ok;
    uint8_t can_bus_off;
    uint8_t can_warning;
    uint8_t can_passive;
    uint8_t can_last_error;
    uint8_t can_tx_error_count;
    uint8_t can_rx_error_count;
    uint32_t can_rx_count;
    uint32_t spi_error_code;
    uint8_t usb_state;
    uint32_t usb_open_count;
    uint32_t usb_line_coding_count;
    uint32_t usb_rx_byte_count;
    uint32_t usb_rx_line_count;
    uint32_t usb_tx_drop_count;
    uint8_t cpu_load_percent;
    uint8_t temp_valid;
    int16_t temp_celsius_x10;
    uint8_t shock_valid;
    int16_t shock_voltage_mv;
    int16_t shock_bits;
    uint8_t shock_sequence;
} LCD_StatusData;

void LCD_StatusTask(const LCD_StatusData *status);

#endif /* INC_LCD_TEST_H_ */
