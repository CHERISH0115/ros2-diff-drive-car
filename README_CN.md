# ROS2 差速驱动机器人项目文档

## 1. 项目概述

本项目是一个基于 ROS2 Humble 的差速驱动移动机器人平台。上位机为 Raspberry Pi（Ubuntu 22.04, aarch64），负责激光雷达建图、IMU 数据处理和导航决策；下位机为 STM32F103RCT6 微控制器，负责电机控制、编码器读取和里程计计算。两者通过 micro-ROS + UART 串口通信，实现完整的 ROS2 话题发布/订阅。

### 系统架构

```
┌──────────────────────────────────────────────────────────────────┐
│                    Raspberry Pi (上位机)                         │
│                                                                  │
│  ┌────────────┐  ┌──────────┐  ┌──────────┐  ┌──────────────┐  │
│  │ rplidar_ros│  │ mpu6050  │  │slam_tool-│  │ micro-ROS    │  │
│  │  /scan     │  │ /imu/data│  │box (SLAM)│  │   Agent      │  │
│  └─────┬──────┘  └────┬─────┘  └────┬─────┘  └──────┬───────┘  │
│        │              │             │                │           │
│   /dev/ttyUSB0     I2C-1      /scan + /odom     /dev/ttyAMA0   │
└────────┼──────────────┼─────────────┼────────────────┼──────────┘
         │              │             │                │
    RPLidar A1      MPU6050           │           UART 115200
                                      │                │
┌─────────────────────────────────────┼────────────────┼──────────┐
│                 STM32F103RCT6 (下位机)               │          │
│                                                      │          │
│  ┌──────────┐  ┌──────────┐  ┌───────────┐  ┌───────┴───────┐  │
│  │  电机    │  │  编码器  │  │   PID     │  │  micro-ROS    │  │
│  │ TIM2 PWM │  │TIM1/TIM4 │  │  50Hz    │  │   Client      │  │
│  └──────────┘  └──────────┘  └───────────┘  │ pub: /odom    │  │
│                                              │ sub: /cmd_vel │  │
│                                              └───────────────┘  │
└─────────────────────────────────────────────────────────────────┘
```

### ROS2 话题与 TF 树

```
话题:
  /scan          sensor_msgs/LaserScan       RPLidar A1 → slam_toolbox
  /imu/data      sensor_msgs/Imu             MPU6050 → imu_tools
  /odom          nav_msgs/Odometry           STM32 → odom_to_tf / slam_toolbox
  /cmd_vel       geometry_msgs/Twist         teleop / nav2 → STM32
  /fix           sensor_msgs/NavSatFix       GPS → fix2point
  /gps_point     geometry_msgs/PointStamped  fix2point →

TF 树:
  map → odom → base_link → laser
                          → imu_link
```

---

## 2. 硬件清单

| 组件 | 型号 | 接口 |
|---|---|---|
| 上位机 | Raspberry Pi (Ubuntu 22.04 aarch64) | — |
| 下位机 | STM32F103RCT6 (Cortex-M3, 72MHz, 256KB Flash, 48KB RAM) | UART |
| 激光雷达 | RPLidar A1M8 | USB (/dev/ttyUSB0, 256000 baud) |
| IMU | MPU6050 | I2C (/dev/i2c-1, 0x68) |
| 电机驱动 | L298N / TB6612 | GPIO + PWM |
| 电机 | 直流减速电机 x2 (减速比 1:30) | — |
| 编码器 | 霍尔编码器 x2 (11 CPR) | TIM encoder mode |

---

## 3. 上位机 (Raspberry Pi)

### 3.1 软件环境

- OS: Ubuntu 22.04 (Linux 5.15, aarch64)
- ROS2: Humble Hawksbill
- 构建工具: colcon

### 3.2 ROS2 工作空间

| 工作空间 | 路径 | 说明 |
|---|---|---|
| 主工作空间 | `/home/ubuntu/ros2_ws` | 传感器驱动和工具 |
| micro-ROS Agent | `/home/ubuntu/micro_ros_ws` | DDS-XRCE 代理 |
| micro-ROS 构建 | `/home/ubuntu/microros_ws` | micro-ROS 编译环境 |

### 3.3 ROS2 功能包

