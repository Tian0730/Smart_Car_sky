#ifndef __TEST_H
#define __TEST_H

#include "stm32f1xx_hal.h"

/**
  * @brief  步进电机测试函数
  * @retval None
  */
void StepMotor_Test(void);
void motor_dir_test(void);
void Laser_test(void);

/**
  * @brief  电机速度调节测试函数
  * @note   通过调节PWM占空比来控制电机速度
  * @retval None
  */
void Motor_Speed_Test(void);

/**
  * @brief  设置电机速度
  * @param  motor: 电机编号 (1或2)
  * @param  duty_cycle: 占空比 (0-100)
  * @retval None
  */
void Set_Motor_Speed(uint8_t motor, uint8_t duty_cycle);

/**
  * @brief  启动电机
  * @param  motor: 电机编号 (1或2)
  * @param  direction: 方向 (0=正向, 1=反向)
  * @retval None
  */
void Start_Motor(uint8_t motor, uint8_t direction);

/**
  * @brief  停止电机
  * @param  motor: 电机编号 (1或2，0表示全部)
  * @retval None
  */
void Stop_Motor(uint8_t motor);

#endif /* __TEST_H */