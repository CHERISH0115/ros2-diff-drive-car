#include "motor.h"
#include "main.h"
#include "robot_params.h"

void motor_init(void)
{
    HAL_GPIO_WritePin(LEFT_DIR1_PORT, LEFT_DIR1_PIN, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LEFT_DIR2_PORT, LEFT_DIR2_PIN, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(RIGHT_DIR1_PORT, RIGHT_DIR1_PIN, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(RIGHT_DIR2_PORT, RIGHT_DIR2_PIN, GPIO_PIN_RESET);
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_3, 0);
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_4, 0);
}

void motor_set_speed(motor_id_t id, int16_t speed)
{
    if (speed > MOTOR_PWM_ARR) speed = MOTOR_PWM_ARR;
    if (speed < -MOTOR_PWM_ARR) speed = -MOTOR_PWM_ARR;

    GPIO_PinState dir1, dir2;
    uint16_t pwm;

    if (speed > 0) {
        dir1 = GPIO_PIN_SET;
        dir2 = GPIO_PIN_RESET;
        pwm = (uint16_t)speed;
    } else if (speed < 0) {
        dir1 = GPIO_PIN_RESET;
        dir2 = GPIO_PIN_SET;
        pwm = (uint16_t)(-speed);
    } else {
        dir1 = GPIO_PIN_RESET;
        dir2 = GPIO_PIN_RESET;
        pwm = 0;
    }

    if (id == MOTOR_LEFT) {
        HAL_GPIO_WritePin(LEFT_DIR1_PORT, LEFT_DIR1_PIN, dir1);
        HAL_GPIO_WritePin(LEFT_DIR2_PORT, LEFT_DIR2_PIN, dir2);
        __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_3, pwm);
    } else {
        HAL_GPIO_WritePin(RIGHT_DIR1_PORT, RIGHT_DIR1_PIN, dir1);
        HAL_GPIO_WritePin(RIGHT_DIR2_PORT, RIGHT_DIR2_PIN, dir2);
        __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_4, pwm);
    }
}

void motor_stop(void)
{
    motor_set_speed(MOTOR_LEFT, 0);
    motor_set_speed(MOTOR_RIGHT, 0);
}