| 包名 | 路径 | 功能 |
|---|---|---|
| rplidar_ros | `ros2_ws/src/rplidar_ros` | RPLidar A1 驱动，发布 /scan |
| mpu6050 | `ros2_ws/src/mpu6050` | MPU6050 I2C 驱动，发布 /imu/data (10Hz) |
| imu_tools | `ros2_ws/src/imu_tools` | IMU 互补滤波器 |
| micro_ros_setup | `ros2_ws/src/micro_ros_setup` | micro-ROS 构建工具 |

### 3.4 辅助脚本

| 文件 | 功能 |
|---|---|
| `odom_to_tf.py` | 订阅 /odom，广播 TF: odom → base_link |
| `fix2point.py` | 订阅 /fix (GPS)，发布 /gps_point |
| `start_lidar.sh` | 单独启动雷达 + RViz |
| `start_robot.sh` | 一键启动全部节点（见下文） |

### 3.5 SLAM 配置

使用 slam_toolbox Online Async 模式，配置文件 `my_mapper_params.yaml`：

| 参数 | 值 |
|---|---|
| 地图分辨率 | 0.05 m/pixel |
| 最大雷达距离 | 12.0 m |
| 地图更新间隔 | 1.0 s |
| 最小移动距离 | 0.2 m |
| 回环检测 | 开启 |
| 求解器 | Ceres (SPARSE_NORMAL_CHOLESKY) |

### 3.6 一键启动

```bash
bash ~/stm32_project/start_robot.sh
```

启动顺序：
1. micro-ROS Agent (串口 /dev/ttyAMA0, 115200 baud)
2. RPLidar A1 (/dev/ttyUSB0, 256000 baud)
3. 静态 TF: base_link → laser (z=0.1m)
4. 静态 TF: base_link → imu_link (z=0.05m)
5. MPU6050 IMU 节点
6. odom → TF 广播器
7. SLAM Toolbox

---

## 4. 下位机 (STM32F103RCT6)

项目路径：`/home/ubuntu/stm32_project/`

### 4.1 功能概述

STM32 作为机器人底盘控制器，负责：

- **订阅 /cmd_vel**：接收上位机的速度指令 (linear.x, angular.z)
- **发布 /odom**：根据编码器计算里程计并上报
- **PID 闭环控制**：50Hz 频率对左右轮独立调速
- **安全保护**：500ms 无指令自动停车

### 4.2 引脚分配

```
STM32F103RCT6 引脚分配
─────────────────────────────────────
PA0  ── TIM2_CH1 ── 左电机 PWM
PA1  ── TIM2_CH2 ── 右电机 PWM
PA2  ── USART2_TX → Pi GPIO15 (RXD)
PA3  ── USART2_RX ← Pi GPIO14 (TXD)
PA4  ── GPIO ────── 左电机 DIR1
PA5  ── GPIO ────── 左电机 DIR2
PA6  ── GPIO ────── 右电机 DIR1
PA7  ── GPIO ────── 右电机 DIR2
PA8  ── TIM1_CH1 ── 右编码器 A
PA9  ── TIM1_CH2 ── 右编码器 B
PB6  ── TIM4_CH1 ── 左编码器 A
PB7  ── TIM4_CH2 ── 左编码器 B
PC13 ── GPIO ────── 板载 LED (状态指示)
─────────────────────────────────────
```

### 4.3 定时器分配

| 定时器 | 功能 | 时钟源 | 配置 |
|---|---|---|---|
| TIM2 | 电机 PWM | APB1 (72MHz*) | PSC=71, ARR=999 → 1kHz PWM |
| TIM1 | 右编码器 | APB2 (72MHz) | Encoder Mode 3, ARR=65535, 滤波=6 |
| TIM4 | 左编码器 | APB1 (72MHz*) | Encoder Mode 3, ARR=65535, 滤波=6 |

> *APB1 预分频=2 (36MHz)，但定时器时钟自动 x2 = 72MHz

### 4.4 系统时钟

```
HSE (8MHz) → PLL (x9) → SYSCLK (72MHz)
                        ├── AHB  = 72MHz
                        ├── APB2 = 72MHz
                        └── APB1 = 36MHz (定时器 x2 = 72MHz)
Flash 等待周期 = 2
```

### 4.5 FreeRTOS 任务设计

| 任务 | 优先级 | 栈 (words) | 频率 | 功能 |
|---|---|---|---|---|
| microros_task | 5 (最高) | 4096 (16KB) | 连续 | micro-ROS executor, /cmd_vel 回调, /odom 发布 |
| control_task | 4 | 512 (2KB) | 50Hz | 编码器→逆运动学→PID→PWM→里程计 |
| status_task | 1 (最低) | 256 (1KB) | 2Hz | LED 闪烁, cmd_vel 超时停车 |

