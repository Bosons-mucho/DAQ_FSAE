#include "spi.h"
#include "delay.h"

extern SPI_HandleTypeDef hspi1;

uint8_t SPI2_ReadWriteByte(uint8_t value)
{
    uint8_t received = 0U;

    if (HAL_SPI_TransmitReceive(&hspi1, &value, &received, 1U, 20U) != HAL_OK)
    {
        return 0xFFU;
    }

    return received;
}

void delay_ms(uint32_t ms)
{
    HAL_Delay(ms);
}

void delay_us(uint32_t us)
{
    uint32_t cycles = (SystemCoreClock / 1000000U) * us;
    uint32_t start = DWT->CYCCNT;

    if ((DWT->CTRL & DWT_CTRL_CYCCNTENA_Msk) == 0U)
    {
        CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
        DWT->CYCCNT = 0U;
        DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
        start = DWT->CYCCNT;
    }

    while ((DWT->CYCCNT - start) < cycles)
    {
    }
}
