#include "system_monitor.h"

#define VREFINT_CAL_ADDR ((uint16_t *)0x1FF1E860UL)
#define VREFINT_CAL_VREF 3300UL
#define TEMPSENSOR_CAL1_ADDR ((uint16_t *)0x1FF1E820UL)
#define TEMPSENSOR_CAL2_ADDR ((uint16_t *)0x1FF1E840UL)
#define TEMPSENSOR_CAL1_TEMP 30L
#define TEMPSENSOR_STAB_DELAY_US 26UL
#define ADC_INTERNAL_CHANNEL_TEMPSENSOR 18U
#define ADC_INTERNAL_CHANNEL_VREFINT 19U
#define ADC_INTERNAL_SAMPLE_COUNT 8U
#define CPU_TIMER_HZ 1000000UL

static uint32_t cpu_window_last_tick = 0U;
static uint32_t cpu_window_last_count = 0U;
static uint32_t cpu_busy_time_us = 0U;
static uint32_t cpu_loop_start_count = 0U;
static uint8_t cpu_loop_active = 0U;
static uint8_t cpu_load_percent = 0U;
static uint8_t mcu_temp_valid = 0U;
static int16_t mcu_temp_celsius_x10 = 0;
static uint16_t mcu_vdda_mv = 3300U;
static uint32_t temp_last_update_tick = 0U;
static uint8_t adc3_temp_ready = 0U;

static uint8_t SystemMonitor_GetCpuLoadPercentInternal(void);
static void CpuTimer_Init(void);
static uint32_t CpuTimer_GetCount(void);
static void ADC3_TempSensor_Init(void);
static uint8_t ADC3_ReadInternalChannel(uint32_t channel, uint32_t *raw_value);
static uint8_t ADC3_ReadInternalAverage(uint32_t channel, uint32_t sample_count, uint32_t *raw_value);
static void TempSensor_Update(void);

void SystemMonitor_Init(void)
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
    DWT->CYCCNT = 0U;

    CpuTimer_Init();
    cpu_window_last_tick = HAL_GetTick();
    cpu_window_last_count = CpuTimer_GetCount();
    cpu_busy_time_us = 0U;
    cpu_loop_start_count = cpu_window_last_count;
    cpu_loop_active = 0U;
    cpu_load_percent = 0U;
    temp_last_update_tick = 0U;

    ADC3_TempSensor_Init();
}

void SystemMonitor_Update(void)
{
    cpu_load_percent = SystemMonitor_GetCpuLoadPercentInternal();
    TempSensor_Update();
}

void SystemMonitor_IdleHook(void)
{
    /* Kept as a no-op so existing call sites remain safe. */
}

void SystemMonitor_LoopBegin(void)
{
    if (cpu_loop_active == 0U)
    {
        cpu_loop_start_count = CpuTimer_GetCount();
        cpu_loop_active = 1U;
    }
}

void SystemMonitor_LoopEnd(void)
{
    if (cpu_loop_active != 0U)
    {
        cpu_busy_time_us += (CpuTimer_GetCount() - cpu_loop_start_count);
        cpu_loop_active = 0U;
    }
}

uint8_t SystemMonitor_GetCpuLoadPercent(void)
{
    return cpu_load_percent;
}

uint8_t SystemMonitor_IsTemperatureValid(void)
{
    return mcu_temp_valid;
}

int16_t SystemMonitor_GetTemperatureCelsiusX10(void)
{
    return mcu_temp_celsius_x10;
}

uint16_t SystemMonitor_GetVddaMv(void)
{
    return mcu_vdda_mv;
}

