#include "odometry.h"
#include "robot_params.h"
#include <math.h>

void odom_init(odom_state_t *odom)
{
    odom->x = 0.0f;
    odom->y = 0.0f;
    odom->theta = 0.0f;
    odom->linear_vel = 0.0f;
    odom->angular_vel = 0.0f;
}

void odom_update(odom_state_t *odom, float left_dist, float right_dist, float dt)
{
    float d_center = (left_dist + right_dist) / 2.0f;
    float d_theta = (right_dist - left_dist) / WHEEL_BASE;

    float mid_theta = odom->theta + d_theta / 2.0f;
    odom->x += d_center * cosf(mid_theta);
    odom->y += d_center * sinf(mid_theta);
    odom->theta += d_theta;

    /* Normalize theta to [-pi, pi] */
    while (odom->theta > 3.14159265f) odom->theta -= 2.0f * 3.14159265f;
    while (odom->theta < -3.14159265f) odom->theta += 2.0f * 3.14159265f;

    if (dt > 0.0f) {
        odom->linear_vel = d_center / dt;
        odom->angular_vel = d_theta / dt;
    }
}
