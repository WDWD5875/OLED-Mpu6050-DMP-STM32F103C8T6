# MPU6050 DMP 姿态显示说明

本文档说明当前工程中 MPU6050、DMP、OLED 显示和调试计时相关代码的结构、运行原理、使用方式，以及后续扩展总线舵机控制时需要注意的地方。

当前工程目标：

- 使用 STM32F103C8T6。
- OLED 使用硬件 I2C1。
- MPU6050 使用硬件 I2C2。
- 使用 MPU6050 内部 DMP 输出四元数。
- 在 STM32 中把四元数换算为 `Pitch / Roll / Yaw`。
- OLED 显示相对零点后的姿态角。
- 使用 DWT 统计姿态读取、OLED 刷新和总更新时间。

## 1. 硬件连接

OLED：

```text
I2C: I2C1
SCL: PB8
SDA: PB9
OLED 8bit 地址: 0x78
OLED 7bit 地址: 0x3C
```

MPU6050：

```text
I2C: I2C2
SCL: PB10
SDA: PB11
MPU6050 7bit 地址: 0x68
AD0: 接低电平
I2C 频率: 100 kHz
```

MPU6050 I2C 频率定义在：

```text
Drivers/MPU6050/mpu_port_i2c.h
```

当前设置为：

```c
#define MPU_I2C_CLOCK_HZ 100000U
```

100 kHz 比 400 kHz 更保守，适合当前测试阶段和普通模块接线。

## 2. 文件结构

### 2.1 主程序

```text
User/main.c
```

主程序负责：

- 初始化系统。
- 初始化 DWT 调试计时。
- 初始化 OLED。
- 初始化 MPU6050 I2C2。
- 检测 MPU6050。
- 初始化 DMP。
- 等待 DMP 启动稳定。
- 记录 `Pitch / Roll / Yaw` 零点。
- 循环读取姿态并刷新 OLED。

### 2.2 OLED 驱动

```text
Drivers/oled_port_i2c.c
Drivers/oled_port_i2c.h
Drivers/oled_ssd1306.c
Drivers/oled_ssd1306.h
Drivers/oled_font.h
```

OLED 驱动使用硬件 I2C1。应用层主要使用：

```c
oled_init();
oled_clear();
oled_show_string(line, column, string);
oled_show_num(line, column, number, length);
```

当前 OLED 是阻塞式刷新，每写一个字符都会通过 I2C1 发送字模数据。

### 2.3 MPU6050 I2C2 端口层

```text
Drivers/MPU6050/mpu_port_i2c.c
Drivers/MPU6050/mpu_port_i2c.h
```

该层负责 MPU6050 的硬件 I2C2 通信。

主要接口：

```c
void mpu_port_i2c_init(void);
int i2cWrite(uint8_t addr, uint8_t reg, uint8_t len, uint8_t *data);
int i2cRead(uint8_t addr, uint8_t reg, uint8_t len, uint8_t *buf);
void mpu_delay_ms(unsigned long ms);
void mpu_get_ms(unsigned long *time);
```

说明：

- `i2cWrite()` 和 `i2cRead()` 供 DMP 库调用。
- `addr` 使用 7bit 地址，例如 MPU6050 是 `0x68`。
- 该文件只负责 I2C 字节读写，不解析 FIFO，也不计算角度。
- 所有 I2C 等待都带超时，避免一直卡死在硬件状态等待中。

### 2.4 DMP 官方库文件

```text
Drivers/MPU6050/DMP/inv_mpu.c
Drivers/MPU6050/DMP/inv_mpu.h
Drivers/MPU6050/DMP/inv_mpu_dmp_motion_driver.c
Drivers/MPU6050/DMP/inv_mpu_dmp_motion_driver.h
Drivers/MPU6050/DMP/dmpKey.h
Drivers/MPU6050/DMP/dmpmap.h
```

这些文件负责：

- 初始化 MPU6050。
- 加载 DMP 固件。
- 配置 DMP 输出。
- 从 FIFO 中读取 DMP 数据包。
- 解析 FIFO 中的 `gyro / accel / quat`。

应用代码一般不直接调用这些文件里的底层函数，而是通过 `mpu6050_dmp.c` 中的封装接口访问。

### 2.5 MPU6050 DMP 应用封装

```text
Drivers/MPU6050/mpu6050_dmp.c
Drivers/MPU6050/mpu6050_dmp.h
```

该层给主程序提供简洁接口：

```c
void mpu6050_dmp_i2c_init(void);
uint8_t mpu6050_dmp_probe(void);
uint8_t mpu6050_dmp_init(void);
uint8_t mpu6050_dmp_read(mpu6050_angles_t *angles);
```

姿态结构：

```c
typedef struct {
    float pitch;
    float roll;
    float yaw;
} mpu6050_angles_t;
```

`mpu6050_dmp_read()` 的内部流程：

```text
dmp_read_fifo()
    读取 FIFO packet
    解析 gyro / accel / quat
    输出四元数 quat[4]

STM32 端：
    quat[4] -> Pitch / Roll / Yaw
```

注意：

- MPU6050 是 6 轴 IMU，没有磁力计。
- `Pitch / Roll` 可由重力方向长期修正。
- `Yaw` 没有绝对航向参考，只适合做相对偏航角。

### 2.6 Debug 调试模块

```text
Debug/debug_timing.c
Debug/debug_timing.h
```

该模块负责：

