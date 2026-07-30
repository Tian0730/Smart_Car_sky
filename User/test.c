#include "D36a.h"
#include "tim.h"
#include "stm32f1xx_hal_tim.h"
#include "test.h"
#include <stdio.h>

/**
  * @brief  步进电机测试函数
  * @retval None
  */
void StepMotor_Test(void)
{
	// 电机1正转0.5秒
	DIR1_L();  // 正向：DIR引脚置低
	HAL_Delay(5);  // 等待DIR信号稳定
	__HAL_TIM_SET_COUNTER(&htim4, 0);  // 重置计数器
	HAL_TIM_PWM_Start(&htim4, TIM_CHANNEL_1);
	printf("电机1正转\r\n");
	HAL_Delay(200);
	
	// 电机1停止
	HAL_TIM_PWM_Stop(&htim4, TIM_CHANNEL_1);
	printf("电机1停止\r\n");
	HAL_Delay(2000);

	// 电机1反转0.5秒
	DIR1_H();  // 反向：DIR引脚置高
	HAL_Delay(5);  // 等待DIR信号稳定
	__HAL_TIM_SET_COUNTER(&htim4, 0);  // 重置计数器
	HAL_TIM_PWM_Start(&htim4, TIM_CHANNEL_1);
	printf("电机1反转\r\n");
	HAL_Delay(200);
	
	// 电机1停止
	HAL_TIM_PWM_Stop(&htim4, TIM_CHANNEL_1);
	printf("电机1停止\r\n");
	HAL_Delay(2000);
	
	// 电机2正转0.5秒
	DIR2_L();  // 正向：DIR引脚置低
	HAL_Delay(5);  // 等待DIR信号稳定
	__HAL_TIM_SET_COUNTER(&htim3, 0);  // 重置计数器
	HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
	printf("电机2正转\r\n");
	HAL_Delay(200);
	
	// 电机2停止
	HAL_TIM_PWM_Stop(&htim3, TIM_CHANNEL_1);
	printf("电机2停止\r\n");
	HAL_Delay(2000);

	// 电机2反转0.5秒
	DIR2_H();  // 反向：DIR引脚置高
	HAL_Delay(5);  // 等待DIR信号稳定
	__HAL_TIM_SET_COUNTER(&htim3, 0);  // 重置计数器
	HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
	printf("电机2反转\r\n");
	HAL_Delay(200);
	
	// 电机2停止
	HAL_TIM_PWM_Stop(&htim3, TIM_CHANNEL_1);
	printf("电机2停止\r\n");
	HAL_Delay(2000);
	
	// 两个电机同时正转0.5秒
	DIR1_L();  // 正向：DIR引脚置低
	DIR2_L();  // 正向：DIR引脚置低
	HAL_Delay(5);  // 等待DIR信号稳定
	__HAL_TIM_SET_COUNTER(&htim4, 0);  // 重置计数器
	__HAL_TIM_SET_COUNTER(&htim3, 0);  // 重置计数器
	HAL_TIM_PWM_Start(&htim4, TIM_CHANNEL_1);
	HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
	printf("双电机正转\r\n");
	HAL_Delay(200);
	
	// 全部停止
	HAL_TIM_PWM_Stop(&htim4, TIM_CHANNEL_1);
	HAL_TIM_PWM_Stop(&htim3, TIM_CHANNEL_1);
	printf("全部停止\r\n");
	HAL_Delay(2000);

	// 两个电机同时反转0.5秒
	DIR1_H();  // 反向：DIR引脚置高
	DIR2_H();  // 反向：DIR引脚置高
	HAL_Delay(5);  // 等待DIR信号稳定
	__HAL_TIM_SET_COUNTER(&htim4, 0);  // 重置计数器
	__HAL_TIM_SET_COUNTER(&htim3, 0);  // 重置计数器
	HAL_TIM_PWM_Start(&htim4, TIM_CHANNEL_1);
	HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
	printf("双电机反转\r\n");
	HAL_Delay(200);
	
	// 全部停止
	HAL_TIM_PWM_Stop(&htim4, TIM_CHANNEL_1);
	HAL_TIM_PWM_Stop(&htim3, TIM_CHANNEL_1);
	printf("全部停止\r\n");
	HAL_Delay(2000);
}

void motor_dir_test(void)
{
	// 电机1
	//DIR1_L();	 // X 电机逆时针旋转
	//DIR1_H();	 // X 电机顺时针旋转
	//HAL_TIM_PWM_Start(&htim4, TIM_CHANNEL_1);
	//HAL_Delay(3000);

	//DIR2_L();	 // Y 电机逆时针旋转
	DIR2_H();	 // Y 电机顺时针旋转
	HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
	HAL_Delay(3000);
}

void Laser_test(void)
{
	HAL_GPIO_WritePin(Laser_GPIO_Port, Laser_Pin, GPIO_PIN_SET);
	HAL_Delay(1000);
	HAL_GPIO_WritePin(Laser_GPIO_Port, Laser_Pin, GPIO_PIN_RESET);
	HAL_Delay(1000);
}

/**
  * @brief  电机速度调节测试函数
  * @note   通过调节PWM占空比来控制电机速度
  *         TIM3/TIM4配置: Prescaler=71, Period=1999, 频率=50Hz
  *         占空比 = Pulse / Period * 100%
  * @retval None
  */