static uint8_t SystemMonitor_GetCpuLoadPercentInternal(void)
{
    uint32_t now = HAL_GetTick();
    uint32_t elapsed_ms;
    uint32_t now_count = CpuTimer_GetCount();
    uint32_t busy_time_snapshot;
    uint32_t total_time_us;

    if ((now - cpu_window_last_tick) < 1000U)
    {
        return cpu_load_percent;
    }

    elapsed_ms = now - cpu_window_last_tick;
    cpu_window_last_tick = now;
    total_time_us = now_count - cpu_window_last_count;
    cpu_window_last_count = now_count;
    busy_time_snapshot = cpu_busy_time_us;
    cpu_busy_time_us = 0U;

    if (elapsed_ms == 0U)
    {
        return cpu_load_percent;
    }

    if (total_time_us == 0U)
    {
        return cpu_load_percent;
    }

    if (busy_time_snapshot >= total_time_us)
    {
        return 100U;
    }

    return (uint8_t)(((uint64_t)busy_time_snapshot * 100ULL) / total_time_us);
}

static void CpuTimer_Init(void)
{
    uint32_t pclk1_hz;
    uint32_t timclk_hz;
    uint32_t prescaler;

    __HAL_RCC_TIM2_CLK_ENABLE();

    pclk1_hz = HAL_RCC_GetPCLK1Freq();
    timclk_hz = pclk1_hz;
    if (READ_BIT(RCC->D2CFGR, RCC_D2CFGR_D2PPRE1) != 0U)
    {
        timclk_hz = pclk1_hz * 2U;
    }

    prescaler = (timclk_hz / CPU_TIMER_HZ);
    if (prescaler == 0U)
    {
        prescaler = 1U;
    }

    TIM2->CR1 = 0U;
    TIM2->PSC = (uint32_t)(prescaler - 1U);
    TIM2->ARR = 0xFFFFFFFFUL;
    TIM2->EGR = TIM_EGR_UG;
    TIM2->CNT = 0U;
    TIM2->SR = 0U;
    TIM2->CR1 = TIM_CR1_CEN;
}

static uint32_t CpuTimer_GetCount(void)
{
    return TIM2->CNT;
}

static void ADC3_TempSensor_Init(void)
{
    RCC_PeriphCLKInitTypeDef PeriphClkInitStruct = {0};

    PeriphClkInitStruct.PeriphClockSelection = RCC_PERIPHCLK_ADC;
    PeriphClkInitStruct.AdcClockSelection = RCC_ADCCLKSOURCE_CLKP;
    if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct) != HAL_OK)
    {
        adc3_temp_ready = 0U;
        mcu_temp_valid = 0U;
        return;
    }

    __HAL_RCC_ADC3_CLK_ENABLE();

    CLEAR_BIT(ADC3->CR, ADC_CR_DEEPPWD);
    SET_BIT(ADC3->CR, ADC_CR_ADVREGEN);
    HAL_Delay(1);

    SET_BIT(ADC3->CR, ADC_CR_ADCALLIN);
    SET_BIT(ADC3->CR, ADC_CR_ADCAL);
    while ((ADC3->CR & ADC_CR_ADCAL) != 0U)
    {
    }

    MODIFY_REG(ADC3_COMMON->CCR, ADC_CCR_PRESC, ADC_CCR_PRESC_0);
    SET_BIT(ADC3_COMMON->CCR, ADC_CCR_TSEN | ADC_CCR_VREFEN);

    {
        uint32_t wait_loop = ((TEMPSENSOR_STAB_DELAY_US * (SystemCoreClock / 1000000UL)) / 10UL);
        while (wait_loop-- > 0U)
        {
            __NOP();
        }
    }

    CLEAR_BIT(ADC3->CFGR, ADC_CFGR_CONT | ADC_CFGR_RES);
    ADC3->PCSEL = ADC_PCSEL_PCSEL_18 | ADC_PCSEL_PCSEL_19;

    MODIFY_REG(ADC3->SMPR2,
               ADC_SMPR2_SMP18 | ADC_SMPR2_SMP19,
               ADC_SMPR2_SMP18 | ADC_SMPR2_SMP18_0 | ADC_SMPR2_SMP18_1 | ADC_SMPR2_SMP18_2 |
               ADC_SMPR2_SMP19 | ADC_SMPR2_SMP19_0 | ADC_SMPR2_SMP19_1 | ADC_SMPR2_SMP19_2);

    ADC3->SQR1 = 0U;
    ADC3->ISR = ADC_ISR_ADRDY;
    SET_BIT(ADC3->CR, ADC_CR_ADEN);
    while ((ADC3->ISR & ADC_ISR_ADRDY) == 0U)
    {
    }

    adc3_temp_ready = 1U;
}