- 初始化 DWT cycle counter。
- 记录姿态读取耗时。
- 记录 OLED 刷新耗时。
- 记录一次完整更新耗时。
- 暴露 gyro / accel 调试变量。

可在调试器中观察：

```c
debug_mpu_read_cycles
debug_mpu_read_us
debug_oled_refresh_cycles
debug_oled_refresh_us
debug_total_update_cycles
debug_total_update_us
debug_update_count
debug_last_read_ok

debug_gyro_raw_x
debug_gyro_raw_y
debug_gyro_raw_z
debug_accel_raw_x
debug_accel_raw_y
debug_accel_raw_z
debug_raw_update_count
```

其中 `debug_gyro_raw_x / debug_gyro_raw_y / debug_gyro_raw_z` 用于观察三轴角速度在启动阶段的收敛情况。

## 3. 当前运行流程

当前 `main.c` 的整体流程：

```text
SystemInit()
debug_timing_init()
oled_init()
mpu6050_dmp_i2c_init()
mpu6050_dmp_probe()
mpu6050_dmp_init()
DMP WARMING
记录 P/R/Y 零点
进入正常姿态显示循环
```

## 4. DMP WARMING 逻辑

DMP 刚启动时，三轴陀螺仪都可能有短时间零漂。实际观察中，`debug_gyro_raw_x / debug_gyro_raw_y / debug_gyro_raw_z` 在上电初期可能先有非零值，过一段时间后逐步收敛到 `0`。

如果这段时间直接进入正式显示，DMP 会把启动阶段的陀螺仪零漂带入姿态解算，尤其会反映在偏航角积分上，导致稳定后仍有一定偏移。

当前代码在 DMP 初始化完成后进入预热阶段：

```c
raw_start_count = debug_raw_update_count;
while (1) {
    warmup_count++;
    (void)mpu6050_dmp_read(&angles);
    oled_show_num(4, 5, warmup_count, 8U);

    if ((debug_raw_update_count != raw_start_count) &&
        (debug_gyro_raw_x == 0) &&
        (debug_gyro_raw_y == 0) &&
        (debug_gyro_raw_z == 0)) {
        break;
    }

    mpu_delay_ms(10UL);
}
```

预热阶段作用：

- 持续读取 DMP FIFO。
- 丢弃这段时间读出的姿态结果。
- OLED 第 4 行显示等待循环次数。
- 直到 `debug_gyro_raw_x / debug_gyro_raw_y / debug_gyro_raw_z` 都为 `0` 后才进入正式显示。

## 5. P/R/Y 零点处理

预热结束后，程序再读取一帧有效姿态，把此时的角度作为相对零点：

```c
pitch_zero_offset = angles.pitch;
roll_zero_offset = angles.roll;
yaw_zero_offset = angles.yaw;
```

后续每次显示前都扣除零点：

```c
angles.pitch -= pitch_zero_offset;
angles.roll  -= roll_zero_offset;
angles.yaw   -= yaw_zero_offset;
```

因此 OLED 显示的是相对启动稳定后的姿态变化。

这对后续舵机控制也更合适，因为控制量通常应基于“相对初始姿态”的变化，而不是 DMP 内部的上电绝对值。

## 6. DWT 实测时间

当前使用 DWT cycle counter 统计耗时。

一次观察到的典型数据如下：

```text
debug_mpu_read_us       = 0x000000D4 = 212 us
debug_oled_refresh_us   = 0x0000ACF5 = 44277 us = 44.3 ms
debug_total_update_us   = 0x0000BA89 = 47753 us = 47.8 ms
debug_last_read_ok      = 1
```

含义：

- `mpu6050_dmp_read()` 从读取 FIFO 到算出 P/R/Y，大约 `212 us`。
- OLED 刷新三行角度大约 `44.3 ms`。
- 一次完整串行更新大约 `47.8 ms`。
- 当前瓶颈主要是 OLED 阻塞刷新，不是 DMP 姿态计算。

这说明：

```text
MPU6050 / DMP 读取很快
OLED 刷新很慢
```

后续做舵机控制时，不应该每次姿态读取都刷新 OLED。

## 7. 当前正常显示循环

正常运行阶段逻辑：

```text
记录 total_start
调用 mpu6050_dmp_read()
记录姿态读取耗时
扣除 P/R/Y 零点
刷新 OLED 三行
记录 OLED 刷新耗时
记录总耗时
延时 10 ms
重复
```

该流程是串行阻塞式，优点是简单、便于调试；缺点是 OLED 会显著降低整体刷新率。

## 8. 代码规范

当前代码规范建议：

- OLED 和 MPU6050 驱动分离。
- OLED 固定使用 I2C1。
- MPU6050 固定使用 I2C2。
- 应用层通过 `mpu6050_dmp_*` 接口读取姿态。
- 不在主程序里直接操作 DMP 内部细节。
- 调试变量统一放在 `Debug` 目录相关文件中。
- 新增文件尽量使用清晰的英文标识符。
- 注释说明应围绕当前工程和当前代码职责。
- 高频控制逻辑中避免直接调用阻塞时间长的 OLED 刷新函数。

## 9. 后续扩展总线舵机建议

后续加入总线舵机控制时，建议把当前串行流程拆成多个周期任务。

推荐任务节奏：

```text
姿态读取任务: 10 ms 或由 MPU6050 INT 引脚触发
舵机控制任务: 20 ms 或 50 ms
OLED 显示任务: 100 ms 或 200 ms
调试输出任务: 低频，可选
```



