#include "uart.h"
#include "protocol.h"
#include "stm32f10x.h"
#include <stdio.h>
#include <stdarg.h>

void UART_Init(void)
{
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

    /* PA2=TX (AF_PP), PA3=RX (IPU) */
    GPIO_InitTypeDef gpio = {
        .GPIO_Pin   = GPIO_Pin_2,
        .GPIO_Mode  = GPIO_Mode_AF_PP,
        .GPIO_Speed = GPIO_Speed_50MHz,
    };
    GPIO_Init(GPIOA, &gpio);

    gpio.GPIO_Pin  = GPIO_Pin_3;
    gpio.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(GPIOA, &gpio);

    /* USART2: 115200-8N1 */
    USART_InitTypeDef uart = {
        .USART_BaudRate            = 115200,
        .USART_WordLength          = USART_WordLength_8b,
        .USART_StopBits            = USART_StopBits_1,
        .USART_Parity              = USART_Parity_No,
        .USART_HardwareFlowControl = USART_HardwareFlowControl_None,
        .USART_Mode                = USART_Mode_Tx | USART_Mode_Rx,
    };
    USART_Init(USART2, &uart);

    /* 接收中断 */
    USART_ITConfig(USART2, USART_IT_RXNE, ENABLE);

    NVIC_InitTypeDef nvic = {
        .NVIC_IRQChannel                   = USART2_IRQn,
        .NVIC_IRQChannelPreemptionPriority = 2,
        .NVIC_IRQChannelSubPriority        = 3,
        .NVIC_IRQChannelCmd                = ENABLE,
    };
    NVIC_Init(&nvic);

    USART_Cmd(USART2, ENABLE);
}

/* ---- 发送 ---- */

void UART_SendByte(uint8_t byte)
{
    USART_SendData(USART2, byte);
    while (USART_GetFlagStatus(USART2, USART_FLAG_TXE) == RESET);
}

void UART_SendArray(const uint8_t *buf, uint16_t len)
{
    for (uint16_t i = 0; i < len; i++)
        UART_SendByte(buf[i]);
}

void UART_SendString(const char *str)
{
    while (*str) UART_SendByte((uint8_t)*str++);
}

void UART_Printf(const char *fmt, ...)
{
    char buf[128];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    UART_SendString(buf);
}

/* ---- 接收中断 ---- */

void USART2_IRQHandler(void)
{
    /* 清除错误标志 */
    uint16_t sr = USART2->SR;
    if (sr & (USART_SR_ORE | USART_SR_FE | USART_SR_NE | USART_SR_PE)) {
        (void)USART2->DR;
    }

    /* 逐字节送入协议解析器 */
    while (USART2->SR & USART_SR_RXNE) {
        Protocol_FeedByte((uint8_t)USART2->DR);
    }
}

/* printf 重定向 */
int fputc(int ch, FILE *f)
{
    (void)f;
    UART_SendByte((uint8_t)ch);
    return ch;
}
