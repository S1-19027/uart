#ifndef __UART_H
#define __UART_H

#include "stm32f10x.h"

void RS232_Configuration(void);
void NVIC_Configuration(void);
void USART1_IRQHandler(void)  ;

void RS232_test();
void uart1_init();
#endif