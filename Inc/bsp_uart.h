#ifndef BSP_UART_H
#define BSP_UART_H

#include <stdint.h>

void BSP_USART1_Init(void);

void BSP_UART_PutChar(char c);

void BSP_UART_Puts(const char *str);

#endif /* BSP_UART_H */
