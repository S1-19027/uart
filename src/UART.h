#ifndef __UART_H
#define __UART_H

#include "stm32f10x.h"

void RS232_Configuration(void);
void NVIC_Configuration(void);
void USART1_IRQHandler(void)  ;
void USART1_SendByte(uint8_t data);
uint8_t CRC8_Calc(uint8_t *buf, uint8_t len);
void RS232_test(void);
void uart1_init(void);
void USART1_SendFrame(uint8_t *buf, uint16_t len);
#endif