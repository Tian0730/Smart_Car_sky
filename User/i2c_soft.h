#ifndef __I2C_SOFT_H
#define __I2C_SOFT_H

#include "stm32f1xx_hal.h"

/* 软件I2C引脚定义 (根据硬件连接图: MPU-SCL=PA6, MPU-SDA=PA7) */
#define I2C_SCL_PIN    GPIO_PIN_6
#define I2C_SDA_PIN    GPIO_PIN_7
#define I2C_GPIO_PORT  GPIOA

/* 引脚操作宏 */
#define SCL_H() HAL_GPIO_WritePin(I2C_GPIO_PORT, I2C_SCL_PIN, GPIO_PIN_SET)
#define SCL_L() HAL_GPIO_WritePin(I2C_GPIO_PORT, I2C_SCL_PIN, GPIO_PIN_RESET)
#define SDA_H() HAL_GPIO_WritePin(I2C_GPIO_PORT, I2C_SDA_PIN, GPIO_PIN_SET)
#define SDA_L() HAL_GPIO_WritePin(I2C_GPIO_PORT, I2C_SDA_PIN, GPIO_PIN_RESET)
#define SDA_READ() HAL_GPIO_ReadPin(I2C_GPIO_PORT, I2C_SDA_PIN)

/* 函数声明 */
void I2C_Soft_Init(void);
void I2C_Soft_Start(void);
void I2C_Soft_Stop(void);
uint8_t I2C_Soft_Wait_Ack(void);
void I2C_Soft_Ack(void);
void I2C_Soft_NAck(void);
void I2C_Soft_Send_Byte(uint8_t data);
uint8_t I2C_Soft_Read_Byte(uint8_t ack);

#endif /* __I2C_SOFT_H */
