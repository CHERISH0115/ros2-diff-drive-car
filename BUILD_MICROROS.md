# micro-ROS 库构建指南

## 当前状态

✅ **已完成:**
- STM32 固件代码完整（电机、编码器、PID、里程计、micro-ROS 应用层）
- micro-ROS 工具已克隆到 `micro_ros_stm32cubemx_utils/`
- Makefile 已配置好 micro-ROS 集成选项（已注释）
- 构建脚本已创建：`build_microros_lib.sh`

⚠️ **待完成:**
- 构建 micro-ROS 静态库（需要 Docker）

## 构建步骤

### 1. 启动 Docker 服务

```bash
sudo systemctl start docker
sudo systemctl status docker
```

### 2. 运行构建脚本

```bash
cd ~/stm32_project
bash build_microros_lib.sh
```

构建过程中会：
- 拉取 micro-ROS 构建镜像（约 1-2 GB）
- 自动读取 Makefile 中的编译标志
- 询问是否使用这些标志（输入 `y` 确认）
- 构建静态库（需要 5-10 分钟）

### 3. 启用 micro-ROS 集成

构建完成后，编辑 `Makefile`，找到这些行并取消注释：

```makefile
# 将这些行的 # 去掉：
# LDFLAGS += micro_ros_stm32cubemx_utils/microros_static_library/libmicroros/libmicroros.a
# C_INCLUDES += -Imicro_ros_stm32cubemx_utils/microros_static_library/libmicroros/microros_include
# C_DEFS += -DMICRO_ROS_ENABLED
```

如果需要额外的 micro-ROS 工具函数，也取消注释这些行：
```makefile
# C_SOURCES += micro_ros_stm32cubemx_utils/extra_sources/custom_memory_manager.c
# C_SOURCES += micro_ros_stm32cubemx_utils/extra_sources/microros_allocators.c
# C_SOURCES += micro_ros_stm32cubemx_utils/extra_sources/microros_time.c
```

### 4. 重新编译固件

```bash
cd ~/stm32_project
make clean
make -j$(nproc)
```

### 5. 烧录到 STM32

```bash
make flash
```

## 验证

构建成功后应该看到：
- `micro_ros_stm32cubemx_utils/microros_static_library/libmicroros/libmicroros.a` (约 2-5 MB)
- `micro_ros_stm32cubemx_utils/microros_static_library/libmicroros/microros_include/` (包含头文件)

固件大小会增加到约 100-150 KB（当前是 23 KB）。

## 故障排除

### Docker 权限问题
如果遇到权限错误：
```bash
sudo usermod -aG docker $USER
# 然后重新登录或运行：
newgrp docker
```

### 构建失败
- 确保有足够的磁盘空间（至少 5 GB）
- 检查网络连接（需要下载依赖）
- 查看错误日志并根据提示修复

### 内存不足
如果 STM32 RAM 不足（当前 48KB，已用 25KB）：
- 减小 FreeRTOS 堆大小（在 `FreeRTOSConfig.h` 中）
- 减小任务栈大小
- 禁用不需要的 ROS2 消息类型

## 替代方案（如果 Docker 不可用）

可以在另一台有 Docker 的机器上构建，然后复制生成的文件：
1. 复制整个 `stm32_project/` 目录到另一台机器
2. 运行构建脚本
3. 将 `micro_ros_stm32cubemx_utils/microros_static_library/libmicroros/` 目录复制回来
