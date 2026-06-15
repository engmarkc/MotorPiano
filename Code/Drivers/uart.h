#ifndef UART_H
#define UART_H

#include <stdint.h>

void     UART_Init(void);
void     UART_SendByte(uint8_t byte);
void     UART_SendArray(const uint8_t *buf, uint16_t len);
void     UART_SendString(const char *str);
void     UART_Printf(const char *fmt, ...);

#endif
