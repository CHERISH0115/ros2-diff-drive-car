# 基于 ROS 2 与 micro-ROS 的差速驱动小车

STM32F103RCT6 下位机固件 + Raspberry Pi 上位机的差速驱动移动机器人平台。
下位机负责电机控制、编码器读取、里程计计算，通过 micro-ROS + UART 与上位机通信。

## 项目结构

```
Core/          应用源码（电机、编码器、PID、里程计、GPS、micro-ROS 应用层）
Drivers/       STM32 HAL 驱动与 CMSIS
Middlewares/   FreeRTOS
Makefile       构建脚本
docs/          调试记录、硬件配置、配置指南、原理图
*.sh           构建与部署脚本
```

## 构建

详见 [BUILD_MICROROS.md](BUILD_MICROROS.md) 与 [BUILD_ON_ANOTHER_MACHINE.md](BUILD_ON_ANOTHER_MACHINE.md)。

```bash
make
```

## 文档

完整项目说明见 [README_CN.md](README_CN.md)。
