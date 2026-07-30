#include "ATD5984.h"
#include "struct_typedef.h"

void ATD5984_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	
	// 使能GPIOB时钟
	__HAL_RCC_GPIOB_CLK_ENABLE();
	// 使能GPIOA时钟
	__HAL_RCC_GPIOA_CLK_ENABLE();
	
	// 配置PB8, PB9为输出模式 (DIR1, EN1)
	GPIO_InitStruct.Pin = GPIO_PIN_8 | GPIO_PIN_9;
	GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
	
	// 配置PA1, PA2为输出模式 (EN2, DIR2)
	GPIO_InitStruct.Pin = GPIO_PIN_1 | GPIO_PIN_2;
	HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
	
	// 初始化使能脚和方向脚
	EN1_H();
	DIR1_H();
	EN2_H();
	DIR2_H();
}