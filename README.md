# 独居老人智能健康远程监护系统

基于瑞萨 RA6M5 (R7FA6M5BF) 的嵌入式健康监护系统，配套 ESP32-S3 作为无线通信模块。

## 系统功能

- **MAX30102** — 心率和血氧饱和度采集
- **TMP117** — 高精度体温监测（分辨率 0.0078125°C）
- **MPU6050 (GY-21)** — 姿态检测，摔倒判断和长时间静止报警
- **OLED 0.96" (SSD1306)** — 本地实时显示生理数据和告警信息
- **W25Q64 Flash** — 本地历史数据存储（最多 1000 条记录）
- **蜂鸣器** — 异常声光告警（心率血氧异常、发热、摔倒、静止超时）
- **UART (SCI9)** — 每秒输出格式化健康数据到 ESP32

## 告警阈值

| 参数 | 阈值 | 说明 |
|------|------|------|
| 心率下限 | 50 BPM | 低于此值告警 |
| 心率上限 | 120 BPM | 高于此值告警 |
| 血氧下限 | 90% | 低于此值告警 |
| 体温上限 | 37.5°C | 高于此值告警（发热） |
| 体温下限 | 35.0°C | 低于此值告警（低温） |
| 静止时间 | 300 秒 | 超过 5 分钟无活动告警 |
| 摔倒 | 加速度突变 > 1.5g | 立即告警 |

## 项目结构

```
ra6m5_esp32s3/
├── FSP_Project/               # 瑞萨 RA6M5 主项目 (Keil MDK)
│   ├── src/                   # 用户源代码
│   │   ├── hal_entry.c        # 主程序入口
│   │   ├── soft_i2c.c/h       # 软件 I2C 驱动 (SDA=P409, SCL=P408)
│   │   ├── soft_spi.c/h       # 软件 SPI 驱动
│   │   ├── max30102.c/h       # MAX30102 心率血氧驱动
│   │   ├── tmp117.c/h         # TMP117 温度传感器驱动
│   │   ├── mpu6050.c/h        # MPU6050 姿态检测驱动
│   │   ├── ssd1306.c/h        # OLED SSD1306 显示驱动
│   │   ├── oled_font.c/h      # 6x8 ASCII 字体表
│   │   ├── w25qxx.c/h         # W25Q SPI Flash 驱动
│   │   ├── buzzer.c/h         # 蜂鸣器驱动
│   │   └── health_monitor.c/h # 健康监测逻辑
│   ├── ra_gen/                # RA Smart Configurator 自动生成
│   ├── ra_cfg/                # FSP 配置
│   ├── ra/                    # FSP 驱动库
│   ├── RASC_Release/          # RA Smart Configurator 工具
│   └── FSP_Project.uvprojx    # Keil 项目文件
│
├── esp32/                     # ESP32-S3 通信模块
│   └── main/
│       ├── main.c             # ESP32 主入口
│       └── src/
│           ├── esp_connect.c  # UART 与 RA6M5 通信 + 数据解析
│           ├── esp_connect.h  # 引脚与配置定义
│           ├── huawei_iot.c   # 华为云 IoT MQTT 连接与数据上报
│           └── huawei_iot.h   # 华为云配置参数（需用户填写）
│
└── README.md
```

## 硬件接线

### I2C 总线 (MAX30102 / TMP117 / MPU6050 / OLED)

| RA6M5 引脚 | 功能 | 连接设备 |
|-----------|------|---------|
| P409 | SDA | 所有 I2C 设备 SDA |
| P408 | SCL | 所有 I2C 设备 SCL |

### SPI 总线 (W25Q64)

| RA6M5 引脚 | 功能 | W25Q 引脚 |
|-----------|------|-----------|
| P502 | SCK | CLK |
| P503 | MISO | DO |
| P504 | MOSI | DI |
| P505 | CS | CS |

### UART (RA6M5 → ESP32-S3)

