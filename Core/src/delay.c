
#include "delay.h"

static volatile uint32_t delay_counter = 0;

void SysTick_Handler(void)
{
    if (delay_counter > 0)
    {
        delay_counter--;
    }
}

void Delay_Init(void)
{
    SysTick_Config(SystemCoreClock / 1000);
}

void Delay_ms(uint32_t ms)
{
    delay_counter = ms;

    while (delay_counter > 0);
}

void Delay_us(uint32_t us)
{
    volatile uint32_t i;

    while (us--)
    {
        for (i = 0; i < 8; i++)
        {
            __NOP();
        }
    }
}
