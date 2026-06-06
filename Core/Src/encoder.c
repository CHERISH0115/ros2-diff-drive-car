#include "encoder.h"
#include "main.h"

static int32_t last_count[2] = {0, 0};

void encoder_init(void)
{
    __HAL_TIM_SET_COUNTER(&htim4, 0);
    __HAL_TIM_SET_COUNTER(&htim1, 0);
    last_count[MOTOR_LEFT] = 0;
    last_count[MOTOR_RIGHT] = 0;
}

int32_t encoder_read_delta(motor_id_t id)
{
    int32_t current;

    if (id == MOTOR_LEFT) {
        current = (int16_t)__HAL_TIM_GET_COUNTER(&htim4);
    } else {
        current = (int16_t)__HAL_TIM_GET_COUNTER(&htim1);
    }

    int32_t delta = current - last_count[id];
    last_count[id] = current;

    return delta;
}
