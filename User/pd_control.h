#ifndef __PD_CONTROL_H
#define __PD_CONTROL_H

#include "stm32f1xx_hal.h"

/* ============================================================
 *  Cascaded PID: Position Loop (outer) + Velocity Loop (inner)
 *
 *  target_pos ──→ [Pos PID] ──→ target_vel ──→ [Vel PID] ──→ motor
 *                 ↑                              ↑
 *              ball_pos (K230)               actual_vel (derived)
 * ============================================================ */

/* Position Loop (outer) - outputs target velocity (cm/s) */
#define PD_DEFAULT_KPP          0.03f
#define PD_DEFAULT_KIP          0.01f
#define PD_DEFAULT_KDP          0.2f
#define PD_DEFAULT_MAX_POS      5.0f
#define PD_DEFAULT_MAX_POS_I    20.0f

/* Velocity Loop (inner) - outputs motor command (cm/s) */
#define PD_DEFAULT_KPV          0.09f
#define PD_DEFAULT_KIV          0.03f
#define PD_DEFAULT_KDV          0.01f
#define PD_DEFAULT_MAX_VEL      20.0f
#define PD_DEFAULT_MAX_VEL_I    10.0f

#define PD_DEFAULT_STEPS_PER_CM 20.0f

/* K230 incoming data (text protocol: B:xxx T:xxx) */
typedef struct {
    float    ball_cm;      /* ball position in cm */
    float    target_cm;    /* target position in cm */
    uint8_t  ball_valid;   /* 1 = ball detected, 0 = lost */
    uint8_t  target_valid; /* 1 = target received */
    uint8_t  new_ball;     /* flag: new ball data available */
    uint8_t  new_target;   /* flag: new target data available */
} k230_data_t;

extern k230_data_t k230_data;

void pd_control_init(void);
void pd_control_update(void);
void pd_control_stop(void);
void pd_control_print_params(void);

/* Position loop getters/setters */
float pd_control_get_ball_cm(void);
float pd_control_get_target_cm(void);
float pd_control_get_kpp(void);
float pd_control_get_kip(void);
float pd_control_get_kdp(void);
float pd_control_get_max_pos(void);

void pd_control_set_kpp(float val);
void pd_control_set_kip(float val);
void pd_control_set_kdp(float val);
void pd_control_set_max_pos(float val);

/* Velocity loop getters/setters */
float pd_control_get_kpv(void);
float pd_control_get_kiv(void);
float pd_control_get_kdv(void);
float pd_control_get_max_vel(void);

void pd_control_set_kpv(float val);
void pd_control_set_kiv(float val);
void pd_control_set_kdv(float val);
void pd_control_set_max_vel(float val);

/* Common */
float pd_control_get_steps_per_cm(void);
void  pd_control_set_steps_per_cm(float val);

#endif