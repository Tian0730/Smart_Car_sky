#include "i2c_soft.h"

void I2C_Soft_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    __HAL_RCC_GPIOA_CLK_ENABLE();
    
    GPIO_InitStruct.Pin = I2C_SCL_PIN | I2C_SDA_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(I2C_GPIO_PORT, &GPIO_InitStruct);
    
    SCL_H();
    SDA_H();
}

void I2C_Soft_Start(void)
{
    SDA_H();
    SCL_H();
    HAL_Delay(1);
    SDA_L();
    HAL_Delay(1);
    SCL_L();
}

void I2C_Soft_Stop(void)
{
    SDA_L();
    SCL_H();
    HAL_Delay(1);
    SDA_H();
    HAL_Delay(1);
}

uint8_t I2C_Soft_Wait_Ack(void)
{
    uint8_t timeout = 0;
    SDA_H();
    HAL_Delay(1);
    SCL_H();
    HAL_Delay(1);
    
    while(SDA_READ() == 1)
    {
        timeout++;
        if(timeout > 250)
        {
            I2C_Soft_Stop();
            return 1;
        }
    }
    SCL_L();
    return 0;
}

void I2C_Soft_Ack(void)
{
    SDA_L();
    HAL_Delay(1);
    SCL_H();
    HAL_Delay(1);
    SCL_L();
    SDA_H();
}

void I2C_Soft_NAck(void)
{
    SDA_H();
    HAL_Delay(1);
    SCL_H();
    HAL_Delay(1);
    SCL_L();
}

void I2C_Soft_Send_Byte(uint8_t data)
{
    uint8_t i;
    for(i = 0; i < 8; i++)
    {
        SCL_L();
        HAL_Delay(1);
        if(data & 0x80)
            SDA_H();
        else
            SDA_L();
        data <<= 1;
        HAL_Delay(1);
        SCL_H();
        HAL_Delay(1);
    }
    SCL_L();
}

uint8_t I2C_Soft_Read_Byte(uint8_t ack)
{
    uint8_t i, data = 0;
    SDA_H();
    for(i = 0; i < 8; i++)
    {
        SCL_L();
        HAL_Delay(1);
        SCL_H();
        HAL_Delay(1);
        data <<= 1;
        if(SDA_READ() == 1)
            data |= 0x01;
    }
    SCL_L();
    if(ack)
        I2C_Soft_Ack();
    else
        I2C_Soft_NAck();
    return data;
}