#!/bin/bash
# start_robot.sh - 一键启动差速小车全部节点
# 用法: bash ~/stm32_project/start_robot.sh

set -e

source /opt/ros/humble/setup.bash
source ~/ros2_ws/install/setup.bash
source ~/micro_ros_ws/install/setup.bash

echo "=== 启动 micro-ROS Agent (串口) ==="
ros2 run micro_ros_agent micro_ros_agent serial --dev /dev/ttyAMA0 -b 115200 &
sleep 2

echo "=== 启动 RPLidar A1 ==="
chmod 666 /dev/ttyUSB0 2>/dev/null || true
ros2 launch rplidar_ros rplidar_a1_launch.py serial_port:=/dev/ttyUSB0 serial_baudrate:=256000 &
sleep 2

echo "=== 发布 TF: base_link -> laser ==="
ros2 run tf2_ros static_transform_publisher 0 0 0.1 0 0 0 base_link laser &

echo "=== 发布 TF: base_link -> imu_link ==="
ros2 run tf2_ros static_transform_publisher 0 0 0.05 0 0 0 base_link imu_link &

echo "=== 启动 MPU6050 IMU ==="
ros2 run mpu6050 mpu6050_node &

echo "=== 启动 odom -> TF 广播 ==="
python3 ~/ros2_ws/odom_to_tf.py &

echo "=== 启动 SLAM Toolbox ==="
ros2 launch slam_toolbox online_async_launch.py params_file:=~/my_mapper_params.yaml &

echo ""
echo "所有节点已启动。按 Ctrl+C 停止。"
echo "测试命令:"
echo "  ros2 topic list"
echo "  ros2 topic echo /odom"
echo "  ros2 run teleop_twist_keyboard teleop_twist_keyboard"

wait
