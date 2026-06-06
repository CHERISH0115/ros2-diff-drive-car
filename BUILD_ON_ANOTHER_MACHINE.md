# 在另一台机器上构建 micro-ROS 库

由于当前机器无法访问 Docker Hub，你可以在另一台有网络访问的机器上构建 micro-ROS 静态库，然后复制回来。

## 方案 A：在另一台 Linux/Mac 机器上构建

### 1. 在另一台机器上准备

```bash
# 安装 Docker（如果还没有）
# Ubuntu/Debian:
sudo apt-get update
sudo apt-get install docker.io

# 将用户添加到 docker 组
sudo usermod -aG docker $USER
newgrp docker

# 下载你的 STM32 项目
# 方法1: 使用 git（如果项目在 git 仓库中）
git clone <你的项目地址>

# 方法2: 使用 scp 从树莓派复制
scp -r ubuntu@<树莓派IP>:~/stm32_project ./
```

### 2. 构建 micro-ROS 库

```bash
cd stm32_project

# 拉取 Docker 镜像
docker pull microros/micro_ros_static_library_builder:humble

# 运行构建
docker run -it --rm \
    -v $(pwd):/project \
    --env MICROROS_LIBRARY_FOLDER=micro_ros_stm32cubemx_utils/microros_static_library \
    microros/micro_ros_static_library_builder:humble
```

构建过程需要 5-10 分钟。

### 3. 复制回树莓派

构建完成后，将生成的库复制回树莓派：

```bash
# 打包库文件
cd stm32_project
tar -czf microros_lib.tar.gz micro_ros_stm32cubemx_utils/microros_static_library/libmicroros/

# 复制到树莓派
scp microros_lib.tar.gz ubuntu@<树莓派IP>:~/
```

### 4. 在树莓派上解压

```bash
cd ~/stm32_project
tar -xzf ~/microros_lib.tar.gz
```

## 方案 B：使用 Windows + Docker Desktop

### 1. 安装 Docker Desktop

从 https://www.docker.com/products/docker-desktop 下载并安装

### 2. 复制项目到 Windows

使用 WinSCP 或其他工具将 `stm32_project` 目录复制到 Windows

### 3. 在 PowerShell 中构建

```powershell
cd stm32_project

docker pull microros/micro_ros_static_library_builder:humble

docker run -it --rm `
    -v ${PWD}:/project `
    --env MICROROS_LIBRARY_FOLDER=micro_ros_stm32cubemx_utils/microros_static_library `
    microros/micro_ros_static_library_builder:humble
```

### 4. 复制回树莓派

使用 WinSCP 将 `micro_ros_stm32cubemx_utils/microros_static_library/libmicroros/` 目录复制回树莓派

## 验证

构建成功后，应该看到以下文件：

```
micro_ros_stm32cubemx_utils/microros_static_library/libmicroros/
├── libmicroros.a          (约 2-5 MB)
├── microros_include/      (包含头文件)
├── available_ros2_types
└── built_packages
```

## 下一步

库复制回来后，运行：

```bash
cd ~/stm32_project
bash ~/enable_microros.sh
```

这将自动启用 Makefile 中的 micro-ROS 配置并重新编译固件。
