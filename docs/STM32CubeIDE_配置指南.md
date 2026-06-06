# STM32CubeIDE 中使用 micro-ROS 配置指南

## 前提条件

已生成的文件：
- **库文件**: `/home/ubuntu/microros_ws/firmware/build/libmicroros.a` (7.0 MB)
- **头文件**: `/home/ubuntu/microros_ws/firmware/build/include/` (9.7 MB)
- **目标架构**: ARM Cortex-M3

---

## 步骤 1: 创建 STM32 项目

1. 打开 **STM32CubeIDE**
2. **File → New → STM32 Project**
3. 选择你的 STM32 芯片型号（例如：STM32F103C8）
4. 设置项目名称，点击 **Finish**

---

## 步骤 2: 复制 micro-ROS 文件到项目

### 方法 A: 直接引用（推荐用于开发）

不需要复制文件，直接在项目配置中引用绝对路径。

### 方法 B: 复制到项目目录（推荐用于发布）

在项目根目录创建 `microros` 文件夹：

```bash
# 假设你的项目路径是 /path/to/your/stm32_project
cd /path/to/your/stm32_project
mkdir -p microros
cp /home/ubuntu/microros_ws/firmware/build/libmicroros.a microros/
cp -r /home/ubuntu/microros_ws/firmware/build/include microros/
```

---

## 步骤 3: 配置编译器设置

右键点击项目 → **Properties**

### A. 添加头文件路径

**C/C++ Build → Settings → MCU GCC Compiler → Include paths**

点击 **Add...** 添加：

**方法 A（直接引用）：**
```
/home/ubuntu/microros_ws/firmware/build/include
```

**方法 B（项目内）：**
```
"${workspace_loc:/${ProjName}/microros/include}"
```

### B. 添加预定义宏

**C/C++ Build → Settings → MCU GCC Compiler → Preprocessor**

点击 **Add...** 添加以下宏：
```
RCUTILS_NO_FILESYSTEM
RCUTILS_NO_THREAD_SUPPORT
RCUTILS_NO_CLOCK_GETTIME
```

### C. 配置编译器标志

**C/C++ Build → Settings → MCU GCC Compiler → Miscellaneous**

在 **Other flags** 中添加：
```
-fno-exceptions -fno-rtti
```

---

## 步骤 4: 配置链接器设置

### A. 添加库文件路径

**C/C++ Build → Settings → MCU GCC Linker → Libraries**

在 **Library search path** 中点击 **Add...**：

**方法 A（直接引用）：**
```
/home/ubuntu/microros_ws/firmware/build
```

**方法 B（项目内）：**
```
"${workspace_loc:/${ProjName}/microros}"
```

### B. 添加库文件

在 **Libraries (-l)** 中点击 **Add...**，添加：
```
microros
```

注意：只需要输入 `microros`，不需要 `lib` 前缀和 `.a` 后缀

### C. 配置链接器标志

**C/C++ Build → Settings → MCU GCC Linker → Miscellaneous**

在 **Other flags** 或 **Linker flags** 中添加：
```
-Wl,--start-group -lc -lm -Wl,--end-group
```

---

## 步骤 5: 增加堆栈大小

micro-ROS 需要较大的堆栈空间。

### 方法 1: 修改启动文件

打开 `startup_stm32xxx.s` 文件，修改：

```assembly
Stack_Size      EQU     0x4000    ; 16KB (原来可能是 0x400)
Heap_Size       EQU     0x4000    ; 16KB (原来可能是 0x200)
```

### 方法 2: 通过 CubeMX 配置

1. 打开 `.ioc` 文件
2. **Project Manager → Project → Linker Settings**
3. 设置：
   - **Minimum Heap Size**: `0x4000` (16KB)
   - **Minimum Stack Size**: `0x4000` (16KB)

---

## 步骤 6: 配置 FreeRTOS（如果使用）

如果你的项目使用 FreeRTOS：

1. 打开 `FreeRTOSConfig.h`
2. 修改以下配置：

```c
#define configTOTAL_HEAP_SIZE          ((size_t)(20 * 1024))  // 20KB
#define configMINIMAL_STACK_SIZE       ((uint16_t)512)        // 2KB
#define configTIMER_TASK_STACK_DEPTH   512
```

---

## 步骤 7: 创建 micro-ROS 应用代码

