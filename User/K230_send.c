/**
  ******************************************************************************
  * @file           : K230_send.c
  * @brief          : K230文本协议解析 + 步进电机驱动
  *                   协议: B:+3.25\\r\\n  (球位置 cm)
  *                         T:+5.00\\r\\n  (目标位置 cm)
  *                         B:err\\r\\n    (丢球)
  ******************************************************************************
  */

#include "K230_send.h"
#include "pd_control.h"
#include "usart.h"
#include "ATD5984.h"
#include "tim.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

uint8_t k230_rx_data = 0;

static char    line_buf[K230_LINE_BUF_SIZE];
static uint8_t line_idx = 0;

static void parse_line(const char *line)
{
    if (line[0] == 'B' && line[1] == ':') {
        if (strncmp(line, "B:err", 5) == 0) {
            k230_data.ball_valid = 0;
            k230_data.ball_cm    = 0.0f;
            k230_data.new_ball   = 1;
        } else {
            float val = strtof(line + 2, NULL);
            k230_data.ball_valid = 1;
            k230_data.ball_cm    = val;
            k230_data.new_ball   = 1;
        }
    } else if (line[0] == 'T' && line[1] == ':') {
        float val = strtof(line + 2, NULL);
        k230_data.target_valid = 1;
        k230_data.target_cm    = val;
        k230_data.new_target   = 1;
    }
}

void k230_process_byte(uint8_t byte)
{
    if (byte == '\r') {
        return;
    }

    if (byte == K230_LINE_TERM) {
        if (line_idx > 0 && line_idx < K230_LINE_BUF_SIZE) {
            line_buf[line_idx] = '\0';
            parse_line(line_buf);
        }
        line_idx = 0;
        return;
    }

    if (line_idx < K230_LINE_BUF_SIZE - 1) {
        line_buf[line_idx++] = (char)byte;
    } else {
        line_idx = 0;
    }
}

void k230_set_motor_speed(uint8_t motor, uint16_t speed)
{
    if (speed == 0) {
        if (motor == MOTOR_X) {
            HAL_TIM_PWM_Stop(&htim4, TIM_CHANNEL_1);
        } else {
            HAL_TIM_PWM_Stop(&htim3, TIM_CHANNEL_1);
        }
        return;
    }

    uint32_t freq = speed;
    if (freq < 1)       freq = 1;
    if (freq > 5000)    freq = 5000;

    uint32_t psc, arr;
    uint32_t period = 72000000UL / freq;

    if (period <= 65536) {
        psc = 0;
        arr = period - 1;
    } else {
        psc = (period + 65535) / 65536 - 1;
        if (psc > 65535) psc = 65535;
        arr = 72000000UL / ((psc + 1) * freq) - 1;
        if (arr > 65535) arr = 65535;
    }

    if (arr < 10) arr = 10;

    uint32_t pulse = (arr + 1) / 2;

    if (motor == MOTOR_X) {
        __HAL_TIM_SET_AUTORELOAD(&htim4, arr);
        __HAL_TIM_SET_PRESCALER(&htim4, psc);
        htim4.Instance->CCR1 = pulse;
        htim4.Instance->EGR  = TIM_EGR_UG;
        HAL_TIM_PWM_Start(&htim4, TIM_CHANNEL_1);
    } else {
        __HAL_TIM_SET_AUTORELOAD(&htim3, arr);
        __HAL_TIM_SET_PRESCALER(&htim3, psc);
        htim3.Instance->CCR1 = pulse;
        htim3.Instance->EGR  = TIM_EGR_UG;
        HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
    }
}

void k230_set_motor_direction(uint8_t motor, uint8_t direction)
{
    if (motor == MOTOR_X) {
        if (direction == MOTOR_DIR_FORWARD) {
            DIR1_H();
        } else {
            DIR1_L();
        }
    } else {
        if (direction == MOTOR_DIR_FORWARD) {
            DIR2_H();
        } else {
            DIR2_L();
        }
    }
}

void k230_init(void)
{
    line_idx = 0;

    k230_data.ball_cm     = 0.0f;
    k230_data.target_cm   = 0.0f;
    k230_data.ball_valid  = 0;
    k230_data.target_valid = 0;
    k230_data.new_ball    = 0;
    k230_data.new_target  = 0;

    HAL_TIM_PWM_Stop(&htim4, TIM_CHANNEL_1);
    HAL_TIM_PWM_Stop(&htim3, TIM_CHANNEL_1);
}