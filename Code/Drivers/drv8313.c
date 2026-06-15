#include "drv8313.h"
#include "stm32f10x_gpio.h"
#include "stm32f10x_rcc.h"
#include "stm32f10x_tim.h"

static uint16_t s_arr;                       /* TIM1 自动重载值 */

/* 将 0‑1000 线性映射到 0‑ARR */
static uint16_t scale(uint16_t duty)
{
    if (duty > 1000) duty = 1000;
    return (uint16_t)((uint32_t)s_arr * duty / 1000);
}

void DRV8313_Init(uint32_t pwm_freq_hz)
{
    /* ---- 时钟 & GPIO ---- */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA |
                           RCC_APB2Periph_AFIO  |
                           RCC_APB2Periph_TIM1, ENABLE);

    GPIO_InitTypeDef gpio;
    gpio.GPIO_Pin   = GPIO_Pin_8 | GPIO_Pin_9 | GPIO_Pin_10;
    gpio.GPIO_Mode  = GPIO_Mode_AF_PP;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &gpio);

    /* ---- 计算分频 & 周期 ---- */
    uint32_t psc = (SystemCoreClock + pwm_freq_hz * 65536u - 1u)
                   / (pwm_freq_hz * 65536u);
    if (psc == 0) psc = 1;
    uint32_t period = SystemCoreClock / (psc * pwm_freq_hz);
    if (period == 0) period = 1;
    s_arr = (uint16_t)(period - 1u);

    /* ---- 时基 ---- */
    TIM_TimeBaseInitTypeDef tb;
    tb.TIM_Prescaler         = (uint16_t)(psc - 1u);
    tb.TIM_CounterMode       = TIM_CounterMode_Up;
    tb.TIM_Period            = s_arr;
    tb.TIM_ClockDivision     = TIM_CKD_DIV1;
    tb.TIM_RepetitionCounter = 0;
    TIM_TimeBaseInit(TIM1, &tb);

    /* ---- 三路 OC（PWM1 模式）---- */
    TIM_OCInitTypeDef oc;
    oc.TIM_OCMode      = TIM_OCMode_PWM1;
    oc.TIM_OutputState = TIM_OutputState_Enable;
    oc.TIM_Pulse       = 0;
    oc.TIM_OCPolarity  = TIM_OCPolarity_High;

    TIM_OC1Init(TIM1, &oc);  TIM_OC1PreloadConfig(TIM1, TIM_OCPreload_Enable);
    TIM_OC2Init(TIM1, &oc);  TIM_OC2PreloadConfig(TIM1, TIM_OCPreload_Enable);
    TIM_OC3Init(TIM1, &oc);  TIM_OC3PreloadConfig(TIM1, TIM_OCPreload_Enable);

    TIM_ARRPreloadConfig(TIM1, ENABLE);
    TIM_CtrlPWMOutputs(TIM1, ENABLE);
    TIM_Cmd(TIM1, ENABLE);
}

void DRV8313_SetDutyABC(uint16_t a, uint16_t b, uint16_t c)
{
    TIM_SetCompare3(TIM1, scale(a));         /* CH3 → Phase A */
    TIM_SetCompare2(TIM1, scale(b));         /* CH2 → Phase B */
    TIM_SetCompare1(TIM1, scale(c));         /* CH1 → Phase C */
}
