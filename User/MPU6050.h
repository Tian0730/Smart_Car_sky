#ifndef __MPU6050_H
#define __MPU6050_H

#include "stm32f1xx_hal.h"

/* MPU6050地址定义 */
#define MPU6050_ADDR_AD0_LOW     0xD0    /* AD0=0时的I2C地址 */
#define MPU6050_ADDR_AD0_HIGH    0xD2    /* AD0=1时的I2C地址 */
#define MPU6050_ADDR             MPU6050_ADDR_AD0_LOW

/* MPU6050寄存器定义 */
#define MPU6050_REG_SMPLRT_DIV   0x19    /* 采样率分频器 */
#define MPU6050_REG_CONFIG       0x1A    /* 配置寄存器 */
#define MPU6050_REG_GYRO_CONFIG  0x1B    /* 陀螺仪配置 */
#define MPU6050_REG_ACCEL_CONFIG 0x1C    /* 加速度计配置 */
#define MPU6050_REG_ACCEL_XOUT_H 0x3B    /* 加速度计X轴高位 */
#define MPU6050_REG_GYRO_XOUT_H  0x43    /* 陀螺仪X轴高位 */
#define MPU6050_REG_GYRO_YOUT_H  0x45    /* 陀螺仪Y轴高位 */
#define MPU6050_REG_GYRO_ZOUT_H  0x47    /* 陀螺仪Z轴高位 */
#define MPU6050_REG_PWR_MGMT_1   0x6B    /* 电源管理1 */
#define MPU6050_REG_WHO_AM_I     0x75    /* 设备ID */

/* 陀螺仪量程选择 */
#define MPU6050_GYRO_FS_250DPS   0x00    /* ±250°/s */
#define MPU6050_GYRO_FS_500DPS   0x08    /* ±500°/s */
#define MPU6050_GYRO_FS_1000DPS  0x10    /* ±1000°/s */
#define MPU6050_GYRO_FS_2000DPS  0x18    /* ±2000°/s */

/* 陀螺仪数据结构体 */
typedef struct {
    int16_t ax;  /* 加速度计X轴 */
    int16_t ay;  /* 加速度计Y轴 */
    int16_t az;  /* 加速度计Z轴 */
    int16_t gx;  /* 陀螺仪X轴（俯仰）*/
    int16_t gy;  /* 陀螺仪Y轴 */
    int16_t gz;  /* 陀螺仪Z轴（左转）*/
    int16_t temp; /* 温度 */
} mpu6050_data_t;

/* 零偏校准结构体 */
typedef struct {
    int16_t gx_offset;  /* X轴零偏 */
    int16_t gy_offset;  /* Y轴零偏 */
    int16_t gz_offset;  /* Z轴零偏 */
    uint8_t calibrated; /* 校准标志 */
} mpu6050_calib_t;

/* 函数声明 */
uint8_t MPU6050_Init(void);
uint8_t MPU6050_Read_ID(void);
void MPU6050_Read_Data(mpu6050_data_t *data);
void MPU6050_Read_Gyro(int16_t *gx, int16_t *gy, int16_t *gz);
void MPU6050_Calibrate_Gyro(void);
void MPU6050_Get_Gyro_For_K230(int16_t *gz_out, int16_t *gx_out);

#endif /* __MPU6050_H */