void Motor_Speed_Test(void)
{
	// 定义不同速度级别对应的Pulse值 (Period=1999)
	// 占空比范围: 10% ~ 90%
	uint32_t speed_levels[5] = {200, 500, 1000, 1500, 1800};  // 10%, 25%, 50%, 75%, 90%
	char* speed_names[5] = {"10% (低速)", "25% (较低速)", "50% (中速)", "75% (较高速)", "90% (高速)"};
	uint8_t i;
	
	printf("\r\n=== 电机速度调节测试 ===\r\n");
	
	// 设置电机方向为正转
	DIR1_L();
	DIR2_L();
	HAL_Delay(5);
	
	// 依次测试不同速度级别
	for(i = 0; i < 5; i++)
	{
		// 设置电机1的速度
		__HAL_TIM_SET_COMPARE(&htim4, TIM_CHANNEL_1, speed_levels[i]);
		// 设置电机2的速度
		__HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, speed_levels[i]);
		
		// 启动电机
		HAL_TIM_PWM_Start(&htim4, TIM_CHANNEL_1);
		HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
		
		printf("速度级别 %d: 占空比 %s\r\n", i+1, speed_names[i]);
		printf("  Pulse值: %lu\r\n", speed_levels[i]);
		
		// 运行2秒
		HAL_Delay(2000);
		
		// 停止电机
		HAL_TIM_PWM_Stop(&htim4, TIM_CHANNEL_1);
		HAL_TIM_PWM_Stop(&htim3, TIM_CHANNEL_1);
		
		printf("  电机停止\r\n");
		
		// 间隔1秒
		HAL_Delay(1000);
	}
	
	// 测试加速过程
	printf("\r\n=== 加速过程测试 ===\r\n");
	DIR1_L();
	DIR2_L();
	HAL_Delay(5);
	
	for(i = 0; i < 5; i++)
	{
		__HAL_TIM_SET_COMPARE(&htim4, TIM_CHANNEL_1, speed_levels[i]);
		__HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, speed_levels[i]);
		
		if(i == 0) {
			HAL_TIM_PWM_Start(&htim4, TIM_CHANNEL_1);
			HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
		}
		
		printf("加速到 %s\r\n", speed_names[i]);
		HAL_Delay(1000);
	}
	
	// 减速过程
	printf("\r\n=== 减速过程测试 ===\r\n");
	for(i = 4; i >= 0; i--)
	{
		__HAL_TIM_SET_COMPARE(&htim4, TIM_CHANNEL_1, speed_levels[i]);
		__HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, speed_levels[i]);
		
		printf("减速到 %s\r\n", speed_names[i]);
		HAL_Delay(1000);
	}
	
	// 停止电机
	HAL_TIM_PWM_Stop(&htim4, TIM_CHANNEL_1);
	HAL_TIM_PWM_Stop(&htim3, TIM_CHANNEL_1);
	printf("\r\n=== 速度测试完成 ===\r\n");
}

/**
  * @brief  设置电机速度
  * @param  motor: 电机编号 (1或2)
  * @param  duty_cycle: 占空比 (0-100)
  * @retval None
  */
void Set_Motor_Speed(uint8_t motor, uint8_t duty_cycle)
{
	// 限制占空比范围
	if(duty_cycle > 100) duty_cycle = 100;
	if(duty_cycle < 0) duty_cycle = 0;
	
	// 计算Pulse值 (Period=1999)
	uint32_t pulse = (duty_cycle * 1999) / 100;
	
	if(motor == 1)
	{
		__HAL_TIM_SET_COMPARE(&htim4, TIM_CHANNEL_1, pulse);
	}
	else if(motor == 2)
	{
		__HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, pulse);
	}
	
	printf("电机%d 速度设置为 %d%% (Pulse=%lu)\r\n", motor, duty_cycle, pulse);
}

/**
  * @brief  启动电机
  * @param  motor: 电机编号 (1或2)
  * @param  direction: 方向 (0=正向, 1=反向)
  * @retval None
  */
void Start_Motor(uint8_t motor, uint8_t direction)
{
	if(motor == 1)
	{
		if(direction == 0) DIR1_L();
		else DIR1_H();
		HAL_Delay(5);
		HAL_TIM_PWM_Start(&htim4, TIM_CHANNEL_1);
		printf("Motor %d started, direction: %s\r\n", motor, direction ? "reverse" : "forward");
	}
	else if(motor == 2)
	{
		if(direction == 0) DIR2_L();
		else DIR2_H();
		HAL_Delay(5);
		HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
		printf("Motor %d started, direction: %s\r\n", motor, direction ? "reverse" : "forward");
	}
}

/**
  * @brief  停止电机
  * @param  motor: 电机编号 (1或2，0表示全部)
  * @retval None
  */
void Stop_Motor(uint8_t motor)
{
	if(motor == 1 || motor == 0)
	{
		HAL_TIM_PWM_Stop(&htim4, TIM_CHANNEL_1);
	}
	if(motor == 2 || motor == 0)
	{
		HAL_TIM_PWM_Stop(&htim3, TIM_CHANNEL_1);
	}
	printf("电机%d 停止\r\n", motor ? motor : 0);
}