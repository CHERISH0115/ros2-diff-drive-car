#ifndef __PID_H
#define __PID_H

typedef struct {
    float kp, ki, kd;
    float integral;
    float prev_error;
    float output_max;
    float integral_max;
} pid_t;

void pid_init(pid_t *pid, float kp, float ki, float kd, float output_max, float integral_max);
float pid_compute(pid_t *pid, float setpoint, float measurement, float dt);
void pid_reset(pid_t *pid);

#endif
