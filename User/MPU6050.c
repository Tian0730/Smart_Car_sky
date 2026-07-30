#include "MPU6050.h"
#include "i2c_soft.h"

/* 陀螺仪死区阈值（默认0.5°/s，对应原始值约16）*/
#define GYRO_DEAD_ZONE_DPS  0.5f

/* 零偏校准数据 */
static mpu6050_calib_t gyro_calib = {0};

/**
  * @brief  写MPU6050寄存器
  */
static uint8_t MPU6050_Write_Reg(uint8_t reg, uint8_t data)
{
    I2C_Soft_Start();
    I2C_Soft_Send_Byte(MPU6050_ADDR);
    if(!I2C_Soft_Wait_Ack()) return 1;
    
    I2C_Soft_Send_Byte(reg);
    I2C_Soft_Wait_Ack();
    
    I2C_Soft_Send_Byte(data);
    I2C_Soft_Wait_Ack();
    
    I2C_Soft_Stop();
    return 0;
}

/**
  * @brief  读MPU6050寄存器
  */
static uint8_t MPU6050_Read_Reg(uint8_t reg)
{
    uint8_t data;
    
    I2C_Soft_Start();
    I2C_Soft_Send_Byte(MPU6050_ADDR);
    I2C_Soft_Wait_Ack();
    
    I2C_Soft_Send_Byte(reg);
    I2C_Soft_Wait_Ack();
    
    I2C_Soft_Start();
    I2C_Soft_Send_Byte(MPU6050_ADDR | 0x01);
    I2C_Soft_Wait_Ack();
    
    data = I2C_Soft_Read_Byte(0);
    I2C_Soft_Stop();
    
    return data;
}

/**
  * @brief  连续读取MPU6050寄存器
  */
static void MPU6050_Read_Buf(uint8_t reg, uint8_t *buf, uint8_t len)
{
    I2C_Soft_Start();
    I2C_Soft_Send_Byte(MPU6050_ADDR);
    I2C_Soft_Wait_Ack();
    
    I2C_Soft_Send_Byte(reg);
    I2C_Soft_Wait_Ack();
    
    I2C_Soft_Start();
    I2C_Soft_Send_Byte(MPU6050_ADDR | 0x01);
    I2C_Soft_Wait_Ack();
    
    while(len)
    {
        *buf = I2C_Soft_Read_Byte(len == 1 ? 0 : 1);
        buf++;
        len--;
    }
    
    I2C_Soft_Stop();
}

/**
  * @brief  MPU6050初始化
  * @retval 0: 成功, 其他: 失败
  */
uint8_t MPU6050_Init(void)
{
    uint8_t id;
    
    /* 初始化软件I2C */
    I2C_Soft_Init();
    
    /* 读取设备ID */
    id = MPU6050_Read_ID();
    if(id != 0x68)
        return 1;  /* 设备ID不正确 */
    
    /* 复位MPU6050 */
    MPU6050_Write_Reg(MPU6050_REG_PWR_MGMT_1, 0x80);
    HAL_Delay(100);
    
    /* 唤醒MPU6050，选择内部8MHz振荡器 */
    MPU6050_Write_Reg(MPU6050_REG_PWR_MGMT_1, 0x00);
    HAL_Delay(10);
    
    /* 设置采样率分频器 */
    MPU6050_Write_Reg(MPU6050_REG_SMPLRT_DIV, 0x07);
    HAL_Delay(10);
    
    /* 配置寄存器：DLPF带宽=44.8Hz */
    MPU6050_Write_Reg(MPU6050_REG_CONFIG, 0x03);
    HAL_Delay(10);
    
    /* 陀螺仪配置：量程±2000°/s */
    MPU6050_Write_Reg(MPU6050_REG_GYRO_CONFIG, MPU6050_GYRO_FS_2000DPS);
    HAL_Delay(10);

    /* 等待传感器稳定 */
    HAL_Delay(500);
    
    /* 进行陀螺仪零偏校准 */
    MPU6050_Calibrate_Gyro();
    
    return 0;
}

/**
  * @brief  读取MPU6050设备ID
  */
uint8_t MPU6050_Read_ID(void)
{
    return MPU6050_Read_Reg(MPU6050_REG_WHO_AM_I);
}

/**
  * @brief  读取MPU6050所有数据
  */
