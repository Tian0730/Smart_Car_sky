#include "pd_control.h"
#include "K230_send.h"
#include "ATD5984.h"
#include "debug_uart.h"
#include "usart.h"
#include <stdio.h>
#include <stdlib.h>

/* PD parameters (runtime tunable) */
static float kp           = PD_DEFAULT_KP;
static float kd           = PD_DEFAULT_KD;
static float max_output   = PD_DEFAULT_MAX_OUT;
static float steps_per_cm = PD_DEFAULT_STEPS_PER_CM;

/* PD state */
static float    prev_cm      = 0.0f;
static uint32_t last_ball_t  = 0;
static uint8_t  ball_ever    = 0;

/* Incoming data from K230 (written by UART parser) */
k230_data_t k230_data = {0.0f, 0.0f, 0, 0, 0, 0};

static float clampf(float val, float min, float max)
{
    if (val < min) return min;
    if (val > max) return max;
    return val;
}

static void set_motor_speed_both(int32_t speed)
{
    uint8_t  dir;
    uint16_t abs_speed;

    if (speed >= 0) {
        dir = MOTOR_DIR_REVERSE;
        abs_speed = (uint16_t)speed;
    } else {
        dir = MOTOR_DIR_FORWARD;
        abs_speed = (uint16_t)(-speed);
    }

    k230_set_motor_direction(MOTOR_X, dir);
    k230_set_motor_direction(MOTOR_Y, dir);
    k230_set_motor_speed(MOTOR_X, abs_speed);
    k230_set_motor_speed(MOTOR_Y, abs_speed);
}

static void stop_motors(void)
{
    k230_set_motor_speed(MOTOR_X, 0);
    k230_set_motor_speed(MOTOR_Y, 0);
}

void pd_control_init(void)
{
    kp           = PD_DEFAULT_KP;
    kd           = PD_DEFAULT_KD;
    max_output   = PD_DEFAULT_MAX_OUT;
    steps_per_cm = PD_DEFAULT_STEPS_PER_CM;

    prev_cm      = 0.0f;
    last_ball_t  = 0;
    ball_ever    = 0;
}

void pd_control_update(void)
{
    if (!k230_data.new_ball) {
        return;
    }
    k230_data.new_ball = 0;

    uint32_t now = HAL_GetTick();
    float dt = (float)(now - last_ball_t) / 1000.0f;
    last_ball_t = now;

    if (dt <= 0.0f) dt = 0.01f;
    if (dt > 0.5f) dt = 0.05f;

    if (k230_data.ball_valid) {
        float ball_cm = k230_data.ball_cm;
        ball_ever = 1;

        /* use latest target, default 0 if never received */
        float target = k230_data.target_valid ? k230_data.target_cm : 0.0f;

        /* PD Control */
        float error = target - ball_cm;
        float vel = 0.0f;
        if (ball_ever && prev_cm != 0.0f) {
            vel = (ball_cm - prev_cm) / dt;
        }

        float target_cm_s = kp * error - kd * vel;
        float target_cm_s_clamped = clampf(target_cm_s, -max_output, max_output);

        int32_t speed = (int32_t)(target_cm_s_clamped * steps_per_cm);
        set_motor_speed_both(speed);

        prev_cm = ball_cm;

        /* VOFA+ FireWater: ch1=target ch2=ball ch3=pd_out ch4=speed */
        vofa_send(target, ball_cm, target_cm_s_clamped, (float)speed);
    } else {
        /* ball lost */
        stop_motors();
        prev_cm = 0.0f;
        vofa_send(k230_data.target_valid ? k230_data.target_cm : 0.0f, 0.0f, 0.0f, 0.0f);
    }
}

void pd_control_stop(void)
{
    stop_motors();
    printf("PD: stopped\r\n");
}

void pd_control_print_params(void)
{
    printf("PD: KP=%.2f KD=%.2f MAX=%.1f STEPS=%.1f\r\n",
           kp, kd, max_output, steps_per_cm);
}

float pd_control_get_ball_cm(void)  { return k230_data.ball_cm; }
float pd_control_get_target_cm(void){ return k230_data.target_cm; }
float pd_control_get_kp(void)       { return kp; }
float pd_control_get_kd(void)       { return kd; }
float pd_control_get_max_out(void)  { return max_output; }
float pd_control_get_steps_per_cm(void) { return steps_per_cm; }

void pd_control_set_kp(float val)            { kp = val; }
void pd_control_set_kd(float val)            { kd = val; }
void pd_control_set_max_out(float val)       { max_output = val; }
void pd_control_set_steps_per_cm(float val)  { steps_per_cm = val; }