# ROS2小车导航系统快速启动指南

## 📁 文件结构

```
~/ros2_ws/
├── src/
│   └── my_robot/
│       ├── launch/
│       │   ├── robot_bringup.launch.py      # 机器人启动
│       │   ├── slam.launch.py               # SLAM建图
│       │   └── navigation.launch.py         # 导航启动
│       ├── config/
│       │   ├── nav2_params.yaml            # Nav2参数
│       │   └── slam_params.yaml            # SLAM参数
│       ├── maps/
│       │   ├── my_map.pgm                  # 地图文件
│       │   └── my_map.yaml                 # 地图配置
│       └── urdf/
│           └── robot.urdf                  # 机器人描述
```

---

## 🚀 快速启动命令

### 1. 基础通信测试

```bash
# 终端1：启动micro-ROS agent
ros2 run micro_ros_agent micro_ros_agent serial --dev /dev/ttyUSB0 -b 115200

# 终端2：查看话题
ros2 topic list

# 终端3：测试速度控制
ros2 topic pub /cmd_vel geometry_msgs/msg/Twist "{linear: {x: 0.2}, angular: {z: 0.0}}" --once
```

---

### 2. 激光雷达测试

**RPLidar A1/A2**：
```bash
# 安装驱动
sudo apt install ros-humble-rplidar-ros

# 设置权限
sudo chmod 666 /dev/ttyUSB1

# 启动雷达
ros2 launch rplidar_ros rplidar_a1_launch.py

# 可视化
rviz2
# 在Rviz中：Add → LaserScan → Topic: /scan
```

**YDLIDAR X2/X4**：
```bash
# 安装驱动
sudo apt install ros-humble-ydlidar-ros2-driver

# 启动雷达
ros2 launch ydlidar_ros2_driver ydlidar_launch.py
```

---

### 3. SLAM建图

**方案A：slam_toolbox（推荐）**

```bash
# 安装
sudo apt install ros-humble-slam-toolbox

# 启动完整建图系统（一键启动）
# 终端1：
ros2 run micro_ros_agent micro_ros_agent serial --dev /dev/ttyUSB0 -b 115200

# 终端2：
ros2 launch rplidar_ros rplidar_a1_launch.py

# 终端3：
ros2 launch slam_toolbox online_async_launch.py

# 终端4：
rviz2 -d $(ros2 pkg prefix slam_toolbox)/share/slam_toolbox/rviz/slam_toolbox_default.rviz

# 控制小车建图（终端5）：
ros2 run teleop_twist_keyboard teleop_twist_keyboard

# 保存地图
mkdir -p ~/maps
ros2 run nav2_map_server map_saver_cli -f ~/maps/my_map
```

**方案B：cartographer**

```bash
# 安装
sudo apt install ros-humble-cartographer ros-humble-cartographer-ros

# 启动
ros2 launch cartographer_ros cartographer.launch.py
```

---

### 4. 导航系统

```bash
# 安装Nav2
sudo apt install ros-humble-navigation2 ros-humble-nav2-bringup

# 启动导航（需要先有地图）
# 终端1：micro-ROS agent
ros2 run micro_ros_agent micro_ros_agent serial --dev /dev/ttyUSB0 -b 115200

# 终端2：激光雷达
ros2 launch rplidar_ros rplidar_a1_launch.py

# 终端3：地图服务器
ros2 run nav2_map_server map_server --ros-args -p yaml_filename:=~/maps/my_map.yaml

# 终端4：定位
ros2 run nav2_amcl amcl --ros-args -p use_sim_time:=false

# 终端5：Nav2
ros2 launch nav2_bringup navigation_launch.py use_sim_time:=false

# 终端6：Rviz
rviz2 -d $(ros2 pkg prefix nav2_bringup)/share/nav2_bringup/rviz/nav2_default_view.rviz
```

---

## 🛠️ 创建启动脚本

### 脚本1：机器人基础启动 `robot_bringup.sh`

```bash
#!/bin/bash

echo "启动机器人基础系统..."

# 启动micro-ROS agent
gnome-terminal -- bash -c "ros2 run micro_ros_agent micro_ros_agent serial --dev /dev/ttyUSB0 -b 115200; exec bash"

sleep 2

# 启动激光雷达
gnome-terminal -- bash -c "ros2 launch rplidar_ros rplidar_a1_launch.py; exec bash"

echo "机器人基础系统启动完成！"
echo "请检查："
echo "  1. micro-ROS连接状态"
echo "  2. 激光雷达是否旋转"
echo "  3. 运行 'ros2 topic list' 查看话题"
```

### 脚本2：SLAM建图 `start_slam.sh`

