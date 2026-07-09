#ifndef INC_SYSTEM_MONITOR_H_
#define INC_SYSTEM_MONITOR_H_

#include "main.h"

void SystemMonitor_Init(void);
void SystemMonitor_Update(void);
void SystemMonitor_IdleHook(void);
void SystemMonitor_LoopBegin(void);
void SystemMonitor_LoopEnd(void);

uint8_t SystemMonitor_GetCpuLoadPercent(void);
uint8_t SystemMonitor_IsTemperatureValid(void);
int16_t SystemMonitor_GetTemperatureCelsiusX10(void);
uint16_t SystemMonitor_GetVddaMv(void);

#endif /* INC_SYSTEM_MONITOR_H_ */
