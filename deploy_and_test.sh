#!/bin/bash
# deploy_and_test.sh - 完整部署和测试脚本
# 
# 此脚本会检查所有组件的状态并提供测试命令

set -e

echo "=========================================="
echo "ROS2 差速小车 - 系统检查"
echo "=========================================="
echo ""

# 颜色定义
GREEN='\033[0;32m'
RED='\033[0;31m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

check_pass() {
    echo -e "${GREEN}✓${NC} $1"
}

check_fail() {
    echo -e "${RED}✗${NC} $1"
}

check_warn() {
    echo -e "${YELLOW}⚠${NC} $1"
}

echo "1. 检查上位机 (Raspberry Pi) 组件"
echo "-----------------------------------"

# 检查 ROS2
if command -v ros2 &> /dev/null; then
    check_pass "ROS2 Humble 已安装"
else
    check_fail "ROS2 未安装"
fi

# 检查 mpu6050 包
if [ -f ~/ros2_ws/install/mpu6050/lib/mpu6050/mpu6050_node ]; then
    check_pass "mpu6050 包已编译"
else
    check_fail "mpu6050 包未编译"
fi

# 检查 rplidar_ros 包
if [ -d ~/ros2_ws/install/rplidar_ros ]; then
    check_pass "rplidar_ros 包已编译"
else
    check_fail "rplidar_ros 包未编译"
fi

# 检查 micro-ROS Agent
if [ -f ~/micro_ros_ws/install/micro_ros_agent/lib/micro_ros_agent/micro_ros_agent ]; then
    check_pass "micro-ROS Agent 已编译"
else
    check_fail "micro-ROS Agent 未编译"
fi

# 检查 slam_toolbox
if ros2 pkg list 2>/dev/null | grep -q slam_toolbox; then
    check_pass "slam_toolbox 已安装"
else
    check_fail "slam_toolbox 未安装"
fi

# 检查辅助脚本
if [ -f ~/ros2_ws/odom_to_tf.py ]; then
    check_pass "odom_to_tf.py 存在"
else
    check_fail "odom_to_tf.py 不存在"
fi

if [ -f ~/my_mapper_params.yaml ]; then
    check_pass "SLAM 配置文件存在"
else
    check_fail "SLAM 配置文件不存在"
fi

echo ""
echo "2. 检查下位机 (STM32) 组件"
echo "-----------------------------------"

# 检查固件
if [ -f ~/stm32_project/build/stm32_robot_base.bin ]; then
    SIZE=$(ls -lh ~/stm32_project/build/stm32_robot_base.bin | awk '{print $5}')
    check_pass "STM32 固件已编译 (${SIZE})"
else
    check_fail "STM32 固件未编译"
fi

# 检查 micro-ROS 库
if [ -f ~/stm32_project/micro_ros_stm32cubemx_utils/microros_static_library/libmicroros/libmicroros.a ]; then
    SIZE=$(ls -lh ~/stm32_project/micro_ros_stm32cubemx_utils/microros_static_library/libmicroros/libmicroros.a | awk '{print $5}')
    check_pass "micro-ROS 静态库已构建 (${SIZE})"
    
    # 检查 Makefile 是否启用
    if grep -q "^LDFLAGS += micro_ros_stm32cubemx_utils" ~/stm32_project/Makefile; then
        check_pass "Makefile 已启用 micro-ROS"
    else
        check_warn "Makefile 中 micro-ROS 仍被注释（固件未集成 micro-ROS）"
    fi
else
    check_warn "micro-ROS 静态库未构建（需要 Docker）"
fi

# 检查源代码文件
REQUIRED_FILES=(
    "Core/Src/main.c"
    "Core/Src/motor.c"
    "Core/Src/encoder.c"
    "Core/Src/pid.c"
    "Core/Src/odometry.c"
    "Core/Src/microros_transport.c"
    "Core/Src/microros_app.c"
)