FreeRTOS 堆大小：20KB (heap_4)

任务间共享数据通过两个 Mutex 保护：
- `cmd_vel_mutex`：保护速度指令 {linear_x, angular_z, stamp_ms}
- `odom_mutex`：保护里程计 {x, y, theta, linear_vel, angular_vel}

### 4.6 控制算法

**PID 速度控制 (50Hz)**

```
初始参数: Kp=2.0, Ki=5.0, Kd=0.01
输出范围: [-999, +999]
积分限幅: [-500, +500]
```

每个控制周期 (20ms)：
1. 读取左右编码器增量 (int16 带溢出处理)
2. 计算轮速 (m/s) = delta_ticks × METERS_PER_TICK / dt
3. 差速逆运动学分解目标速度：
   - 左轮 = linear_x - angular_z × WHEEL_BASE / 2
   - 右轮 = linear_x + angular_z × WHEEL_BASE / 2
4. PID 计算输出 PWM
5. 更新里程计

**差速里程计 (中点积分法)**

```
d_center = (left_dist + right_dist) / 2
d_theta  = (right_dist - left_dist) / WHEEL_BASE
mid_theta = theta + d_theta / 2

x     += d_center × cos(mid_theta)
y     += d_center × sin(mid_theta)
theta += d_theta
```

### 4.7 micro-ROS 通信

| 项目 | 配置 |
|---|---|
| 传输方式 | UART 自定义传输 (USART2, 115200 baud) |
| 节点名 | stm32_base_controller |
| 发布话题 | /odom (nav_msgs/Odometry, 50Hz) |
| 订阅话题 | /cmd_vel (geometry_msgs/Twist) |
| RX 缓冲区 | 2048 字节环形缓冲区 (中断驱动) |
| TX 方式 | HAL 阻塞发送 (100ms 超时) |
| 时间同步 | rmw_uros_sync_session() |

发布的 Odometry 消息：
- header.frame_id = "odom"
- child_frame_id = "base_link"
- 位姿：x, y + 四元数 (仅 yaw)
- 速度：linear.x + angular.z (body frame)

### 4.8 项目文件结构

```
stm32_project/
├── Makefile                          # 交叉编译配置
├── STM32F103RCTx_FLASH.ld           # 链接脚本 (256KB Flash, 48KB RAM)
├── startup_stm32f103xc.s            # 启动文件 + 中断向量表
├── start_robot.sh                   # Pi 端一键启动脚本
│
├── Core/
│   ├── Inc/
│   │   ├── main.h                   # 引脚定义, HAL 句柄
│   │   ├── robot_params.h           # 物理参数 + PID 参数
│   │   ├── motor.h                  # 电机控制接口
│   │   ├── encoder.h                # 编码器读取接口
│   │   ├── pid.h                    # PID 控制器
│   │   ├── odometry.h               # 里程计状态
│   │   ├── microros_transport.h     # UART 传输层接口
│   │   ├── stm32f1xx_hal_conf.h     # HAL 模块使能配置
│   │   ├── stm32f1xx_it.h           # 中断声明
│   │   └── FreeRTOSConfig.h         # FreeRTOS 配置
│   └── Src/
│       ├── main.c                   # 时钟/外设初始化, 任务创建
│       ├── motor.c                  # PWM + 方向控制
│       ├── encoder.c                # 编码器 delta 读取
│       ├── pid.c                    # PID 计算 (带积分抗饱和)
│       ├── odometry.c               # 差速运动学中点积分
│       ├── microros_transport.c     # UART 中断环形缓冲区
│       ├── microros_app.c           # micro-ROS 节点逻辑
│       ├── stm32f1xx_it.c           # 中断处理 (USART2 等)
│       ├── stm32f1xx_hal_msp.c      # HAL 底层初始化
│       └── system_stm32f1xx.c       # CMSIS 系统初始化
│
├── Drivers/
│   ├── CMSIS/                       # ARM CMSIS + STM32F1 设备头文件
│   └── STM32F1xx_HAL_Driver/        # ST HAL 库 (61 .c + 67 .h)
│
└── Middlewares/Third_Party/FreeRTOS/ # FreeRTOS 内核 + Cortex-M3 移植
```

### 4.9 编译与烧录

```bash
# 安装工具链
sudo apt install gcc-arm-none-eabi libnewlib-arm-none-eabi

# 编译
cd ~/stm32_project
make

# 烧录 (需要 ST-Link)
make flash
```

