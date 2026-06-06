#!/bin/bash
# build_microros_lib.sh - 构建 micro-ROS 静态库
# 
# 使用方法:
#   1. 确保 Docker 服务已启动: sudo systemctl start docker
#   2. 运行此脚本: bash build_microros_lib.sh

set -e

echo "=========================================="
echo "micro-ROS 静态库构建脚本"
echo "=========================================="
echo ""

# 检查 Docker 是否运行
if ! docker info > /dev/null 2>&1; then
    echo "错误: Docker 未运行"
    echo "请先启动 Docker: sudo systemctl start docker"
    exit 1
fi

# 进入项目目录
cd "$(dirname "$0")"

echo "1. 拉取 micro-ROS 构建镜像 (humble)..."
docker pull microros/micro_ros_static_library_builder:humble

echo ""
echo "2. 运行构建容器..."
echo "   这将读取 Makefile 中的编译标志并构建静态库"
echo "   构建过程可能需要 5-10 分钟"
echo ""

docker run -it --rm \
    -v $(pwd):/project \
    --env MICROROS_LIBRARY_FOLDER=micro_ros_stm32cubemx_utils/microros_static_library \
    microros/micro_ros_static_library_builder:humble

echo ""
echo "=========================================="
echo "构建完成！"
echo "=========================================="
echo ""
echo "生成的文件:"
echo "  - micro_ros_stm32cubemx_utils/microros_static_library/libmicroros/libmicroros.a"
echo "  - micro_ros_stm32cubemx_utils/microros_static_library/libmicroros/microros_include/"
echo ""
echo "下一步:"
echo "  1. 编辑 Makefile，取消注释 micro-ROS 相关行"
echo "  2. 重新编译固件: make clean && make"
echo "  3. 烧录到 STM32: make flash"
echo ""
