/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : K230_send.c
  * @brief          : 处理K230电机指令接收与步进电机驱动
  *                   协议格式：7字节，0xBB协议
  *                   字节0: 0xBB (帧头)
  *                   字节1: addr_ (电机地址: 1=X轴, 2=Y轴)
  *                   字节2: dir_  (方向: 0=正向, 1=反向)
  *                   字节3: vel_H (速度高字节)
  *                   字节4: vel_L (速度低字节)
  *                   字节5: 0x00  (保留)
  *                   字节6: checksum (字节0~5累加和，取低8位)
  ******************************************************************************
  */
/* USER CODE END Header */

#include "K230_send.h"
#include "usart.h"
#include "ATD5984.h"
#include "tim.h"

/* 接收缓冲区（外部可见）*/
uint8_t k230_rx_data = 0;

/* 内部接收缓冲区 */
static uint8_t k230_rx_buffer[K230_FRAME_SIZE];
static uint8_t k230_rx_index = 0;
static uint8_t k230_rx_state = K230_STATE_IDLE;

/* 当前电机状态 */
static motor_cmd_t motor_x_cmd = {0};
static motor_cmd_t motor_y_cmd = {0};

/**
  * @brief  计算校验和
  * @param  data: 数据指针
  * @param  len: 数据长度
  * @retval 校验和 (低8位)
  */
static uint8_t k230_calculate_checksum(uint8_t *data, uint8_t len)
{
    uint8_t checksum = 0;
    for (uint8_t i = 0; i < len; i++)
    {
        checksum += data[i];
    }
    return checksum;
}

/**
  * @brief  解析K230电机指令
  * @param  frame: 接收到的帧数据
  * @retval 解析结果
  */
static k230_result_t k230_parse_motor_cmd(uint8_t *frame)
{
    /* 检查帧头 */
    if (frame[0] != K230_FRAME_HEADER)
    {
        return K230_ERROR_INVALID_HEADER;
    }

    /* 检查校验和 */
    uint8_t calculated_checksum = k230_calculate_checksum(frame, 6);
    if (calculated_checksum != frame[6])
    {
        return K230_ERROR_CHECKSUM;
    }

    /* 提取指令参数 */
    uint8_t addr = frame[1];
    uint8_t dir = frame[2];
    uint16_t vel = ((uint16_t)frame[3] << 8) | frame[4];

    /* 验证参数范围 */
    if (addr != MOTOR_X_ADDR && addr != MOTOR_Y_ADDR)
    {
        return K230_ERROR_INVALID_ADDR;
    }

    if (dir > 1)
    {
        return K230_ERROR_INVALID_DIR;
    }

    /* 更新电机指令 */
    if (addr == MOTOR_X_ADDR)
    {
        motor_x_cmd.direction = dir;
        motor_x_cmd.speed = vel;
        motor_x_cmd.valid = 1;
    }
    else
    {
        motor_y_cmd.direction = dir;
        motor_y_cmd.speed = vel;
        motor_y_cmd.valid = 1;
    }

    return K230_OK;
}

/**
  * @brief  设置电机速度
  * @param  motor: 电机选择 (MOTOR_X 或 MOTOR_Y)
  * @param  speed: 速度值 (0-65535)
  * @retval None
  */
void k230_set_motor_speed(uint8_t motor, uint16_t speed)
{
    /* 速度为0时停止电机 */
    if (speed == 0)
    {
        if (motor == MOTOR_X)
        {
            HAL_TIM_PWM_Stop(&htim4, TIM_CHANNEL_1);
        }
        else
        {
            HAL_TIM_PWM_Stop(&htim3, TIM_CHANNEL_1);
        }
        return;
    }

    /* 根据速度计算PWM频率 */
    /* 速度值转换为定时器周期: speed越大，频率越高，电机速度越快 */
    /* 基础频率500Hz，速度范围0-65535对应频率500Hz-5kHz */
    uint32_t psc = 71;  /* 预分频器，72MHz / (71+1) = 1MHz */
    
    /* 使用浮点计算提高精度，避免整数除法精度损失 */
    float base_freq = 500.0f;      /* 基础频率500Hz（步进电机常用起始频率） */
    float max_freq = 5000.0f;      /* 最大频率5kHz */
    float freq = base_freq + ((float)speed / 65535.0f) * (max_freq - base_freq);
    
    /* 计算自动重装载值 */
    uint32_t arr = (uint32_t)(1000000.0f / freq) - 1;
    
    /* 边界检查，确保arr在有效范围内 */
    if (arr > 65535) arr = 65535;  /* 16位定时器最大ARR值 */
    if (arr < 19) arr = 19;        /* 对应最高频率约50kHz的安全上限 */

    if (motor == MOTOR_X)
    {
        /* 配置TIM4_CH1 PWM */
        __HAL_TIM_SET_AUTORELOAD(&htim4, arr);
        __HAL_TIM_SET_PRESCALER(&htim4, psc);
        HAL_TIM_PWM_Start(&htim4, TIM_CHANNEL_1);
    }
    else
    {
        /* 配置TIM3_CH1 PWM */
        __HAL_TIM_SET_AUTORELOAD(&htim3, arr);
        __HAL_TIM_SET_PRESCALER(&htim3, psc);
        HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
    }
}

