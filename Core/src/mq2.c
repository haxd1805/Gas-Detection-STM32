#include "mq2.h"
#include "delay.h"

static uint16_t mq2_baseline = MQ2_DEFAULT_BASE;
static uint8_t  mq2_alarm    = 0U;

void MQ2_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    ADC_InitTypeDef  ADC_InitStructure;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_ADC1, ENABLE);
    RCC_ADCCLKConfig(RCC_PCLK2_Div6);               /* 72MHz / 6 = 12MHz (<14MHz) */

    /* PA0 = Analog input */
    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_0;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    ADC_DeInit(ADC1);
    ADC_StructInit(&ADC_InitStructure);
    ADC_InitStructure.ADC_Mode               = ADC_Mode_Independent;
    ADC_InitStructure.ADC_ScanConvMode       = DISABLE;
    ADC_InitStructure.ADC_ContinuousConvMode = DISABLE;
    ADC_InitStructure.ADC_ExternalTrigConv   = ADC_ExternalTrigConv_None;
    ADC_InitStructure.ADC_DataAlign          = ADC_DataAlign_Right;
    ADC_InitStructure.ADC_NbrOfChannel       = 1U;
    ADC_Init(ADC1, &ADC_InitStructure);

    ADC_RegularChannelConfig(ADC1, ADC_Channel_0, 1U, ADC_SampleTime_239Cycles5);

    ADC_Cmd(ADC1, ENABLE);
    Delay_ms(2U);                                   /* Cho ADC on dinh (tSTAB) */

    ADC_ResetCalibration(ADC1);
    while (ADC_GetResetCalibrationStatus(ADC1) == SET) { }
    ADC_StartCalibration(ADC1);
    while (ADC_GetCalibrationStatus(ADC1) == SET) { }
}

uint16_t MQ2_ReadADC(void)
{
    ADC_ClearFlag(ADC1, ADC_FLAG_EOC);
    ADC_SoftwareStartConvCmd(ADC1, ENABLE);
    while (ADC_GetFlagStatus(ADC1, ADC_FLAG_EOC) == RESET) { }
    return ADC_GetConversionValue(ADC1);
}

/* Trung binh co loai bo gia tri lon nhat & nho nhat (chong nhieu) */
uint16_t MQ2_ReadAverage(uint8_t samples)
{
    uint32_t sum = 0U;
    uint16_t val, vmin = 0xFFFFU, vmax = 0U;
    uint8_t  i;

    if (samples < 3U) {
        return MQ2_ReadADC();
    }

    for (i = 0U; i < samples; i++) {
        val = MQ2_ReadADC();
        sum += val;
        if (val < vmin) { vmin = val; }
        if (val > vmax) { vmax = val; }
        Delay_ms(5U);
    }

    sum -= ((uint32_t)vmin + (uint32_t)vmax);
    return (uint16_t)(sum / (uint32_t)(samples - 2U));
}

/* Do muc nen trong khong khi sach (goi SAU khi da lam nong) */
uint16_t MQ2_Calibrate(void)
{
    uint32_t sum = 0U;
    uint8_t  i;
    uint16_t base;

    for (i = 0U; i < 20U; i++) {
        sum += MQ2_ReadAverage(10U);
    }
    base = (uint16_t)(sum / 20U);

    /* Neu luc hieu chuan dang co gas (nen qua cao) -> dung gia tri mac dinh */
    mq2_baseline = (base > MQ2_MAX_BASELINE) ? MQ2_DEFAULT_BASE : base;
    mq2_alarm = 0U;
    return mq2_baseline;
}

uint16_t MQ2_GetBaseline(void)
{
    return mq2_baseline;
}

/* Bao dong khi vuot (nen + DELTA), chi het bao dong khi xuong duoi (nguong - HYST) */
uint8_t MQ2_CheckGas(uint16_t value)
{
    uint16_t on_level  = (uint16_t)(mq2_baseline + MQ2_GAS_DELTA);
    uint16_t off_level = (uint16_t)(on_level - MQ2_HYSTERESIS);

    if (mq2_alarm == 0U) {
        if (value >= on_level)  { mq2_alarm = 1U; }
    } else {
        if (value <= off_level) { mq2_alarm = 0U; }
    }
    return mq2_alarm;
}

uint16_t MQ2_ToMillivolt(uint16_t adc)
{
    return (uint16_t)(((uint32_t)adc * 3300U) / 4095U);
}