| RA6M5 | 方向 | ESP32-S3 |
|-------|------|----------|
| P601 (TX) | → | GPIO44 (RX) |
| P602 (RX) | ← | GPIO43 (TX) |
| GND | — | GND |

### 蜂鸣器

| RA6M5 引脚 | 功能 |
|-----------|------|
| P112 | 蜂鸣器控制（高电平触发） |

## UART 通信协议

RA6M5 每秒通过 UART9 发送一行格式化数据：

```
T:36.5 HR:75 SPO2:98 F:0 S:0 A:OK\r\n
```

| 字段 | 说明 |
|------|------|
| T | 体温 (°C) |
| HR | 心率 (BPM) |
| SPO2 | 血氧饱和度 (%) |
| F | 摔倒标志 (0/1) |
| S | 静止时长 (秒) |
| A | 告警消息 |

## ESP32 华为云 IoT 配置

使用 ESP32-S3 连接华为云 IoTDA 平台，实现数据远程上传。

### 1. 华为云 IoTDA 产品创建

1. 登录 [华为云 IoTDA 控制台](https://console.huaweicloud.com/iotda)
2. 创建产品，协议类型选择 **MQTT**
3. 添加服务模型：
   - **服务ID**: `health_monitor`（与代码中 `HUAWEI_SERVICE_ID` 一致）
   - **属性**: temperature(float)、heart_rate(int)、spo2(int)、fall_detected(int)、static_time(int)、alarm_msg(string)
4. 注册设备，获取 **Device ID** 和 **Device Secret**

### 2. 修改 ESP32 配置

编辑 `esp32/main/src/huawei_iot.h`，填写以下参数：

```c
/* WiFi 配置 */
#define WIFI_SSID           "你的WiFi名称"
#define WIFI_PASSWORD       "你的WiFi密码"

/* 华为云 IoTDA MQTT 接入地址（端口 8883 为 TLS 加密） */
#define MQTT_HOST           "xxxxxx.st1.iotda-device.cn-north-4.myhuaweicloud.com"
#define MQTT_PORT           8883

/* 华为云 IoTDA 设备信息（从控制台 -> 设备 -> 注册设备获取） */
#define MQTT_CLIENT_ID      "设备ID_设备名_0_0_时间戳"
#define MQTT_USERNAME       "设备ID_设备名"
#define MQTT_PASSWORD       "鉴权密码（通过华为云鉴权工具生成）"

/* 属性上报 Topic */
#define PROPERTY_REPORT_TOPIC "$oc/devices/设备ID_设备名/sys/properties/report"
```

MQTT 接入地址从 IoTDA 控制台 -> 总览 -> 平台接入地址 获取。端口 8883 为 TLS 加密连接（代码中使用 `mqtts://` 协议）。
鉴权密码可通过华为云官方鉴权工具生成，或使用 HMAC-SHA256(DeviceSecret, timestamp) 计算。

### 3. 数据上报 JSON 格式

ESP32 将解析后的健康数据以 JSON 格式上报到华为云：

```json
{
  "services": [{
    "service_id": "health_monitor",
    "properties": {
      "temperature": 36.5,
      "heart_rate": 75,
      "spo2": 98,
      "fall_detected": 0,
      "static_time": 0,
      "alarm_msg": "OK"
    }
  }]
}
```

上报 Topic: `$oc/devices/{device_id}/sys/properties/report`

## 编译与烧录

### RA6M5 (Keil MDK)

1. 打开 `FSP_Project/FSP_Project.uvprojx`
2. 点击 **Rebuild** 编译
3. 使用 J-Link / DAP-Link 烧录

### ESP32-S3 (ESP-IDF)

```bash
cd esp32
idf.py set-target esp32s3
idf.py build flash monitor
```

## 依赖

- **RA6M5**: Keil MDK v5.38+, ARM Compiler V6, FSP 5.2.0+
- **ESP32-S3**: ESP-IDF v5.0+, CMake