/**
  * @brief  设置电机方向
  * @param  motor: 电机选择 (MOTOR_X 或 MOTOR_Y)
  * @param  direction: 方向 (0=正向, 1=反向)
  * @retval None
  */
void k230_set_motor_direction(uint8_t motor, uint8_t direction)
{
    if (motor == MOTOR_X)
    {
        if (direction == MOTOR_DIR_FORWARD)
        {
            DIR1_H();
        }
        else
        {
            DIR1_L();
        }
    }
    else
    {
        if (direction == MOTOR_DIR_FORWARD)
        {
            DIR2_H();
        }
        else
        {
            DIR2_L();
        }
    }
}

/**
  * @brief  执行电机指令
  * @param  cmd: 电机指令结构
  * @param  motor: 电机选择 (MOTOR_X 或 MOTOR_Y)
  * @retval None
  */
static void k230_execute_motor_cmd(motor_cmd_t *cmd, uint8_t motor)
{
    if (cmd->valid)
    {
        /* 设置方向 */
        k230_set_motor_direction(motor, cmd->direction);
        
        /* 设置速度 */
        k230_set_motor_speed(motor, cmd->speed);
        
        /* 标记指令已执行 */
        cmd->valid = 0;
    }
}

/**
  * @brief  处理接收到的字节
  * @param  byte: 接收到的字节
  * @retval 处理结果
  */
k230_result_t k230_process_byte(uint8_t byte)
{
    switch (k230_rx_state)
    {
        case K230_STATE_IDLE:
            if (byte == K230_FRAME_HEADER)
            {
                k230_rx_buffer[0] = byte;
                k230_rx_index = 1;
                k230_rx_state = K230_STATE_RECEIVING;
            }
            break;

        case K230_STATE_RECEIVING:
            k230_rx_buffer[k230_rx_index++] = byte;
            if (k230_rx_index >= K230_FRAME_SIZE)
            {
                /* 帧接收完成，解析指令 */
                k230_result_t result = k230_parse_motor_cmd(k230_rx_buffer);
                
                /* 重置状态 */
                k230_rx_state = K230_STATE_IDLE;
                k230_rx_index = 0;
                
                return result;
            }
            break;

        default:
            k230_rx_state = K230_STATE_IDLE;
            k230_rx_index = 0;
            break;
    }
    
    return K230_OK;
}

/**
  * @brief  K230指令处理主函数
  * @retval None
  */
void k230_handle_motor_cmd(void)
{
    /* 执行X轴电机指令 */
    k230_execute_motor_cmd(&motor_x_cmd, MOTOR_X);
    
    /* 执行Y轴电机指令 */
    k230_execute_motor_cmd(&motor_y_cmd, MOTOR_Y);
}

/**
  * @brief  发送陀螺仪数据到K230
  * @param  gz: Z轴角速度 (单位: 0.01dps)
  * @param  gx: X轴角速度 (单位: 0.01dps)
  * @retval 发送结果
  */
k230_result_t k230_send_gyro_data(int16_t gz, int16_t gx)
{
    uint8_t frame[GYRO_FRAME_SIZE];
    
    /* 构建陀螺仪数据帧 (0xAA协议) */
    frame[0] = GYRO_FRAME_HEADER;           /* 帧头 */
    frame[1] = GYRO_DATA_TYPE;              /* 数据类型标识 */
    frame[2] = (uint8_t)((gz >> 8) & 0xFF); /* Z轴角速度高字节 */
    frame[3] = (uint8_t)(gz & 0xFF);        /* Z轴角速度低字节 */
    frame[4] = (uint8_t)((gx >> 8) & 0xFF); /* X轴角速度高字节 */
    frame[5] = (uint8_t)(gx & 0xFF);        /* X轴角速度低字节 */
    frame[6] = k230_calculate_checksum(frame, 6); /* 校验和 */
    
    /* 通过USART1发送数据 */
    HAL_StatusTypeDef status = HAL_UART_Transmit(&huart1, frame, GYRO_FRAME_SIZE, HAL_MAX_DELAY);
    
    if (status == HAL_OK)
    {
        return K230_OK;
    }
    else
    {
        return K230_ERROR_TX;
    }
}

/**
  * @brief  K230通信初始化
  * @retval None
  */
void k230_init(void)
{
    /* 初始化接收状态 */
    k230_rx_state = K230_STATE_IDLE;
    k230_rx_index = 0;
    
    /* 初始化电机指令 */
    motor_x_cmd.direction = MOTOR_DIR_FORWARD;
    motor_x_cmd.speed = 0;
    motor_x_cmd.valid = 0;
    
    motor_y_cmd.direction = MOTOR_DIR_FORWARD;
    motor_y_cmd.speed = 0;
    motor_y_cmd.valid = 0;
    
    /* 确保电机初始状态为停止 */
    HAL_TIM_PWM_Stop(&htim4, TIM_CHANNEL_1);
    HAL_TIM_PWM_Stop(&htim3, TIM_CHANNEL_1);
}