# GPS功能使用说明

## 硬件连接

GPS模块（ATGM336H）连接到STM32的USART3：
- GPS TX → PB11 (USART3_RX)
- GPS RX → PB10 (USART3_TX)
- GPS VCC → 3.3V或5V（根据模块规格）
- GPS GND → GND

## 功能特性

1. **NMEA数据解析**
   - 支持GPRMC和GPGGA语句
   - 自动解析经纬度、海拔、速度、航向
   - 提取UTC时间和日期
   - 卫星数量和定位状态

2. **数据结构**
   ```c
   typedef struct {
       float latitude;      // 纬度（十进制度）
       float longitude;     // 经度（十进制度）
       float altitude;      // 海拔（米）
       float speed_kmh;     // 速度（公里/小时）
       float course;        // 航向（度）
       uint8_t hour;        // UTC小时
       uint8_t minute;      // UTC分钟
       uint8_t second;      // UTC秒
       uint8_t day;         // 日
       uint8_t month;       // 月
       uint16_t year;       // 年
       uint8_t satellites;  // 卫星数量
       bool fix_valid;      // 定位有效标志
       uint32_t last_update_ms; // 最后更新时间戳
   } gps_data_t;
   ```

3. **ROS话题发布**
   - 话题名称: `/gps/fix`
   - 消息类型: `sensor_msgs/NavSatFix`
   - 发布频率: 1Hz

## API接口

### 初始化
```c
void gps_init(void);
```
初始化GPS数据结构，在main函数中调用。

### 获取GPS数据
```c
gps_data_t* gps_get_data(void);
```
返回指向GPS数据结构的指针。

### 检查定位有效性
```c
bool gps_is_valid(void);
```
检查GPS定位是否有效（2秒超时）。

## 使用示例

```c
// 获取GPS数据
gps_data_t *gps = gps_get_data();

if (gps_is_valid()) {
    printf("位置: %.6f, %.6f\n", gps->latitude, gps->longitude);
    printf("速度: %.2f km/h\n", gps->speed_kmh);
    printf("卫星数: %d\n", gps->satellites);
} else {
    printf("GPS信号丢失\n");
}
```

## 注意事项

1. GPS模块需要在室外或窗边才能接收到卫星信号
2. 首次定位可能需要30秒到2分钟（冷启动）
3. 波特率固定为9600
4. 数据更新频率取决于GPS模块配置（通常1Hz）
5. 如果2秒内没有收到有效数据，`gps_is_valid()`返回false

## 编译配置

GPS驱动已添加到Makefile中：
- 源文件: `Core/Src/gps.c`
- 头文件: `Core/Inc/gps.h`

## ROS集成

在启用micro-ROS的情况下，GPS数据会自动发布到`/gps/fix`话题。

订阅GPS数据：
```bash
ros2 topic echo /gps/fix
```