```bash
#!/bin/bash

echo "启动SLAM建图系统..."

# 启动SLAM
gnome-terminal -- bash -c "ros2 launch slam_toolbox online_async_launch.py; exec bash"

sleep 3

# 启动Rviz
gnome-terminal -- bash -c "rviz2 -d \$(ros2 pkg prefix slam_toolbox)/share/slam_toolbox/rviz/slam_toolbox_default.rviz; exec bash"

sleep 2

# 启动键盘控制
gnome-terminal -- bash -c "ros2 run teleop_twist_keyboard teleop_twist_keyboard; exec bash"

echo "SLAM系统启动完成！"
echo "使用键盘控制小车建图："
echo "  i - 前进"
echo "  , - 后退"
echo "  j - 左转"
echo "  l - 右转"
echo "  k - 停止"
echo ""
echo "建图完成后，保存地图："
echo "  ros2 run nav2_map_server map_saver_cli -f ~/maps/my_map"
```

### 脚本3：导航系统 `start_navigation.sh`

```bash
#!/bin/bash

if [ ! -f ~/maps/my_map.yaml ]; then
    echo "错误：未找到地图文件！"
    echo "请先运行SLAM建图并保存地图"
    exit 1
fi

echo "启动导航系统..."

# 启动地图服务器
gnome-terminal -- bash -c "ros2 run nav2_map_server map_server --ros-args -p yaml_filename:=~/maps/my_map.yaml; exec bash"

sleep 2

# 启动定位
gnome-terminal -- bash -c "ros2 run nav2_amcl amcl --ros-args -p use_sim_time:=false; exec bash"

sleep 2

# 启动Nav2
gnome-terminal -- bash -c "ros2 launch nav2_bringup navigation_launch.py use_sim_time:=false; exec bash"

sleep 3

# 启动Rviz
gnome-terminal -- bash -c "rviz2 -d \$(ros2 pkg prefix nav2_bringup)/share/nav2_bringup/rviz/nav2_default_view.rviz; exec bash"

echo "导航系统启动完成！"
echo "在Rviz中："
echo "  1. 使用 '2D Pose Estimate' 设置初始位置"
echo "  2. 使用 '2D Goal Pose' 设置目标点"
```

### 脚本4：一键启动全部 `start_all.sh`

```bash
#!/bin/bash

echo "==================================="
echo "  ROS2小车导航系统一键启动"
echo "==================================="

# 检查设备
if [ ! -e /dev/ttyUSB0 ]; then
    echo "错误：未找到 /dev/ttyUSB0 (STM32)"
    exit 1
fi

if [ ! -e /dev/ttyUSB1 ]; then
    echo "错误：未找到 /dev/ttyUSB1 (激光雷达)"
    exit 1
fi

# 设置权限
sudo chmod 666 /dev/ttyUSB0
sudo chmod 666 /dev/ttyUSB1

# 启动基础系统
./robot_bringup.sh

sleep 5

# 询问启动模式
echo ""
echo "请选择启动模式："
echo "  1) SLAM建图"
echo "  2) 导航模式"
read -p "请输入选项 (1/2): " choice

case $choice in
    1)
        ./start_slam.sh
        ;;
    2)
        ./start_navigation.sh
        ;;
    *)
        echo "无效选项"
        exit 1
        ;;
esac
```

---

## 📝 配置文件示例

### nav2_params.yaml（简化版）

