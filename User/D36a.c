#include "D36a.h"
#include "struct_typedef.h"

void D36a_Init(void)
{
	// DIR1和DIR2引脚已在MX_GPIO_Init()中初始化
	// 此处只需设置初始状态
	DIR1_L();
	DIR2_L();
}