static uint8_t ADC3_ReadInternalChannel(uint32_t channel, uint32_t *raw_value)
{
    if (raw_value == NULL)
    {
        return 0U;
    }

    while ((ADC3->CR & ADC_CR_ADSTART) != 0U)
    {
    }

    ADC3->SQR1 = (channel << ADC_SQR1_SQ1_Pos);
    ADC3->ISR = ADC_ISR_EOC | ADC_ISR_EOS | ADC_ISR_OVR;

    SET_BIT(ADC3->CR, ADC_CR_ADSTART);

    while ((ADC3->ISR & ADC_ISR_EOC) == 0U)
    {
    }

    *raw_value = ADC3->DR;
    ADC3->ISR = ADC_ISR_EOC | ADC_ISR_EOS;

    return 1U;
}

static uint8_t ADC3_ReadInternalAverage(uint32_t channel, uint32_t sample_count, uint32_t *raw_value)
{
    uint32_t i;
    uint32_t sample = 0U;
    uint64_t sum = 0U;

    if ((raw_value == NULL) || (sample_count == 0U))
    {
        return 0U;
    }

    for (i = 0U; i < sample_count; i++)
    {
        if (ADC3_ReadInternalChannel(channel, &sample) == 0U)
        {
            return 0U;
        }

        sum += sample;
    }

    *raw_value = (uint32_t)(sum / sample_count);
    return 1U;
}

static void TempSensor_Update(void)
{
    uint32_t now = HAL_GetTick();
    uint32_t vref_raw;
    uint32_t temp_raw;
    uint32_t vdda_mv;
    int32_t cal2_temp = ((((DBGMCU->IDCODE) >> 16) <= ((uint32_t)0x1003)) ? 110L : 130L);
    int32_t scaled_temp_raw;
    int32_t numerator;
    int32_t denominator;
    int32_t temp_c_x10;

    if (adc3_temp_ready == 0U)
    {
        mcu_temp_valid = 0U;
        return;
    }

    if ((now - temp_last_update_tick) < 500U)
    {
        return;
    }

    temp_last_update_tick = now;

    if (ADC3_ReadInternalAverage(ADC_INTERNAL_CHANNEL_VREFINT,
                                 ADC_INTERNAL_SAMPLE_COUNT,
                                 &vref_raw) == 0U)
    {
        mcu_temp_valid = 0U;
        return;
    }

    if (ADC3_ReadInternalAverage(ADC_INTERNAL_CHANNEL_TEMPSENSOR,
                                 ADC_INTERNAL_SAMPLE_COUNT,
                                 &temp_raw) == 0U)
    {
        mcu_temp_valid = 0U;
        return;
    }

    if (vref_raw == 0U)
    {
        mcu_temp_valid = 0U;
        return;
    }

    vdda_mv = (((uint32_t)(*VREFINT_CAL_ADDR)) * VREFINT_CAL_VREF) / vref_raw;
    scaled_temp_raw = (int32_t)(((uint64_t)temp_raw * (uint64_t)vdda_mv) / VREFINT_CAL_VREF);
    numerator = (scaled_temp_raw - (int32_t)(*TEMPSENSOR_CAL1_ADDR)) * (cal2_temp - TEMPSENSOR_CAL1_TEMP);
    denominator = (int32_t)(*TEMPSENSOR_CAL2_ADDR) - (int32_t)(*TEMPSENSOR_CAL1_ADDR);

    if (denominator == 0)
    {
        mcu_temp_valid = 0U;
        return;
    }

    temp_c_x10 = ((numerator * 10) / denominator) + (TEMPSENSOR_CAL1_TEMP * 10);

    mcu_vdda_mv = (uint16_t)vdda_mv;
    mcu_temp_celsius_x10 = (int16_t)temp_c_x10;
    mcu_temp_valid = 1U;
}