编译产物：

| 文件 | 大小 | 说明 |
|---|---|---|
| build/stm32_robot_base.elf | 480 KB | 含调试信息 |
| build/stm32_robot_base.bin | 23 KB | 纯二进制 (烧录用) |
| build/stm32_robot_base.hex | 63 KB | Intel HEX 格式 |

当前内存占用 (不含 micro-ROS 库)：

```
   text    data     bss     dec     hex
  22664      28   24972   47664    ba30
```

- Flash: 22.7KB / 256KB (8.9%)
- RAM: 25.0KB / 48KB (52.1%)，主要是 FreeRTOS 20KB 堆

### 4.10 需调整的参数

使用前需根据实际硬件修改 `Core/Inc/robot_params.h`：

| 参数 | 默认值 | 说明 |
|---|---|---|
| WHEEL_RADIUS | 0.033 m | 测量轮子半径 |
| WHEEL_BASE | 0.200 m | 测量两轮中心距 |
| ENCODER_CPR | 11 | 编码器每转脉冲数 (查看电机规格) |
| GEAR_RATIO | 30 | 减速比 (查看电机规格) |
| PID_KP / KI / KD | 2.0 / 5.0 / 0.01 | 需实际调参 |

---

## 5. 接线指南

### 5.1 STM32 ↔ Raspberry Pi (UART)

```
Pi GPIO14 (TXD, Pin 8)  ───→ STM32 PA3 (USART2_RX)
Pi GPIO15 (RXD, Pin 10) ←─── STM32 PA2 (USART2_TX)
Pi GND     (Pin 6)      ───── STM32 GND
```

两者均为 3.3V 逻辑电平，可直连。

> Pi 端需释放串口：
> ```bash
> sudo systemctl disable serial-getty@ttyAMA0.service
> sudo systemctl stop serial-getty@ttyAMA0.service
> ```
> 并从 `/boot/firmware/cmdline.txt` 中移除 `console=serial0` 或 `console=ttyAMA0`。

### 5.2 电机驱动 (L298N)

```
STM32 PA0 (PWM)  ──→ L298N ENA (左电机使能)
STM32 PA4 (DIR1) ──→ L298N IN1
STM32 PA5 (DIR2) ──→ L298N IN2
STM32 PA1 (PWM)  ──→ L298N ENB (右电机使能)
STM32 PA6 (DIR1) ──→ L298N IN3
STM32 PA7 (DIR2) ──→ L298N IN4
```

### 5.3 编码器

```
左编码器 A ──→ STM32 PB6 (TIM4_CH1)
左编码器 B ──→ STM32 PB7 (TIM4_CH2)
右编码器 A ──→ STM32 PA8 (TIM1_CH1)
右编码器 B ──→ STM32 PA9 (TIM1_CH2)
编码器 VCC ──→ 3.3V 或 5V (取决于编码器型号)
编码器 GND ──→ GND
```

---

## 6. 使用流程

### 6.1 首次部署

1. 修改 `robot_params.h` 中的物理参数
2. 编译固件：`make`
3. 通过 ST-Link 烧录：`make flash`
4. 按照接线指南连接硬件
5. 释放 Pi 串口 (见 5.1)
6. 启动：`bash ~/stm32_project/start_robot.sh`

### 6.2 测试验证

```bash
# 查看话题列表
ros2 topic list

# 查看里程计数据 (推动小车应有数据变化)
ros2 topic echo /odom

# 键盘遥控
ros2 run teleop_twist_keyboard teleop_twist_keyboard

# 查看 TF 树
ros2 run tf2_tools view_frames

# 启动 RViz 可视化
bash ~/run_rviz.sh
```

### 6.3 PID 调参建议

1. 先设 Ki=0, Kd=0，逐步增大 Kp 直到轮子能跟随目标速度
2. 增大 Ki 消除稳态误差
3. 适当加入 Kd 抑制振荡
4. 通过 `ros2 topic echo /odom` 观察速度响应

---

## 7. 待完成事项

- [ ] 构建 libmicroros.a (Cortex-M3 + FreeRTOS) 并集成到项目
- [ ] 在 Makefile 中取消注释 micro-ROS 链接选项，添加 `-DMICRO_ROS_ENABLED`
- [ ] 实际硬件上调试 PID 参数
- [ ] 校准里程计 (轮径、轮距精确测量)
- [ ] 集成 Nav2 导航栈实现自主导航
