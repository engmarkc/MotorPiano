/**
 * @file  stm32f10x_it.c
 * @brief 中断服务程序
 *
 * 注意: USART2_IRQHandler 在 uart.c 中实现。
 */
#include "stm32f10x.h"
#include "spwm.h"

/* ---- Cortex-M3 异常 ---- */

void NMI_Handler(void)        {}
void HardFault_Handler(void)  { while (1); }
void MemManage_Handler(void)  { while (1); }
void BusFault_Handler(void)   { while (1); }
void UsageFault_Handler(void) { while (1); }
void SVC_Handler(void)        {}
void DebugMon_Handler(void)   {}
void PendSV_Handler(void)     {}
void SysTick_Handler(void)    {}

/* ---- TIM2 更新中断：SPWM 波形输出 ---- */

void TIM2_IRQHandler(void)
{
    if (TIM_GetITStatus(TIM2, TIM_IT_Update) == SET) {
        SPWM_Update();
        TIM_ClearITPendingBit(TIM2, TIM_IT_Update);
    }
}
