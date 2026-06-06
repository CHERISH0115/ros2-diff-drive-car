#ifndef __ODOMETRY_H
#define __ODOMETRY_H

typedef struct {
    float x;
    float y;
    float theta;
    float linear_vel;
    float angular_vel;
} odom_state_t;

void odom_init(odom_state_t *odom);
void odom_update(odom_state_t *odom, float left_dist, float right_dist, float dt);

#endif