创建一个新的 C 文件（例如 `microros_app.c`）：

```c
#include <rcl/rcl.h>
#include <rcl/error_handling.h>
#include <rclc/rclc.h>
#include <rclc/executor.h>
#include <std_msgs/msg/int32.h>

// micro-ROS 传输层（需要实现）
bool cubemx_transport_open(struct uxrCustomTransport * transport);
bool cubemx_transport_close(struct uxrCustomTransport * transport);
size_t cubemx_transport_write(struct uxrCustomTransport* transport, 
                               const uint8_t * buf, size_t len, uint8_t * err);
size_t cubemx_transport_read(struct uxrCustomTransport* transport, 
                              uint8_t* buf, size_t len, int timeout, uint8_t* err);

void microros_init(void) {
    // 初始化 micro-ROS
    rcl_allocator_t allocator = rcl_get_default_allocator();
    rclc_support_t support;
    
    // 创建初始化选项
    rcl_init_options_t init_options = rcl_get_zero_initialized_init_options();
    rcl_init_options_init(&init_options, allocator);
    
    // 初始化 RCL
    rclc_support_init_with_options(&support, 0, NULL, &init_options, &allocator);
    
    // 创建节点
    rcl_node_t node;
    rclc_node_init_default(&node, "stm32_node", "", &support);
    
    // 创建发布者
    rcl_publisher_t publisher;
    rclc_publisher_init_default(
        &publisher,
        &node,
        ROSIDL_GET_MSG_TYPE_SUPPORT(std_msgs, msg, Int32),
        "stm32_topic");
}
```

---

## 步骤 8: 实现自定义传输层

创建 `microros_transport.c`：

```c
#include <uxr/client/profile/transport/custom/custom_transport.h>
#include "main.h"  // 包含 UART 句柄

extern UART_HandleTypeDef huart1;  // 使用的 UART

bool cubemx_transport_open(struct uxrCustomTransport * transport) {
    // UART 已经在 CubeMX 中初始化
    return true;
}

bool cubemx_transport_close(struct uxrCustomTransport * transport) {
    return true;
}

size_t cubemx_transport_write(struct uxrCustomTransport* transport, 
                               const uint8_t * buf, size_t len, uint8_t * err) {
    HAL_UART_Transmit(&huart1, (uint8_t*)buf, len, HAL_MAX_DELAY);
    return len;
}

size_t cubemx_transport_read(struct uxrCustomTransport* transport, 
                              uint8_t* buf, size_t len, int timeout, uint8_t* err) {
    HAL_StatusTypeDef ret = HAL_UART_Receive(&huart1, buf, len, timeout);
    return (ret == HAL_OK) ? len : 0;
}
```

---

## 步骤 9: 编译项目

1. **Project → Build All** (Ctrl+B)
2. 检查编译输出，确保没有错误
3. 如果有链接错误，检查库路径和库名称是否正确

---

## 常见问题

### 1. 链接错误：undefined reference to `_sbrk`

**解决方法**：在链接器标志中添加：
```
-specs=nosys.specs
```

或者实现 `_sbrk` 函数（在 `syscalls.c` 中）。

### 2. 堆栈溢出

**解决方法**：增加堆栈大小（参见步骤 5）

### 3. 编译时间过长

**解决方法**：
- 使用 `-O2` 或 `-Os` 优化级别
- 启用并行编译：**Window → Preferences → C/C++ → Build → Behavior → Enable parallel build**

### 4. 内存不足

**解决方法**：
- 检查芯片的 Flash 和 RAM 大小
- micro-ROS 需要至少 64KB Flash 和 20KB RAM
- 考虑使用更大的 STM32 芯片

---

## 推荐的 STM32 芯片

- **最小配置**: STM32F103C8 (64KB Flash, 20KB RAM)
- **推荐配置**: STM32F407VG (1MB Flash, 192KB RAM)
- **高性能**: STM32H743 (2MB Flash, 1MB RAM)

---

## 下一步

1. 配置 UART 用于 micro-ROS 通信
2. 在 PC 上运行 micro-ROS Agent
3. 测试 STM32 与 ROS 2 的通信

---

## 参考资源

- micro-ROS 官方文档: https://micro.ros.org/
- STM32CubeIDE 用户手册
- micro-ROS for STM32: https://github.com/micro-ROS/micro_ros_stm32cubemx_utils
