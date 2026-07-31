#ifndef __DEBUG_UART_H
#define __DEBUG_UART_H

#include "stm32f1xx_hal.h"

#define DEBUG_LINE_BUF_SIZE  64

/* 外部变量：USART3 接收字节（中断用） */
extern uint8_t debug_rx_data;

void debug_uart_init(void);
void debug_uart_process_byte(uint8_t byte);

/* VOFA+ FireWater 协议: c1,c2,c3,c4\n */
void vofa_send(float c1, float c2, float c3, float c4);

#endif