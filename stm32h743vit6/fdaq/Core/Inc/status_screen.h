#ifndef INC_STATUS_SCREEN_H_
#define INC_STATUS_SCREEN_H_

#include "main.h"

void StatusScreen_Update(RTC_HandleTypeDef *hrtc,
                         FDCAN_HandleTypeDef *hfdcan,
                         uint8_t can_ok,
                         uint32_t can_rx_count,
                         int16_t ads1115_raw,
                         int16_t ads1115_millivolts,
                         uint8_t ads1115_valid,
                         uint8_t ads1115_sequence);

#endif /* INC_STATUS_SCREEN_H_ */
