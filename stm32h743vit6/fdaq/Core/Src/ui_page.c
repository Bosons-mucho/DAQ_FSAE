#include "ui_page.h"

#define UI_PAGE_COUNT 2U
#define UI_PAGE_DEBOUNCE_MS 180U

static volatile uint8_t ui_active_page = 0U;
static volatile uint8_t ui_page_changed = 1U;
static volatile uint32_t ui_page_button_last_tick = 0U;

void UiPage_Init(void)
{
    ui_active_page = 0U;
    ui_page_changed = 1U;
    ui_page_button_last_tick = 0U;
}

void UiPage_HandleExti(uint16_t gpio_pin)
{
    uint32_t now = HAL_GetTick();

    if (gpio_pin != CHG_PAGE_Pin)
    {
        return;
    }

    if ((now - ui_page_button_last_tick) < UI_PAGE_DEBOUNCE_MS)
    {
        return;
    }

    ui_page_button_last_tick = now;
    ui_active_page = (uint8_t)((ui_active_page + 1U) % UI_PAGE_COUNT);
    ui_page_changed = 1U;
}

uint8_t UiPage_GetActivePage(void)
{
    return ui_active_page;
}

uint8_t UiPage_GetChangedFlag(void)
{
    return ui_page_changed;
}

void UiPage_ClearChangedFlag(void)
{
    ui_page_changed = 0U;
}
