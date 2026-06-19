/**
 * 系统初始化顺序:
 *   UART → TIM1(PWM) → TIM2(SPWM更新) → SPWM
 *
 * 主循环中处理串口协议命令，TIM2 ISR 负责 SPWM 波形输出。
 */
#include "stm32f10x.h"
#include "uart.h"
#include "timer.h"
// #include "drv8313.h"
#include "mp6540.h"
#include "spwm.h"
#include "protocol.h"
#include "music.h"
#include "delay.h"

/* ---- 示例旋律：小星星 ---- */
static const uint8_t melody_little_star[] = {
    1, 1, 5, 5, 6, 6, 5,
    4, 4, 3, 3, 2, 2, 1,
    5, 5, 4, 4, 3, 3, 2,
    5, 5, 4, 4, 3, 3, 2,
    1, 1, 5, 5, 6, 6, 5,
    4, 4, 3, 3, 2, 2, 1,
};

int main(void)
{
    /* ---- 外设初始化 ---- */
    UART_Init();
    // DRV8313_Init(20000);                    /* TIM1 PWM 20 kHz          */
    MP6540_Init(20000);                          /* MP6540                    */
    Timer_Init(100);                        /* TIM2 中断 100 µs → 10 kHz */
    SPWM_Init(100, 0.0f, 0.0f);             /* SPWM 待机                 */

    UART_Printf("Motor Piano ready.\r\n");

    /* ---- 上电演示：播放小星星 ---- */
    // Music_PlayMelody(melody_little_star, sizeof(melody_little_star), 300, 0.3f);

    /* ---- 主循环 ---- */
    while (1) {
        Protocol_Service();                 /* 处理串口钢琴命令       */
    }
}
