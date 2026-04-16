# 基于 FreeRTOS 的 ESP32 多任务宿舍监控系统

[![PlatformIO](https://img.shields.io/badge/PlatformIO-ESP32-blue)](https://platformio.org/)
[![FreeRTOS](https://img.shields.io/badge/RTOS-FreeRTOS-green)](https://www.freertos.org/)

## 📖 项目简介

本项目是一个面向真实宿舍环境的物联网监控系统，以 **ESP32-WROOM-32** 为主控，运行 **FreeRTOS** 实时操作系统。系统通过舵机、传感器等外设，配合 Blinker 云平台，实现了手机端远程控制、环境监测及设备状态监控功能。

**核心亮点**：
- 将传统 Arduino 单线程代码重构为 **5 个 FreeRTOS 并发任务**，通过合理的优先级设计保障网络通信实时性。
- 使用 **MQTT 协议**连接 Blinker 云，实现设备数据上云与远程双向控制。
- 完整的 **Git 版本管理**与模块化代码结构，符合工业级嵌入式开发规范。

## 🏗️ 系统架构

![系统架构图](docs/architecture.png)

主控 ESP32 通过舵机控制物理开关，通过 DHT11 采集环境数据，所有数据通过 MQTT 上报至 Blinker 云端，手机 App 可实时查看并下发控制指令。

## ✨ 主要功能

### 🔧 远程控制
- **开门控制**：舵机驱动门锁，触发时伴有蜂鸣器提示音。
- **三路灯光控制**：分别控制三组舵机，模拟宿舍灯的开关。
- **云端重启与配网重置**：支持通过 App 下发指令重启设备或清除 WiFi 配置。

### 🌡️ 环境监测
- DHT11 采集温湿度，并计算体感温度，每 2 秒上报一次。
- 每小时自动获取指定城市（广州 `440100`）的实时天气与风力风向。

### 📶 设备状态监控
- **运行时长**：实时统计并显示设备自启动以来的运行秒数。
- **WiFi 信号强度**：每 5 秒更新一次，App 端以图标形式直观显示。
- **断网检测与重连**：利用 WiFi 事件回调 + LED 指示灯反馈连接状态。

## 🔧 技术栈

| 类别 | 技术选型 |
| :--- | :--- |
| **主控模组** | ESP32-WROOM-32 (Xtensa LX6 双核 @ 240MHz) |
| **RTOS** | FreeRTOS (ESP-IDF 集成) |
| **通信协议** | MQTT over TCP (Blinker 云) |
| **外设驱动** | DHT11 (单总线)、舵机 (PWM)、无源蜂鸣器 (LEDC PWM) |
| **配网方案** | WiFiManager (Web 配网 + AP 模式降级) |
| **开发环境** | VSCode + PlatformIO + Arduino 框架 |
| **版本控制** | Git & GitHub |

## 📁 项目结构

```
SmartDorm_RTOS/
├── platformio.ini      # PlatformIO 工程配置
├── src/
│ ├── main.cpp          # 主程序（含 FreeRTOS 任务定义）
│ └── config.example.h  # 配置文件模板
├── docs/
│ ├── architecture.png  # 系统架构图
│ └── 技术细节.md       # 详细技术复盘
└── README.md
```

## 🚀 快速开始

### 1. 克隆仓库

```bash
git clone https://github.com/23666hh/SmartDorm_RTOS.git
```

### 2. 配置密钥
- 把 `src/config.example.h` 重命名为 `src/config.h`。
- 在 `config.h` 中填入你的 Blinker 设备密钥：

```cpp
#define BLINKER_AUTH "你的密钥"
```

### 3. 编译与烧录
- 使用 VSCode + PlatformIO 打开项目。
- 点击底部状态栏 `✓` 编译，`→` 烧录。
> **注意**：首次上电时，设备会进入 AP 配网模式，请使用手机连接 `ESP32` 热点并配置 WiFi。

## 📊 FreeRTOS 任务设计

| 任务名称        | 功能描述                        | 堆栈大小 | 优先级   | 执行周期 |
| --------------- | ------------------------------- | -------- | -------- | -------- |
| `BlinkerRun`    | MQTT 通信处理（心跳、消息收发） | 4096     | 4 (最高) | 10ms     |
| `WeatherUpdate` | 天气数据轮询与更新              | 4096     | 3        | 60s      |
| `SensorReport`  | 温湿度采集与上报                | 4096     | 2        | 2s       |
| `SignalUpdate`  | WiFi 信号强度更新               | 2048     | 2        | 5s       |
| `RuntimeUpdate` | 设备运行时间更新                | 2048     | 1        | 1s       |

### 优先级设计原则

- `BlinkerRun` **最高**：确保 MQTT 心跳包及时发送，避免云端判定设备离线。
- `WeatherUpdate` **次高**：涉及网络请求，不宜被低频任务长时间阻塞。
- `SensorReport` 与 `SignalUpdate` **中等**：周期性数据采集，对时间抖动不敏感。
- `RuntimeUpdate` **最低**：纯展示性数据，完全无实时性要求。

## 📷 扩展节点：ESP32-CAM 视频监控

本项目还包含两个独立的 **ESP32-CAM** 子节点，与主控共用电源但无数据交互，实现以下功能：
- 定时拍照并保存至 SD 卡，支持循环覆盖存储。
- 提供 HTTP MJPEG 视频流，可通过浏览器实时查看画面。

子节点代码仓库：

[ESP32-CAM 监控节点](https://github.com/23666hh/SmartDorm_CAM)