```yaml
amcl:
  ros__parameters:
    use_sim_time: False
    alpha1: 0.2
    alpha2: 0.2
    alpha3: 0.2
    alpha4: 0.2
    alpha5: 0.2
    base_frame_id: "base_footprint"
    beam_skip_distance: 0.5
    beam_skip_error_threshold: 0.9
    beam_skip_threshold: 0.3
    do_beamskip: false
    global_frame_id: "map"
    lambda_short: 0.1
    laser_likelihood_max_dist: 2.0
    laser_max_range: 100.0
    laser_min_range: -1.0
    laser_model_type: "likelihood_field"
    max_beams: 60
    max_particles: 2000
    min_particles: 500
    odom_frame_id: "odom"
    pf_err: 0.05
    pf_z: 0.99
    recovery_alpha_fast: 0.0
    recovery_alpha_slow: 0.0
    resample_interval: 1
    robot_model_type: "differential"
    save_pose_rate: 0.5
    sigma_hit: 0.2
    tf_broadcast: true
    transform_tolerance: 1.0
    update_min_a: 0.2
    update_min_d: 0.25
    z_hit: 0.5
    z_max: 0.05
    z_rand: 0.5
    z_short: 0.05

controller_server:
  ros__parameters:
    use_sim_time: False
    controller_frequency: 20.0
    min_x_velocity_threshold: 0.001
    min_y_velocity_threshold: 0.5
    min_theta_velocity_threshold: 0.001
    progress_checker_plugin: "progress_checker"
    goal_checker_plugins: ["general_goal_checker"]
    controller_plugins: ["FollowPath"]

    progress_checker:
      plugin: "nav2_controller::SimpleProgressChecker"
      required_movement_radius: 0.5
      movement_time_allowance: 10.0
    
    general_goal_checker:
      stateful: True
      plugin: "nav2_controller::SimpleGoalChecker"
      xy_goal_tolerance: 0.25
      yaw_goal_tolerance: 0.25
    
    FollowPath:
      plugin: "dwb_core::DWBLocalPlanner"
      debug_trajectory_details: True
      min_vel_x: 0.0
      min_vel_y: 0.0
      max_vel_x: 0.5
      max_vel_y: 0.0
      max_vel_theta: 1.0
      min_speed_xy: 0.0
      max_speed_xy: 0.5
      min_speed_theta: 0.0
      acc_lim_x: 2.5
      acc_lim_y: 0.0
      acc_lim_theta: 3.2
      decel_lim_x: -2.5
      decel_lim_y: 0.0
      decel_lim_theta: -3.2
      vx_samples: 20
      vy_samples: 5
      vtheta_samples: 20
      sim_time: 1.7
      linear_granularity: 0.05
      angular_granularity: 0.025
      transform_tolerance: 0.2
      xy_goal_tolerance: 0.25
      trans_stopped_velocity: 0.25
      short_circuit_trajectory_evaluation: True
      stateful: True
      critics: ["RotateToGoal", "Oscillation", "BaseObstacle", "GoalAlign", "PathAlign", "PathDist", "GoalDist"]
      BaseObstacle.scale: 0.02
      PathAlign.scale: 32.0
      PathAlign.forward_point_distance: 0.1
      GoalAlign.scale: 24.0
      GoalAlign.forward_point_distance: 0.1
      PathDist.scale: 32.0
      GoalDist.scale: 24.0
      RotateToGoal.scale: 32.0
      RotateToGoal.slowing_factor: 5.0
      RotateToGoal.lookahead_time: -1.0

local_costmap:
  local_costmap:
    ros__parameters:
      update_frequency: 5.0
      publish_frequency: 2.0
      global_frame: odom
      robot_base_frame: base_link
      use_sim_time: False
      rolling_window: true
      width: 3
      height: 3
      resolution: 0.05
      robot_radius: 0.22
      plugins: ["voxel_layer", "inflation_layer"]
      inflation_layer:
        plugin: "nav2_costmap_2d::InflationLayer"
        cost_scaling_factor: 3.0
        inflation_radius: 0.55
      voxel_layer:
        plugin: "nav2_costmap_2d::VoxelLayer"
        enabled: True
        publish_voxel_map: True
        origin_z: 0.0
        z_resolution: 0.05
        z_voxels: 16
        max_obstacle_height: 2.0
        mark_threshold: 0
        observation_sources: scan
        scan:
          topic: /scan
          max_obstacle_height: 2.0
          clearing: True
          marking: True
          data_type: "LaserScan"
          raytrace_max_range: 3.0
          raytrace_min_range: 0.0
          obstacle_max_range: 2.5
          obstacle_min_range: 0.0
      static_layer:
        map_subscribe_transient_local: True
      always_send_full_costmap: True

global_costmap:
  global_costmap:
    ros__parameters:
      update_frequency: 1.0
      publish_frequency: 1.0
      global_frame: map
      robot_base_frame: base_link
      use_sim_time: False
      robot_radius: 0.22
      resolution: 0.05
      track_unknown_space: true
      plugins: ["static_layer", "obstacle_layer", "inflation_layer"]
      obstacle_layer:
        plugin: "nav2_costmap_2d::ObstacleLayer"
        enabled: True
        observation_sources: scan
        scan:
          topic: /scan
          max_obstacle_height: 2.0
          clearing: True
          marking: True
          data_type: "LaserScan"
          raytrace_max_range: 3.0
          raytrace_min_range: 0.0
          obstacle_max_range: 2.5
          obstacle_min_range: 0.0
      static_layer:
        plugin: "nav2_costmap_2d::StaticLayer"
        map_subscribe_transient_local: True
      inflation_layer:
        plugin: "nav2_costmap_2d::InflationLayer"
        cost_scaling_factor: 3.0
        inflation_radius: 0.55
      always_send_full_costmap: True
```

---

## 🔍 常用调试命令

```bash
# 查看所有话题
ros2 topic list

# 查看话题频率
ros2 topic hz /scan
ros2 topic hz /odom

# 查看话题内容
ros2 topic echo /scan
ros2 topic echo /odom

# 查看TF树
ros2 run tf2_tools view_frames
evince frames.pdf

# 查看节点
ros2 node list

# 查看节点信息
ros2 node info /slam_toolbox

# 发送导航目标
ros2 action send_goal /navigate_to_pose nav2_msgs/action/NavigateToPose "{pose: {header: {frame_id: 'map'}, pose: {position: {x: 1.0, y: 2.0, z: 0.0}, orientation: {w: 1.0}}}}"

# 键盘控制
ros2 run teleop_twist_keyboard teleop_twist_keyboard
```

---

## 📚 参考资料

- [Nav2官方文档](https://navigation.ros.org/)
- [slam_toolbox文档](https://github.com/SteveMacenski/slam_toolbox)
- [RPLidar ROS2驱动](https://github.com/Slamtec/rplidar_ros)
- [ROS2教程](https://docs.ros.org/en/humble/Tutorials.html)
