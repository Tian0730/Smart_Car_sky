#ifndef __K230_SEND_H
#define __K230_SEND_H

#include "stm32f1xx_hal.h"

/* 文本协议: B:xxx\\r\\n  T:xxx\\r\\n  B:err\\r\\n */
#define K230_LINE_BUF_SIZE      32
#define K230_LINE_TERM          '\n'

/* 电机选择 */
#define MOTOR_X                 0
#define MOTOR_Y                 1

/* 方向定义 */
#define MOTOR_DIR_FORWARD       0
#define MOTOR_DIR_REVERSE       1

/* 外部变量声明 */
extern uint8_t k230_rx_data;

/* 函数声明 */
void k230_init(void);
void k230_process_byte(uint8_t byte);

void k230_set_motor_speed(uint8_t motor, uint16_t speed);
void k230_set_motor_direction(uint8_t motor, uint8_t direction);

#endif