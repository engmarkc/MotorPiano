#include "delay.h"
#include "stm32f10x.h"

void Delay_us(uint32_t us)
{
    if (us == 0u) return;

    uint32_t ticks_per_us = SystemCoreClock / 1000000u;
    if (ticks_per_us == 0u) ticks_per_us = 1u;

    uint32_t max_us = 0xFFFFFFu / ticks_per_us;
    if (us > max_us) us = max_us;

    SysTick->LOAD = ticks_per_us * us;
    SysTick->VAL  = 0;
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_ENABLE_Msk;
    while (!(SysTick->CTRL & SysTick_CTRL_COUNTFLAG_Msk));
    SysTick->CTRL = 0;
}

void Delay_ms(uint32_t ms)
{
    while (ms--) Delay_us(1000);
}
