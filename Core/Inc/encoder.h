#ifndef __ENCODER_H
#define __ENCODER_H

#include <stdint.h>
#include "motor.h"

void encoder_init(void);
int32_t encoder_read_delta(motor_id_t id);

#endif
