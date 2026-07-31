#ifndef __PD_CONTROL_H
#define __PD_CONTROL_H

#include "stm32f1xx_hal.h"

/* PD Control Parameters (default values, tunable via UART) */
#define PD_DEFAULT_KP           0.03f
#define PD_DEFAULT_KD           0.2f
#define PD_DEFAULT_MAX_OUT      12.0f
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

/* getters for debug */
float pd_control_get_ball_cm(void);
float pd_control_get_target_cm(void);
float pd_control_get_kp(void);
float pd_control_get_kd(void);
float pd_control_get_max_out(void);
float pd_control_get_steps_per_cm(void);

/* setters for debug */
void pd_control_set_kp(float val);
void pd_control_set_kd(float val);
void pd_control_set_max_out(float val);
void pd_control_set_steps_per_cm(float val);

#endif