ALL_FILES_OK=true
for file in "${REQUIRED_FILES[@]}"; do
    if [ ! -f ~/stm32_project/$file ]; then
        check_fail "缺少文件: $file"
        ALL_FILES_OK=false
    fi
done

if [ "$ALL_FILES_OK" = true ]; then
    check_pass "所有 STM32 源代码文件完整"
fi

echo ""
echo "3. 检查硬件设备"
echo "-----------------------------------"

# 检查串口
if [ -e /dev/ttyAMA0 ]; then
    check_pass "STM32 串口 /dev/ttyAMA0 存在"
else
    check_warn "STM32 串口 /dev/ttyAMA0 不存在"
fi

if [ -e /dev/ttyUSB0 ]; then
    check_pass "RPLidar 串口 /dev/ttyUSB0 存在"
else
    check_warn "RPLidar 串口 /dev/ttyUSB0 不存在"
fi

# 检查 I2C
if [ -e /dev/i2c-1 ]; then
    check_pass "I2C 总线 /dev/i2c-1 存在"
else
    check_warn "I2C 总线 /dev/i2c-1 不存在"
fi

echo ""
echo "=========================================="
echo "测试命令"
echo "=========================================="
echo ""

echo "启动完整系统:"
echo "  bash ~/stm32_project/start_robot.sh"
echo ""

echo "单独测试组件:"
echo "  # micro-ROS Agent"
echo "  ros2 run micro_ros_agent micro_ros_agent serial --dev /dev/ttyAMA0 -b 115200"
echo ""
echo "  # RPLidar"
echo "  ros2 launch rplidar_ros rplidar_a1_launch.py"
echo ""
echo "  # MPU6050 IMU"
echo "  ros2 run mpu6050 mpu6050_node"
echo ""
echo "  # 查看话题"
echo "  ros2 topic list"
echo "  ros2 topic echo /odom"
echo "  ros2 topic echo /scan"
echo "  ros2 topic echo /imu/data"
echo ""
echo "  # 键盘遥控"
echo "  ros2 run teleop_twist_keyboard teleop_twist_keyboard"
echo ""
echo "  # 查看 TF 树"
echo "  ros2 run tf2_tools view_frames"
echo ""

echo "=========================================="
echo "下一步操作"
echo "=========================================="
echo ""

if [ ! -f ~/stm32_project/micro_ros_stm32cubemx_utils/microros_static_library/libmicroros/libmicroros.a ]; then
    echo "1. 构建 micro-ROS 静态库:"
    echo "   sudo systemctl start docker"
    echo "   cd ~/stm32_project"
    echo "   bash build_microros_lib.sh"
    echo ""
    echo "2. 启用 micro-ROS 并重新编译固件:"
    echo "   编辑 Makefile，取消注释 micro-ROS 相关行"
    echo "   make clean && make"
    echo ""
    echo "3. 烧录固件到 STM32:"
    echo "   make flash"
    echo ""
else
    if ! grep -q "^LDFLAGS += micro_ros_stm32cubemx_utils" ~/stm32_project/Makefile; then
        echo "1. 启用 micro-ROS 并重新编译固件:"
        echo "   编辑 Makefile，取消注释 micro-ROS 相关行"
        echo "   make clean && make"
        echo ""
        echo "2. 烧录固件到 STM32:"
        echo "   make flash"
        echo ""
    else
        echo "系统已准备就绪！"
        echo ""
        echo "1. 确保硬件连接正确（参考 README_CN.md 第5节）"
        echo "2. 烧录固件: cd ~/stm32_project && make flash"
        echo "3. 启动系统: bash ~/stm32_project/start_robot.sh"
        echo ""
    fi
fi

echo "详细文档:"
echo "  - 系统架构: ~/stm32_project/README_CN.md"
echo "  - micro-ROS 构建: ~/stm32_project/BUILD_MICROROS.md"
echo ""
