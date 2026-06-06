#ifndef __MOTOR_H
#define __MOTOR_H

#include <stdint.h>

typedef enum {
    MOTOR_LEFT = 0,
    MOTOR_RIGHT
} motor_id_t;

void motor_init(void);
void motor_set_speed(motor_id_t id, int16_t speed); /* -999 to +999 */
void motor_stop(void);

#endif
