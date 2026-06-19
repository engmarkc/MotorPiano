#include "mp6540.h"
#include "stm32f10x_gpio.h"
#include "stm32f10x_rcc.h"
#include "stm32f10x_tim.h"

static uint16_t s_arr = 0;

static uint16_t scale_to_ccr(uint16_t duty) {
    if (duty > 1000) duty = 1000;
    return (uint32_t)s_arr * duty / 1000;
}

void MP6540_Init(uint32_t pwm_freq_hz) {
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOB | RCC_APB2Periph_AFIO | RCC_APB2Periph_TIM1, ENABLE);

    GPIO_PinRemapConfig(GPIO_Remap_SWJ_JTAGDisable, ENABLE);

    GPIO_InitTypeDef gpio;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;

    gpio.GPIO_Pin = GPIO_Pin_8 | GPIO_Pin_9 | GPIO_Pin_10;
    gpio.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_Init(GPIOA, &gpio);

    gpio.GPIO_Pin = GPIO_Pin_3 | GPIO_Pin_4 | GPIO_Pin_5 | GPIO_Pin_9;
    gpio.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_Init(GPIOB, &gpio);

    gpio.GPIO_Pin = GPIO_Pin_8;
    gpio.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(GPIOB, &gpio);

    uint32_t tim_clk = SystemCoreClock;
    uint32_t psc = (tim_clk + pwm_freq_hz * 65536u - 1u) / (pwm_freq_hz * 65536u);
    if (psc == 0) psc = 1;
    uint32_t period = tim_clk / (psc * pwm_freq_hz);
    if (period == 0) period = 1;
    s_arr = (uint16_t)(period - 1u);

    TIM_TimeBaseInitTypeDef tb;
    tb.TIM_Prescaler = (uint16_t)(psc - 1u);
    tb.TIM_CounterMode = TIM_CounterMode_CenterAligned1;
    tb.TIM_Period = s_arr;
    tb.TIM_ClockDivision = TIM_CKD_DIV1;
    tb.TIM_RepetitionCounter = 1;
    TIM_TimeBaseInit(TIM1, &tb);

    TIM1->CR1 |= TIM_CR1_URS;

    TIM_OCInitTypeDef oc;
    oc.TIM_OCMode = TIM_OCMode_PWM1;
    oc.TIM_OutputState = TIM_OutputState_Enable;
    oc.TIM_Pulse = 0;
    oc.TIM_OCPolarity = TIM_OCPolarity_High;

    TIM_OC1Init(TIM1, &oc);
    TIM_OC1PreloadConfig(TIM1, TIM_OCPreload_Enable);

    TIM_OC2Init(TIM1, &oc);
    TIM_OC2PreloadConfig(TIM1, TIM_OCPreload_Enable);

    TIM_OC3Init(TIM1, &oc);
    TIM_OC3PreloadConfig(TIM1, TIM_OCPreload_Enable);

    TIM_ITConfig(TIM1, TIM_IT_Update, ENABLE);

    NVIC_InitTypeDef nvic;
    nvic.NVIC_IRQChannel = TIM1_UP_IRQn;
    nvic.NVIC_IRQChannelPreemptionPriority = 0;
    nvic.NVIC_IRQChannelSubPriority = 0;
    nvic.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&nvic);

    TIM_ARRPreloadConfig(TIM1, ENABLE);
    TIM_CtrlPWMOutputs(TIM1, ENABLE);
    TIM_Cmd(TIM1, ENABLE);
}

void MP6540_SetEnable(uint8_t ena, uint8_t enb, uint8_t enc, uint8_t nsleep) {
    if (ena) GPIO_SetBits(GPIOB, GPIO_Pin_3); else GPIO_ResetBits(GPIOB, GPIO_Pin_3);
    if (enb) GPIO_SetBits(GPIOB, GPIO_Pin_4); else GPIO_ResetBits(GPIOB, GPIO_Pin_4);
    if (enc) GPIO_SetBits(GPIOB, GPIO_Pin_5); else GPIO_ResetBits(GPIOB, GPIO_Pin_5);
    if (nsleep) GPIO_SetBits(GPIOB, GPIO_Pin_9); else GPIO_ResetBits(GPIOB, GPIO_Pin_9);
}

void MP6540_SetDutyA(uint16_t duty) { TIM_SetCompare3(TIM1, scale_to_ccr(duty)); }
void MP6540_SetDutyB(uint16_t duty) { TIM_SetCompare2(TIM1, scale_to_ccr(duty)); }
void MP6540_SetDutyC(uint16_t duty) { TIM_SetCompare1(TIM1, scale_to_ccr(duty)); }

void MP6540_SetDutyABC(uint16_t a, uint16_t b, uint16_t c) {
    TIM_SetCompare3(TIM1, scale_to_ccr(a));
    TIM_SetCompare2(TIM1, scale_to_ccr(b));
    TIM_SetCompare1(TIM1, scale_to_ccr(c));
}

uint8_t MP6540_ReadFault(void) {
    return (GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_8) == Bit_RESET);
}
