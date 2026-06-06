/*
 * micro-ROS Application
 *
 * This file contains the micro-ROS node implementation.
 * It will only compile when libmicroros.a is available.
 * For now, a stub version is provided that can be replaced
 * once the micro-ROS static library is built.
 */

#include "main.h"
#include "odometry.h"
#include "robot_params.h"
#include "gps.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include <math.h>

/* Defined in main.c */
typedef struct {
    float linear_x;
    float angular_z;
    uint32_t stamp_ms;
} cmd_vel_t;

extern SemaphoreHandle_t *get_cmd_vel_mutex(void);
extern SemaphoreHandle_t *get_odom_mutex(void);
extern cmd_vel_t *get_cmd_vel(void);
extern odom_state_t *get_odom_state(void);

#ifdef MICRO_ROS_ENABLED

#include <rcl/rcl.h>
#include <rcl/error_handling.h>
#include <rclc/rclc.h>
#include <rclc/executor.h>
#include <rmw_microxrcedds_c/config.h>
#include <rmw_microros/rmw_microros.h>
#include <nav_msgs/msg/odometry.h>
#include <geometry_msgs/msg/twist.h>
#include <sensor_msgs/msg/nav_sat_fix.h>
#include "microros_transport.h"

static rcl_publisher_t odom_pub;
static rcl_publisher_t gps_pub;
static rcl_subscription_t cmd_vel_sub;
static nav_msgs__msg__Odometry odom_msg;
static geometry_msgs__msg__Twist cmd_vel_msg;
static sensor_msgs__msg__NavSatFix gps_msg;

static void cmd_vel_callback(const void *msgin)
{
    const geometry_msgs__msg__Twist *msg = (const geometry_msgs__msg__Twist *)msgin;
    SemaphoreHandle_t *mutex = get_cmd_vel_mutex();
    cmd_vel_t *cv = get_cmd_vel();

    if (xSemaphoreTake(*mutex, pdMS_TO_TICKS(5)) == pdTRUE) {
        cv->linear_x = (float)msg->linear.x;
        cv->angular_z = (float)msg->angular.z;
        cv->stamp_ms = HAL_GetTick();
        xSemaphoreGive(*mutex);
    }
}

static void odom_timer_callback(rcl_timer_t *timer, int64_t last_call_time)
{
    (void)last_call_time;
    SemaphoreHandle_t *mutex = get_odom_mutex();
    odom_state_t *odom = get_odom_state();
    odom_state_t local;

    if (xSemaphoreTake(*mutex, pdMS_TO_TICKS(5)) == pdTRUE) {
        local = *odom;
        xSemaphoreGive(*mutex);
    } else {
        return;
    }

    odom_msg.header.frame_id.data = "odom";
    odom_msg.header.frame_id.size = 4;
    odom_msg.header.frame_id.capacity = 5;
    odom_msg.child_frame_id.data = "base_link";
    odom_msg.child_frame_id.size = 9;
    odom_msg.child_frame_id.capacity = 10;

    int64_t now_ns = rmw_uros_epoch_nanos();
    odom_msg.header.stamp.sec = (int32_t)(now_ns / 1000000000LL);
    odom_msg.header.stamp.nanosec = (uint32_t)(now_ns % 1000000000LL);

    odom_msg.pose.pose.position.x = (double)local.x;
    odom_msg.pose.pose.position.y = (double)local.y;
    odom_msg.pose.pose.position.z = 0.0;

    odom_msg.pose.pose.orientation.x = 0.0;
    odom_msg.pose.pose.orientation.y = 0.0;
    odom_msg.pose.pose.orientation.z = sin((double)local.theta / 2.0);
    odom_msg.pose.pose.orientation.w = cos((double)local.theta / 2.0);

    odom_msg.twist.twist.linear.x = (double)local.linear_vel;
    odom_msg.twist.twist.angular.z = (double)local.angular_vel;

    rcl_ret_t ret = rcl_publish(&odom_pub, &odom_msg, NULL);
    (void)ret;
    (void)timer;
}

static void gps_timer_callback(rcl_timer_t *timer, int64_t last_call_time)
{
    (void)last_call_time;
    (void)timer;

    gps_data_t *gps = gps_get_data();
    if (!gps_is_valid()) {
        return;
    }

    gps_msg.header.frame_id.data = "gps";
    gps_msg.header.frame_id.size = 3;
    gps_msg.header.frame_id.capacity = 4;

    int64_t now_ns = rmw_uros_epoch_nanos();
    gps_msg.header.stamp.sec = (int32_t)(now_ns / 1000000000LL);
    gps_msg.header.stamp.nanosec = (uint32_t)(now_ns % 1000000000LL);

    gps_msg.latitude = (double)gps->latitude;
    gps_msg.longitude = (double)gps->longitude;
    gps_msg.altitude = (double)gps->altitude;

    gps_msg.status.status = gps->fix_valid ? 0 : -1;
    gps_msg.status.service = 1;

    rcl_ret_t ret = rcl_publish(&gps_pub, &gps_msg, NULL);
    (void)ret;
}

void microros_task(void *arg)
{
    (void)arg;

    rmw_uros_set_custom_transport(
        true,
        NULL,
        serial_transport_open,
        serial_transport_close,
        serial_transport_write,
        serial_transport_read
    );

    rcl_allocator_t allocator = rcl_get_default_allocator();
    rclc_support_t support;

    while (rmw_uros_ping_agent(1000, 1) != RCL_RET_OK) {
        HAL_GPIO_TogglePin(LED_PORT, LED_PIN);
        vTaskDelay(pdMS_TO_TICKS(500));
    }

    rmw_uros_sync_session(1000);

    rclc_support_init(&support, 0, NULL, &allocator);

    rcl_node_t node;
    rclc_node_init_default(&node, "stm32_base_controller", "", &support);

    rclc_publisher_init_default(
        &odom_pub, &node,
        ROSIDL_GET_MSG_TYPE_SUPPORT(nav_msgs, msg, Odometry),
        "odom"
    );

    rclc_publisher_init_default(
        &gps_pub, &node,
        ROSIDL_GET_MSG_TYPE_SUPPORT(sensor_msgs, msg, NavSatFix),
        "gps/fix"
    );

    rclc_subscription_init_default(
        &cmd_vel_sub, &node,
        ROSIDL_GET_MSG_TYPE_SUPPORT(geometry_msgs, msg, Twist),
        "cmd_vel"
    );

    rcl_timer_t timer;
    rclc_timer_init_default(
        &timer, &support,
        RCL_MS_TO_NS(1000 / CONTROL_FREQ_HZ),
        odom_timer_callback
    );

    rcl_timer_t gps_timer;
    rclc_timer_init_default(
        &gps_timer, &support,
        RCL_MS_TO_NS(1000),
        gps_timer_callback
    );

    rclc_executor_t executor;
    rclc_executor_init(&executor, &support.context, 3, &allocator);
    rclc_executor_add_subscription(&executor, &cmd_vel_sub, &cmd_vel_msg, &cmd_vel_callback, ON_NEW_DATA);
    rclc_executor_add_timer(&executor, &timer);
    rclc_executor_add_timer(&executor, &gps_timer);

    while (1) {
        rclc_executor_spin_some(&executor, RCL_MS_TO_NS(10));
        vTaskDelay(1);
    }
}

#else /* MICRO_ROS_ENABLED not defined — stub */

void microros_task(void *arg)
{
    (void)arg;
    while (1) {
        HAL_GPIO_TogglePin(LED_PORT, LED_PIN);
        vTaskDelay(pdMS_TO_TICKS(200));
    }
}

#endif