void MPU6050_Read_Data(mpu6050_data_t *data)
{
    uint8_t buf[14];
    
    MPU6050_Read_Buf(MPU6050_REG_ACCEL_XOUT_H, buf, 14);
    
    data->ax = (int16_t)((buf[0] << 8) | buf[1]);
    data->ay = (int16_t)((buf[2] << 8) | buf[3]);
    data->az = (int16_t)((buf[4] << 8) | buf[5]);
    data->temp = (int16_t)((buf[6] << 8) | buf[7]);
    data->gx = (int16_t)((buf[8] << 8) | buf[9]);
    data->gy = (int16_t)((buf[10] << 8) | buf[11]);
    data->gz = (int16_t)((buf[12] << 8) | buf[13]);
}

/**
  * @brief  仅读取陀螺仪数据（原始值）
  */
void MPU6050_Read_Gyro(int16_t *gx, int16_t *gy, int16_t *gz)
{
    uint8_t buf[6];
    
    MPU6050_Read_Buf(MPU6050_REG_GYRO_XOUT_H, buf, 6);
    
    *gx = (int16_t)((buf[0] << 8) | buf[1]);
    *gy = (int16_t)((buf[2] << 8) | buf[3]);
    *gz = (int16_t)((buf[4] << 8) | buf[5]);
}

/**
  * @brief  陀螺仪零偏校准
  * @note   校准时请保持传感器静止
  */
void MPU6050_Calibrate_Gyro(void)
{
    int32_t gx_sum = 0, gy_sum = 0, gz_sum = 0;
    int16_t gx, gy, gz;
    uint16_t i;
    const uint16_t sample_count = 500;  /* 采样次数 */
    
    /* 清零校准数据 */
    gyro_calib.gx_offset = 0;
    gyro_calib.gy_offset = 0;
    gyro_calib.gz_offset = 0;
    gyro_calib.calibrated = 0;
    
    /* 多次采样求平均 */
    for(i = 0; i < sample_count; i++)
    {
        MPU6050_Read_Gyro(&gx, &gy, &gz);
        gx_sum += gx;
        gy_sum += gy;
        gz_sum += gz;
        HAL_Delay(2);  /* 2ms间隔 */
    }
    
    /* 计算零偏（平均值）*/
    gyro_calib.gx_offset = (int16_t)(gx_sum / sample_count);
    gyro_calib.gy_offset = (int16_t)(gy_sum / sample_count);
    gyro_calib.gz_offset = (int16_t)(gz_sum / sample_count);
    gyro_calib.calibrated = 1;
}

/**
  * @brief  获取陀螺仪数据并进行处理（用于K230协议）
  * @note   处理步骤：
  *         1. 读取原始数据
  *         2. 有符号处理：值 >= 0x8000 就减去 0x10000（转负数）
  *         3. 死区判断：abs(gz/gx) < 死区阈值时置0（防抖）
  *         4. 转换单位为0.01dps
  * @param  gz_out: Z轴角速度输出（单位0.01dps）
  * @param  gx_out: X轴角速度输出（单位0.01dps）
  */
void MPU6050_Get_Gyro_For_K230(int16_t *gz_out, int16_t *gx_out)
{
    int16_t gx_raw, gy_raw, gz_raw;
    int16_t gx_calib, gz_calib;
    float gx_dps, gz_dps;
    
    /* 读取原始陀螺仪数据 */
    MPU6050_Read_Gyro(&gx_raw, &gy_raw, &gz_raw);
    
    /* 减去零偏（如果已校准）*/
    if(gyro_calib.calibrated)
    {
        gx_calib = gx_raw - gyro_calib.gx_offset;
        gz_calib = gz_raw - gyro_calib.gz_offset;
    }
    else
    {
        gx_calib = gx_raw;
        gz_calib = gz_raw;
    }

    /* ±2000°/s量程下，LSB = 2000 * 2 / 65536 ≈ 0.061°/s */
    /* 转换为°/s（使用校准后的数据）*/
    gx_dps = (float)gx_calib * 0.061f;
    gz_dps = (float)gz_calib * 0.061f;
    
    /* 死区判断：小于0.5°/s时置0（防抖）*/
    if (gx_dps < GYRO_DEAD_ZONE_DPS && gx_dps > -GYRO_DEAD_ZONE_DPS)
        gx_dps = 0.0f;
    
    if (gz_dps < GYRO_DEAD_ZONE_DPS && gz_dps > -GYRO_DEAD_ZONE_DPS)
        gz_dps = 0.0f;
    
    /* 转换为0.01dps单位 */
    *gx_out = (int16_t)(gx_dps * 100.0f);
    *gz_out = (int16_t)(gz_dps * 100.0f);
}