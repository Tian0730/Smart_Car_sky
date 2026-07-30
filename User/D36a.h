#ifndef __D36a_H
#define __D36a_H

#include "main.h"
#include "stm32f1xx_hal.h"
#include "struct_typedef.h"

#define DIR1_H()	HAL_GPIO_WritePin(DIR1_GPIO_Port, DIR1_Pin, GPIO_PIN_SET)
#define DIR1_L()	HAL_GPIO_WritePin(DIR1_GPIO_Port, DIR1_Pin, GPIO_PIN_RESET)
#define DIR2_H()	HAL_GPIO_WritePin(DIR2_GPIO_Port, DIR2_Pin, GPIO_PIN_SET)
#define DIR2_L()	HAL_GPIO_WritePin(DIR2_GPIO_Port, DIR2_Pin, GPIO_PIN_RESET)

void D36a_Init(void);
void STEP12_PWM_Init(uint32_t arr, uint32_t psc);

#endif