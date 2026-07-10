#include "status_screen.h"

#include "lcd_test.h"
#include "system_monitor.h"
#include "ui_page.h"
#include "usbd_cdc_if.h"

extern SPI_HandleTypeDef hspi1;

void StatusScreen_Update(RTC_HandleTypeDef *hrtc,
                         FDCAN_HandleTypeDef *hfdcan,
                         uint8_t can_ok,
                         uint32_t can_rx_count,
                         int16_t ads1115_raw,
                         int16_t ads1115_millivolts,
                         uint8_t ads1115_valid,
                         uint8_t ads1115_sequence)
{
    LCD_StatusData status;
    RTC_TimeTypeDef time;
    RTC_DateTypeDef date;
    FDCAN_ProtocolStatusTypeDef protocol_status;
    FDCAN_ErrorCountersTypeDef error_counters;
    uint8_t redraw_flag;

    if ((hrtc == NULL) || (hfdcan == NULL))
    {
        return;
    }

    HAL_RTC_GetTime(hrtc, &time, RTC_FORMAT_BIN);
    HAL_RTC_GetDate(hrtc, &date, RTC_FORMAT_BIN);
    HAL_FDCAN_GetProtocolStatus(hfdcan, &protocol_status);
    HAL_FDCAN_GetErrorCounters(hfdcan, &error_counters);
    SystemMonitor_Update();

    redraw_flag = UiPage_GetChangedFlag();

    status.active_page = UiPage_GetActivePage();
    status.page_changed = redraw_flag;
    status.rtc_hours = time.Hours;
    status.rtc_minutes = time.Minutes;
    status.rtc_seconds = time.Seconds;
    status.rtc_ok = 1U;
    status.can_ok = can_ok;
    status.can_bus_off = (uint8_t)protocol_status.BusOff;
    status.can_warning = (uint8_t)protocol_status.Warning;
    status.can_passive = (uint8_t)protocol_status.ErrorPassive;
    status.can_last_error = (uint8_t)protocol_status.LastErrorCode;
    status.can_tx_error_count = error_counters.TxErrorCnt;
    status.can_rx_error_count = error_counters.RxErrorCnt;
    status.can_rx_count = can_rx_count;
    status.spi_error_code = HAL_SPI_GetError(&hspi1);
    status.usb_state = CDC_GetDeviceState();
    status.usb_open_count = CDC_GetOpenCount();
    status.usb_line_coding_count = CDC_GetLineCodingCount();
    status.usb_rx_byte_count = CDC_GetRxByteCount();
    status.usb_rx_line_count = CDC_GetRxLineCount();
    status.usb_tx_drop_count = CDC_GetTxDropCount();
    status.cpu_load_percent = SystemMonitor_GetCpuLoadPercent();
    status.temp_valid = SystemMonitor_IsTemperatureValid();
    status.temp_celsius_x10 = SystemMonitor_GetTemperatureCelsiusX10();
    status.shock_valid = ads1115_valid;
    status.shock_voltage_mv = ads1115_millivolts;
    status.shock_bits = ads1115_raw;
    status.shock_sequence = ads1115_sequence;

    LCD_StatusTask(&status);
    UiPage_ClearChangedFlag();
}
