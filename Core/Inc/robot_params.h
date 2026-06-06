#ifndef __ROBOT_PARAMS_H
#define __ROBOT_PARAMS_H

#define WHEEL_RADIUS        0.033f   /* 轮子半径 (m), 根据实际修改 */
#define WHEEL_BASE          0.200f   /* 轮距 (m), 根据实际修改 */
#define ENCODER_CPR         11       /* 编码器每转脉冲数 */
#define GEAR_RATIO          30       /* 减速比 */
#define TICKS_PER_REV       (ENCODER_CPR * GEAR_RATIO * 4)  /* 4倍频 = 1320 */
#define METERS_PER_TICK     (2.0f * 3.14159265f * WHEEL_RADIUS / (float)TICKS_PER_REV)

#define PID_KP              2.0f
#define PID_KI              5.0f
#define PID_KD              0.01f
#define PID_OUTPUT_MAX      999      /* 对应 TIM2 ARR */
#define PID_INTEGRAL_MAX    500.0f

#define CONTROL_FREQ_HZ     50
#define CONTROL_PERIOD_S     (1.0f / CONTROL_FREQ_HZ)

#define CMD_VEL_TIMEOUT_MS  500

#define MOTOR_PWM_ARR       999

#endif
