# micro-ROS STM32项目构建说明

## 📦 项目状态

这个项目已经完成了**95%**的micro-ROS集成工作，只差最后的Docker构建步骤。

### ✅ 已完成的工作

1. **STM32项目代码** - 完整的机器人底盘控制代码
   - 电机控制 (motor.c/h)
   - 编码器读取 (encoder.c/h)
   - PID控制 (pid.c/h)
   - 里程计计算 (odometry.c/h)
   - micro-ROS应用 (microros_app.c/h)
   - micro-ROS传输层 (microros_transport.c/h)

2. **micro-ROS工具包** - 已集成micro_ros_stm32cubemx_utils
   - 内存管理器
   - 分配器
   - 时间函数
   - 传输层实现

3. **Makefile配置** - 已配置micro-ROS编译选项
   - 链接libmicroros.a
   - 包含micro-ROS头文件路径
   - 定义MICRO_ROS_ENABLED宏

4. **条件编译** - 代码使用#ifdef保护
   - 可以选择性启用/禁用micro-ROS

### ❌ 还需要完成的工作

**只需要一个步骤：使用Docker构建micro-ROS静态库**

缺少的文件：
- 完整的`libmicroros.a` (当前只有Micro-CDR，约71KB)
- `rclc/` 头文件目录
- `rmw_microxrcedds_c/` 头文件目录
- `rmw_microros/` 头文件目录

---

## 🚀 在新电脑上完成构建

### 前提条件

1. **操作系统**: Linux (Ubuntu 20.04/22.04推荐) 或 macOS
2. **Docker**: 已安装并运行
3. **网络**: 能够访问Docker Hub

### 构建步骤

#### 1. 解压项目

```bash
tar -xzf stm32_microros_project_*.tar.gz
cd stm32_project
```

#### 2. 运行Docker构建micro-ROS静态库

```bash
# 拉取micro-ROS构建镜像（humble版本）
docker pull microros/micro_ros_static_library_builder:humble

# 运行构建容器
docker run -it --rm -v $(pwd):/project \
  --env MICROROS_LIBRARY_FOLDER=micro_ros_stm32cubemx_utils/microros_static_library \
  microros/micro_ros_static_library_builder:humble
```

**注意事项：**
- 构建过程需要5-10分钟
- 会自动检测Makefile中的CFLAGS
- 会生成完整的libmicroros.a和所有头文件

#### 3. 验证构建结果

```bash
# 检查libmicroros.a大小（应该比71KB大得多）
ls -lh micro_ros_stm32cubemx_utils/microros_static_library/libmicroros/libmicroros.a

# 检查是否有rclc目录
ls micro_ros_stm32cubemx_utils/microros_static_library/libmicroros/microros_include/ | grep rclc

# 检查是否有rmw_microxrcedds_c目录
ls micro_ros_stm32cubemx_utils/microros_static_library/libmicroros/microros_include/ | grep rmw_micro
```

#### 4. 编译STM32项目

```bash
# 清理并编译
make clean
make -j4

# 查看固件大小
arm-none-eabi-size build/stm32_robot_base.elf
```

**预期结果：**
- 编译成功，无错误
- 生成`build/stm32_robot_base.elf`
- 生成`build/stm32_robot_base.hex`
- 生成`build/stm32_robot_base.bin`

#### 5. 烧录到STM32

```bash
# 使用st-flash烧录
make flash

# 或手动烧录
st-flash write build/stm32_robot_base.bin 0x08000000
```

---

## 📋 项目文件结构

```
stm32_project/
├── Core/
│   ├── Inc/
│   │   ├── main.h
│   │   ├── motor.h
│   │   ├── encoder.h
│   │   ├── pid.h
│   │   ├── odometry.h
│   │   ├── microros_app.h
│   │   ├── microros_transport.h
│   │   └── robot_params.h
│   └── Src/
│       ├── main.c
│       ├── motor.c
│       ├── encoder.c
│       ├── pid.c
│       ├── odometry.c
│       ├── microros_app.c
│       └── microros_transport.c
├── Drivers/
├── Middlewares/
├── micro_ros_stm32cubemx_utils/
│   ├── extra_sources/
│   └── microros_static_library/
│       └── libmicroros/
│           ├── libmicroros.a (需要Docker构建)
│           └── microros_include/ (需要Docker构建)
├── Makefile
├── STM32F103RCTx_FLASH.ld
└── startup_stm32f103xc.s
```

---

## 🔧 硬件配置

### STM32F103RCT6
- **CPU**: ARM Cortex-M3, 72MHz
- **Flash**: 256KB
- **RAM**: 48KB
- **RTOS**: FreeRTOS

### 外设配置
- **TIM2**: 左轮编码器
- **TIM3**: 右轮编码器  
- **TIM4**: PWM输出（电机控制）
- **USART1**: micro-ROS通信（DMA）

### 引脚定义
- **电机控制**:
  - 左轮: TIM4_CH1 (PB6), TIM4_CH2 (PB7)
  - 右轮: TIM4_CH3 (PB8), TIM4_CH4 (PB9)
- **编码器**:
  - 左轮: TIM2_CH1 (PA0), TIM2_CH2 (PA1)
  - 右轮: TIM3_CH1 (PA6), TIM3_CH2 (PA7)

---

## 🤖 micro-ROS功能

### 发布的话题
- `/odom` (nav_msgs/Odometry) - 里程计数据
  - 位置 (x, y, z)
  - 姿态 (四元数)
  - 线速度和角速度

### 订阅的话题
- `/cmd_vel` (geometry_msgs/Twist) - 速度控制命令
  - 线速度 (linear.x)
  - 角速度 (angular.z)

### 通信方式
- **UART1** + DMA
- **波特率**: 115200
- **协议**: micro-XRCE-DDS

---

## 📝 常见问题

### Q: Docker构建失败，提示找不到CFLAGS？
A: 确保Makefile中有`print_cflags`目标。Docker会自动调用它来获取编译标志。

### Q: 编译时提示找不到某个头文件？
A: 确保Docker构建成功完成。检查`microros_include/`目录是否包含所有必要的头文件。

### Q: 固件太大，无法烧录？
A: micro-ROS会占用较多Flash空间。如果超出256KB，可以：
   - 优化编译选项（使用-Os代替-Og）
   - 禁用不需要的功能
   - 使用更大Flash的MCU

### Q: 如何在PC端接收micro-ROS消息？
A: 需要运行micro-ROS Agent：
```bash
# 安装micro-ROS Agent
sudo apt install ros-humble-micro-ros-agent

# 运行Agent（连接到STM32的串口）
ros2 run micro_ros_agent micro_ros_agent serial --dev /dev/ttyUSB0 -b 115200

# 在另一个终端查看话题
ros2 topic list
ros2 topic echo /odom
```

---

## 📞 技术支持

如果遇到问题，可以参考：
- [micro-ROS官方文档](https://micro.ros.org/)
- [micro-ROS GitHub](https://github.com/micro-ROS)
- [STM32CubeMX工具包](https://github.com/micro-ROS/micro_ros_stm32cubemx_utils)

---

## ✅ 构建完成后

构建完成后，你将拥有：
1. ✅ 完整的micro-ROS静态库
2. ✅ 所有必要的头文件
3. ✅ 可烧录的STM32固件
4. ✅ 完整的ROS2机器人底盘控制系统

**祝你构建顺利！** 🚀
