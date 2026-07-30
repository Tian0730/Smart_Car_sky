/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : K230_send.h
  * @brief          : K230电机指令接收与步进电机驱动头文件
  ******************************************************************************
  */
/* USER CODE END Header */

#ifndef __K230_SEND_H
#define __K230_SEND_H

#include "stm32f1xx_hal.h"

/* 协议定义 */
#define K230_FRAME_SIZE      7       /* 电机指令帧长度 */
#define K230_FRAME_HEADER    0xBB    /* 电机指令帧头 */

#define GYRO_FRAME_SIZE      7       /* 陀螺仪数据帧长度 */
#define GYRO_FRAME_HEADER    0xAA    /* 陀螺仪数据帧头 */
#define GYRO_DATA_TYPE       0x01    /* 数据类型标识：陀螺仪角速度 */

/* 电机地址定义 */
#define MOTOR_X_ADDR         1       /* X轴电机地址 */
#define MOTOR_Y_ADDR         2       /* Y轴电机地址 */

/* 电机选择 */
#define MOTOR_X              0       /* X轴电机 */
#define MOTOR_Y              1       /* Y轴电机 */

/* 方向定义 */
#define MOTOR_DIR_FORWARD    0       /* 正向 */
#define MOTOR_DIR_REVERSE    1       /* 反向 */

/* 接收状态定义 */
typedef enum {
    K230_STATE_IDLE = 0,       /* 空闲状态 */
    K230_STATE_RECEIVING       /* 接收中 */
} k230_rx_state_t;

/* 处理结果定义 */
typedef enum {
    K230_OK = 0,               /* 成功 */
    K230_ERROR_INVALID_HEADER, /* 无效帧头 */
    K230_ERROR_CHECKSUM,       /* 校验和错误 */
    K230_ERROR_INVALID_ADDR,   /* 无效电机地址 */
    K230_ERROR_INVALID_DIR,    /* 无效方向 */
    K230_ERROR_TX              /* 发送错误 */
} k230_result_t;

/* 电机指令结构 */
typedef struct {
    uint8_t direction;          /* 方向 (0=正向, 1=反向) */
    uint16_t speed;             /* 速度 (0-65535) */
    uint8_t valid;              /* 指令有效标志 */
} motor_cmd_t;

/* 外部变量声明 */
extern uint8_t k230_rx_data;   /* K230接收数据缓冲区（用于中断接收）*/

/* 函数声明 */

/**
  * @brief  K230通信初始化
  * @retval None
  */
void k230_init(void);

/**
  * @brief  处理接收到的字节
  * @param  byte: 接收到的字节
  * @retval 处理结果
  */
k230_result_t k230_process_byte(uint8_t byte);

/**
  * @brief  K230指令处理主函数
  * @retval None
  */
void k230_handle_motor_cmd(void);

/**
  * @brief  发送陀螺仪数据到K230
  * @param  gz: Z轴角速度 (单位: 0.01dps)
  * @param  gx: X轴角速度 (单位: 0.01dps)
  * @retval 发送结果
  */
k230_result_t k230_send_gyro_data(int16_t gz, int16_t gx);

/**
  * @brief  设置电机速度
  * @param  motor: 电机选择 (MOTOR_X 或 MOTOR_Y)
  * @param  speed: 速度值 (0-65535)
  * @retval None
  */
void k230_set_motor_speed(uint8_t motor, uint16_t speed);

/**
  * @brief  设置电机方向
  * @param  motor: 电机选择 (MOTOR_X 或 MOTOR_Y)
  * @param  direction: 方向 (0=正向, 1=反向)
  * @retval None
  */
void k230_set_motor_direction(uint8_t motor, uint8_t direction);

#endif /* __K230_SEND_H */
