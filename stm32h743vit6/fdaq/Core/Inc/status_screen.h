#ifndef INC_STATUS_SCREEN_H_
#define INC_STATUS_SCREEN_H_

#include "main.h"

void StatusScreen_Update(RTC_HandleTypeDef *hrtc,
                         FDCAN_HandleTypeDef *hfdcan,
                         uint8_t can_ok,
                         uint32_t can_rx_count);

#endif /* INC_STATUS_SCREEN_H_ */
