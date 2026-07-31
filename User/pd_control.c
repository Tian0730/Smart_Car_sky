#include "pd_control.h"
#include "K230_send.h"
#include "ATD5984.h"
#include "debug_uart.h"
#include "usart.h"
#include <stdio.h>
#include <stdlib.h>

/* ============================================================
 *  Cascaded PID: Position Loop (outer) + Velocity Loop (inner)
 *
 *  target_pos ──→ [Pos PID] ──→ target_vel ──→ [Vel PID] ──→ motor
 *                 ↑                              ↑
 *              ball_pos (K230)               actual_vel (derived)
 * ============================================================ */

/* Position loop parameters */
static float kpp         = PD_DEFAULT_KPP;
static float kip         = PD_DEFAULT_KIP;
static float kdp         = PD_DEFAULT_KDP;
static float max_pos     = PD_DEFAULT_MAX_POS;
static float max_pos_i   = PD_DEFAULT_MAX_POS_I;

/* Velocity loop parameters */
static float kpv         = PD_DEFAULT_KPV;
static float kiv         = PD_DEFAULT_KIV;
static float kdv         = PD_DEFAULT_KDV;
static float max_vel     = PD_DEFAULT_MAX_VEL;
static float max_vel_i   = PD_DEFAULT_MAX_VEL_I;

static float steps_per_cm = PD_DEFAULT_STEPS_PER_CM;

/* State */
static float    prev_cm       = 0.0f;
static float    integral_pos  = 0.0f;
static float    integral_vel  = 0.0f;
static float    filtered_vel  = 0.0f;
static uint32_t last_ball_t   = 0;
static uint8_t  ball_ever     = 0;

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
    kpp         = PD_DEFAULT_KPP;
    kip         = PD_DEFAULT_KIP;
    kdp         = PD_DEFAULT_KDP;
    max_pos     = PD_DEFAULT_MAX_POS;
    max_pos_i   = PD_DEFAULT_MAX_POS_I;

    kpv         = PD_DEFAULT_KPV;
    kiv         = PD_DEFAULT_KIV;
    kdv         = PD_DEFAULT_KDV;
    max_vel     = PD_DEFAULT_MAX_VEL;
    max_vel_i   = PD_DEFAULT_MAX_VEL_I;

    steps_per_cm = PD_DEFAULT_STEPS_PER_CM;

    prev_cm      = 0.0f;
    integral_pos = 0.0f;
    integral_vel = 0.0f;
    filtered_vel = 0.0f;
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

    if (dt <= 0.0f)  dt = 0.01f;
    if (dt > 0.5f)   dt = 0.05f;

    if (k230_data.ball_valid) {
        float ball_cm = k230_data.ball_cm;
        ball_ever = 1;

        float target = k230_data.target_valid ? k230_data.target_cm : 0.0f;

        /* 计算实际速度 (低通滤波) */
        float raw_vel = 0.0f;
        if (ball_ever && prev_cm != 0.0f) {
            raw_vel = (ball_cm - prev_cm) / dt;
        }
        filtered_vel = filtered_vel * 0.7f + raw_vel * 0.3f;

        /* ============================================
         *  Position Loop (outer): error_pos → target_vel
         * ============================================ */
        float error_pos = target - ball_cm;
        float p_pos = kpp * error_pos;
        float d_pos = kdp * filtered_vel;

        float target_vel = p_pos + kip * integral_pos - d_pos;
        float target_vel_clamped = clampf(target_vel, -max_pos, max_pos);

        /* 位置环抗饱和 */
        if (target_vel == target_vel_clamped) {
            integral_pos += error_pos * dt;
            integral_pos = clampf(integral_pos, -max_pos_i, max_pos_i);
        }

        /* ============================================
         *  Velocity Loop (inner): error_vel → motor_cmd
         * ============================================ */
        float error_vel = target_vel_clamped - filtered_vel;
        float p_vel = kpv * error_vel;
        float d_vel = kdv * raw_vel;

        float motor_cmd = p_vel + kiv * integral_vel - d_vel;
        float motor_cmd_clamped = clampf(motor_cmd, -max_vel, max_vel);

        /* 速度环抗饱和 */
        if (motor_cmd == motor_cmd_clamped) {
            integral_vel += error_vel * dt;
            integral_vel = clampf(integral_vel, -max_vel_i, max_vel_i);
        }

        int32_t speed = (int32_t)(motor_cmd_clamped * steps_per_cm);
        set_motor_speed_both(speed);

        prev_cm = ball_cm;

        /* VOFA+: ch1=target ch2=ball ch3=target_vel(cm/s) ch4=actual_vel(cm/s) */
        vofa_send(target, ball_cm, target_vel_clamped, filtered_vel);
    } else {
        /* ball lost */
        stop_motors();
        prev_cm      = 0.0f;
        integral_pos = 0.0f;
        integral_vel = 0.0f;
        filtered_vel = 0.0f;
        vofa_send(k230_data.target_valid ? k230_data.target_cm : 0.0f,
                  0.0f, 0.0f, 0.0f);
    }
}

void pd_control_stop(void)
{
    stop_motors();
    printf("PID: stopped\r\n");
    integral_pos = 0.0f;
    integral_vel = 0.0f;
    filtered_vel = 0.0f;
}

void pd_control_print_params(void)
{
    printf("POS: KPP=%.2f KIP=%.2f KDP=%.2f MAXP=%.1f\r\n",
           kpp, kip, kdp, max_pos);
    printf("VEL: KPV=%.2f KIV=%.2f KDV=%.2f MAXV=%.1f\r\n",
           kpv, kiv, kdv, max_vel);
    printf("STEPS=%.1f\r\n", steps_per_cm);
}

/* ===== Position loop getters ===== */
float pd_control_get_ball_cm(void)      { return k230_data.ball_cm; }
float pd_control_get_target_cm(void)    { return k230_data.target_cm; }
float pd_control_get_kpp(void)          { return kpp; }
float pd_control_get_kip(void)          { return kip; }
float pd_control_get_kdp(void)          { return kdp; }
float pd_control_get_max_pos(void)      { return max_pos; }

/* ===== Position loop setters ===== */
void pd_control_set_kpp(float val)      { kpp = val; }
void pd_control_set_kip(float val)      { kip = val; integral_pos = 0.0f; }
void pd_control_set_kdp(float val)      { kdp = val; }
void pd_control_set_max_pos(float val)  { max_pos = val; }

/* ===== Velocity loop getters ===== */
float pd_control_get_kpv(void)          { return kpv; }
float pd_control_get_kiv(void)          { return kiv; }
float pd_control_get_kdv(void)          { return kdv; }
float pd_control_get_max_vel(void)      { return max_vel; }

/* ===== Velocity loop setters ===== */
void pd_control_set_kpv(float val)      { kpv = val; }
void pd_control_set_kiv(float val)      { kiv = val; integral_vel = 0.0f; }
void pd_control_set_kdv(float val)      { kdv = val; }
void pd_control_set_max_vel(float val)  { max_vel = val; }

/* ===== Common ===== */
float pd_control_get_steps_per_cm(void)      { return steps_per_cm; }
void  pd_control_set_steps_per_cm(float val) { steps_per_cm = val; }