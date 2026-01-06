#ifndef __UART_H
#define __UART_H

#include "stm32f10x.h"

void RS232_Configuration(void);
void NVIC_Configuration(void);
void USART1_IRQHandler(void)  ;
void USART1_SendByte(uint8_t data);
void UART_TimeoutHandler(void);
void RS232_test();
void USART1_SendFrame(uint8_t *buf, uint16_t len);
void uart1_init();
static inline void UART_ResetRxState(void);
#endif