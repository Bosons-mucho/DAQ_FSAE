#ifndef INC_DASHBOARD_H_
#define INC_DASHBOARD_H_

#include "main.h"

HAL_StatusTypeDef Dashboard_Init(void);
void Dashboard_Task(void);
void Dashboard_TouchInterrupt(void);
void Dashboard_SetADS1115Data(int16_t raw_value,
                              int16_t millivolts,
                              uint8_t valid,
                              uint8_t sequence);
uint32_t Dashboard_GetDemoRpm(void);
uint8_t Dashboard_GetRpmFrame(void);

extern volatile uint16_t dashboard_debug_last_picture;
extern volatile uint32_t dashboard_debug_touch_records;
extern volatile uint32_t dashboard_debug_completed_taps;
extern volatile uint32_t dashboard_debug_double_taps;
extern volatile uint32_t dashboard_debug_page_switches;
extern volatile uint32_t dashboard_debug_swipes;
extern volatile int8_t dashboard_debug_last_swipe_direction;
extern volatile uint32_t dashboard_debug_rejected_rpm_pictures;
extern volatile uint16_t dashboard_calibration_picture_index;

#endif
