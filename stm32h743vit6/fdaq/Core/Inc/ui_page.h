#ifndef INC_UI_PAGE_H_
#define INC_UI_PAGE_H_

#include "main.h"

void UiPage_Init(void);
void UiPage_HandleExti(uint16_t gpio_pin);

uint8_t UiPage_GetActivePage(void);
uint8_t UiPage_GetChangedFlag(void);
void UiPage_ClearChangedFlag(void);

#endif /* INC_UI_PAGE_H_ */
