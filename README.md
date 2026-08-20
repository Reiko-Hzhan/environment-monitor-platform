# 物联网智能环境参数检测平台

> **IoT Intelligent Environment Monitor Platform**  
> 一个基于 Spring Boot + Vue 3 + ESP32/STM32 的完整物联网环境监测与智能控制系统，支持农业大棚、室内环境、实验室等多种场景。

![Java](https://img.shields.io/badge/Java-17-blue) ![Spring Boot](https://img.shields.io/badge/Spring%20Boot-3.0.5-brightgreen) ![Vue](https://img.shields.io/badge/Vue-3.5-4FC08D) ![MySQL](https://img.shields.io/badge/MySQL-8.0-orange) ![MQTT](https://img.shields.io/badge/MQTT-v3.1.1-009999) ![ESP32](https://img.shields.io/badge/ESP32-Arduino-red) ![STM32](https://img.shields.io/badge/STM32-F103C8T6-blue)

---

## 📋 项目简介

本项目是一个**端到端的物联网环境监测与智能控制平台**，覆盖"感知层 → 传输层 → 平台层 → 应用层"全链路。

| 层级 | 技术方案 | 职责 |
| :--- | :------- | :--- |
| **感知层** | ESP32 / STM32 + 各类传感器 | 采集空气温湿度、CO₂、光照、土壤参数等 13 种环境指标 |
| **传输层** | MQTT 协议 (EMQX Broker) | 设备与云端实时双向通信 |
| **平台层** | Spring Boot 3 + MySQL | 数据存储、设备管理、命令调度、AI 分析 |
| **应用层** | Vue 3 + Element Plus | 可视化看板、远程控制、阈值规则、AI 建议 |

### 🎯 核心能力

- ✅ 多用户多设备管理 — 注册、登录、设备 CRUD、在线检测
- ✅ 13 种环境参数采集 — 空气（温湿度/CO₂/光照/烟雾/火焰）、土壤（温湿度/pH/氮磷钾）
- ✅ 实时看板 — 趋势曲线（1h/24h）、统计摘要（平均/最大/最小）
- ✅ 远程控制 — 手动下发执行器命令（风机/水泵/补光灯/蜂鸣器等）
- ✅ 阈值自动控制 — 传感器超阈值自动触发执行器动作（带冷却防抖）
- ✅ AI 智能建议 — 基于通义千问大模型分析环境数据并生成建议
- ✅ AI 自动执行 — 高置信度建议自动下发控制命令
- ✅ 命令审计追踪 — 完整记录命令来源（`manual` / `ai` / `rule`）与执行链路
- ✅ 双板/单板架构支持 — 采集板与显示控制板可分离部署

---

## 🏗️ 系统架构

### 架构总览

<img src="images/系统架构图.png" alt="系统架构图" width="100%" style="image-rendering: -webkit-optimize-contrast; image-rendering: crisp-edges; image-rendering: pixelated;">

---

## 📁 项目结构

```
environment-monitor-platform/
├── README.md                         # 本文件（项目总文档）
├── 前端开发文档.md / 后端开发文档.md    # 详细设计文档
├── 毕业论文.pdf                       # 毕业论文
├── images/                           # 项目图片
│
├── backend/                          # 后端 — Spring Boot 3 + MyBatis-Plus
│   ├── pom.xml / Dockerfile / docker-compose.yml
│   ├── docs/                         # API 文档、MQTT 规范、硬件接入指南
│   └── src/main/
│       ├── java/.../backend/         # controller(7) / service(8) / entity(6) / mqtt / security
│       └── resources/                # application.yml / schema.sql
│
├── frontend/                         # 前端 — Vue 3 + Vite + Element Plus
│   ├── package.json / vite.config.js
│   └── src/
│       ├── views/                    # 9 个页面（登录/注册/看板/设备/命令/规则/AI/个人/404）
│       ├── services/api.js           # API 封装（18 个接口）
│       ├── stores/                   # 全局状态（appState + theme）
│       ├── components/ / layouts/ / router/ / utils/
│
└── hardware/                         # 硬件固件
    ├── esp32_firmware/
    │   ├── esp32_greenhouse_collector/  # A板（采集板：BH1750/SHTC3/CO₂/土壤）
    │   └── esp32_greenhouse_control/    # B板（显示+控制：继电器/Nextion屏）
    └── stm32_firmware/STM32/            # STM32 单板一体（DHT11/MQ-2/MQ-135/OLED）
```

---

## 🖥️ 后端 (Backend)

### 技术栈

| 类别 | 技术 | 版本 |
| :--- | :--- | :--- |
| 核心框架 | Spring Boot | 3.0.5 |
| 语言 | Java | 17 |
| 数据库 | MySQL + MyBatis-Plus | 8.0 / 3.5.3.1 |
| 消息队列 | Spring Integration MQTT | - |
| 安全 | JWT (jjwt) | 0.12.6 |
| AI | 通义千问 DashScope API | - |
| 构建 | Maven | - |
| 部署 | Docker / JAR | - |

### REST API 概览

| 模块 | 端点 | 功能 |
| :--- | :--- | :--- |
| **用户** | `POST /api/user/register` | 注册 |
| | `POST /api/user/login` | 登录（返回 JWT） |
| | `GET /api/user/info` | 用户信息 |
| | `PUT /api/user/update` | 更新信息 |
| **设备** | `GET /api/device/list` | 设备列表 |
| | `POST /api/device/create` | 创建设备 |
| | `PUT /api/device/{deviceId}` | 更新设备 |
| | `DELETE /api/device/{deviceId}` | 删除设备 |
| | `GET /api/device/capabilities` | 能力字典 |
| **环境数据** | `GET /api/environment/recent/{deviceId}` | 最近数据 |
| | `GET /api/environment/dashboard/{deviceId}` | 看板数据（1h/24h） |
| **命令** | `POST /api/command/send` | 下发命令 |
| | `GET /api/command/list` | 命令历史 |
| **阈值规则** | `GET /api/threshold-rule/{deviceId}` | 查询规则 |
| | `POST /api/threshold-rule/{deviceId}` | 覆盖保存规则 |
| **AI 建议** | `GET /api/advice/list` | 建议列表 |
| | `POST /api/advice/generate` | 生成建议 |
| | `GET /api/advice/trace/{adviceId}` | 建议追踪 |
| **AI 自动控制** | `POST /api/ai-control/execute/{deviceId}` | AI 分析并自动执行 |

### 数据库设计（6 张表）

| 表 | 说明 | 核心字段 |
| :--- | :--- | :--- |
| `tb_user` | 平台用户 | username, password(MD5), nickname, email, phone |
| `tb_device` | 设备档案 | deviceId, sensors(JSON), actuators(JSON), status, isActive |
| `tb_environment_data` | 环境数据记录 | 13 种参数 + collectTime |
| `tb_command` | 命令记录 | commandType, source(manual/ai/rule), status(0-3) |
| `tb_ai_advice` | AI 建议 | adviceText, userId, deviceId |
| `tb_threshold_rule` | 阈值规则 | sensorKey, operator, threshold, commandType, cooldownSeconds |

### MQTT 主题约定

| 方向 | 主题 | 用途 |
| :--- | :--- | :--- |
| 上行 | `iot/device/{deviceId}/register` | 设备注册 |
| | `iot/device/{deviceId}/data` | 环境数据上报 |
| | `iot/device/{deviceId}/status` | 在线状态 |
| | `iot/device/{deviceId}/ack` | 命令回执 |
| 下行 | `iot/device/{deviceId}/command/{targetBoard}` | 命令下发 |
| 广播 | `iot/device/{deviceId}/telemetry/latest` | 最新快照广播（B 板显示） |

### 快速启动

```bash
# 1. 克隆并进入后端目录
cd backend

# 2. 复制环境变量模板
Copy-Item .env.example .env

# 3. 编辑 .env，填写数据库、MQTT、JWT、AI 配置

# 4. 初始化数据库（新建数据库后执行）
# 执行 src/main/resources/sql/schema.sql

# 5. 启动后端
mvn spring-boot:run

# 或者打包部署
mvn clean package -DskipTests
java -jar target/backend-1.0.0.jar
```
### Docker 部署：

```bash
cd backend
# 构建镜像
docker build -t env-backend .
# 启动容器
docker-compose up -d
```

---

## 🎨 前端 (Frontend)

### 技术栈

| 类别 | 技术 | 说明 |
| :--- | :--- | :--- |
| 核心框架 | Vue 3 | Composition API + `<script setup>` |
| 构建工具 | Vite | 极速开发与构建 |
| 路由 | Vue Router 4 | 嵌套路由 + 导航守卫 |
| UI 库 | Element Plus | 企业级组件库 |
| HTTP | Fetch API | 封装请求拦截器，自动携带 Token |
| 状态管理 | reactive + computed | 轻量级全局状态管理 |

### 功能页面

| 页面 | 路由 | 功能 |
| :--- | :--- | :--- |
| **登录** | `/login` | 用户认证，获取 JWT |
| **注册** | `/register` | 创建新账户 |
| **设备管理** | `/devices` | 设备 CRUD、能力配置、MQTT 主题提示 |
| **环境看板** | `/dashboard` | 实时数据仪表盘、SVG 趋势图、统计摘要（1h/24h） |
| **命令审计** | `/commands` | 执行器快速开关、命令历史追踪 |
| **阈值规则** | `/threshold-rules` | 条件配置（传感器 + 运算符 + 阈值 → 执行器动作 + 冷却） |
| **AI 建议** | `/ai` | AI 建议生成、自动执行、链路追踪 |
| **个人中心** | `/profile` | 信息编辑、退出登录 |

### 页面截图

<img src="images/设备管理页面.png" alt="设备管理页面" width="100%" style="image-rendering: -webkit-optimize-contrast; image-rendering: crisp-edges; image-rendering: pixelated;">

<img src="images/实时数据看板.png" alt="实时数据看板" width="100%" style="image-rendering: -webkit-optimize-contrast; image-rendering: crisp-edges; image-rendering: pixelated;">

<img src="images/命令审计页面.png" alt="命令审计页面" width="100%" style="image-rendering: -webkit-optimize-contrast; image-rendering: crisp-edges; image-rendering: pixelated;">

<img src="images/阈值规则设置页面.png" alt="阈值规则设置页面" width="100%" style="image-rendering: -webkit-optimize-contrast; image-rendering: crisp-edges; image-rendering: pixelated;">

<img src="images/AI建议页面.png" alt="AI建议页面" width="100%" style="image-rendering: -webkit-optimize-contrast; image-rendering: crisp-edges; image-rendering: pixelated;">

### 快速启动

```bash
cd frontend
npm install
npm run dev
```

开发环境默认通过 Vite 代理将 `/api` 转发到 `http://127.0.0.1:8080`，可通过 `VITE_API_TARGET` 环境变量修改。

---

## 🔧 硬件固件 (Hardware)

系统支持**双板分体架构**与**单板一体架构**两种硬件方案。

### 方案一：双板分体架构（农业大棚推荐）

#### A 板（采集板） — ESP32 Collector

负责传感器采集与 MQTT 数据上报。

| 传感器 | 协议 | 引脚 | 采集参数 |
| :----- | :--- | :--- | :------- |
| BH1750 | I2C | SDA18/SCL19 | 光照强度（lux） |
| SHTC3 | I2C | SDA18/SCL19 | 空气温度（℃）、空气湿度（%RH） |
| CO₂ 模块 | UART1 | RX22/TX23 | 二氧化碳浓度（ppm） |
| 土壤传感器 | Modbus RTU (UART2) | RX16/TX17 | 土壤温度、湿度、pH、氮磷钾 |

**工作流程：**
1. 上电 → WiFiManager 配网门户（SSID: `ESP32_Greenhouse_Collector_Config`）
2. 连接 MQTT → 发布 `register` → 周期发布 `data`（5s 间隔）
3. 数据格式：13 种环境参数 JSON 上报

#### B 板（显示控制板） — ESP32 Control

负责屏幕显示、执行器控制与命令响应。

| 硬件 | 引脚/接口 | 用途 |
| :--- | :------- | :--- |
| 继电器 1 | GPIO27 | 风机（Fan） |
| 继电器 2 | GPIO14 | 水泵（Pump） |
| 继电器 3 | GPIO15 | 补光灯（Light） |
| 继电器 4/5 | GPIO13/2 | 备用执行器 |
| Nextion 屏 | Serial2 (9600bps) | 实时数据显示 |

**工作流程：**
1. 订阅 `telemetry/latest` → 刷新 Nextion 屏幕
2. 订阅 `command/control` → 执行继电器动作
3. 回传 ACK（`accepted` → `done/failed`）
4. 内置 NPK 跑马灯显示（氮/磷/钾每 300ms 滚动）
5. 本地阈值自动控制（高温开风机、低湿开水泵、高 CO₂ 开补光灯）

### 方案二：单板一体架构（室内环境推荐）

**STM32F103C8 + ESP8266 (AT 指令)**

| 传感器 | 采集参数 |
| :----- | :------- |
| DHT11 | 温度、湿度 |
| MQ-2 | 烟雾浓度 |
| MQ-135 | 空气质量 |
| 红外火焰传感器 | 火焰检测（0/1） |

- 4 行 OLED 实时显示
- 通过 ESP8266 AT 固件连接 WiFi/MQTT
- 支持远程继电器控制（风机、水泵）
- Keil MDK 工程编译

<img src="images/硬件架构图.png" alt="硬件架构图" width="100%" style="image-rendering: -webkit-optimize-contrast; image-rendering: crisp-edges; image-rendering: pixelated;">

<img src="images/硬件原理图.png" alt="硬件原理图" width="100%" style="image-rendering: -webkit-optimize-contrast; image-rendering: crisp-edges; image-rendering: pixelated;">

<img src="images/PCB.png" alt="PCB" width="100%" style="image-rendering: -webkit-optimize-contrast; image-rendering: crisp-edges; image-rendering: pixelated;" >

<img src="images/硬件连接图.png" alt="硬件连接图" width="100%" style="image-rendering: -webkit-optimize-contrast; image-rendering: crisp-edges; image-rendering: pixelated;">

### 固件开发环境

#### ESP32 固件

| 工具 | 说明 |
| :--- | :--- |
| 框架 | PlatformIO + Arduino |
| 核心库 | PubSubClient, WiFiManager, ArduinoJson |
| 传感器库 | BH1750, Adafruit SHTC3, RTClib |

```bash
# A 板固件路径
hardware/esp32_firmware/esp32_greenhouse_collector/
# B 板固件路径
hardware/esp32_firmware/esp32_greenhouse_control/
```

使用 VS Code + PlatformIO 插件打开对应目录，编译上传即可。

#### STM32 固件

| 工具 | 说明 |
| :--- | :--- |
| IDE | Keil MDK (µVision) |
| 芯片 | STM32F103C8T6 |
| 工程文件 | `hardware/stm32_firmware/STM32/Project.uvprojx` |

---

## 🚀 端到端联调指南

### 推荐联调顺序

| 步骤 | 操作 | 步骤 | 操作 | 步骤 | 操作 |
| :--: | :--- | :--: | :--- | :--: | :--- |
| 1 | 后端启动 | 2 | MQTT Broker 连接 | 3 | 前端启动 |
| 4 | 前端注册/登录 | 5 | 创建设备 | 6 | 设备注册上线 |
| 7 | 环境数据上报 | 8 | 看板可视化 | 9 | 命令下发 |
| 10 | ACK 回执 | 11 | 阈值自动控制 | 12 | AI 建议生成 |

### 设备联调检查清单

- [ ] MQTT 连接与重连机制正常
- [ ] 设备启动后发布 `register`，后端确认激活
- [ ] 周期性发布 `data`，后端成功入库
- [ ] 发布 `status`，后端在线状态正确切换
- [ ] 订阅 `command/{targetBoard}`，能收到后端下发的命令
- [ ] 执行命令后回传含 `commandId` 的 ACK
- [ ] 双板场景 B 板成功订阅 `telemetry/latest` 并刷新屏幕
- [ ] 断线重连后自动重新订阅命令主题
- [ ] 阈值规则触发自动下发、冷却机制正常
- [ ] AI 建议生成与自动执行链路完整

---

## 🔐 安全机制

- **JWT 鉴权**：除登录/注册外，所有 API 需 Bearer Token
- **用户隔离**：设备 CRUD 仅限本人操作，数据归属校验
- **MD5 密码加密**：用户密码非明文存储
- **命令来源审计**：`manual` / `ai` / `rule` 三源标记，全程追溯
- **环境变量管理**：敏感配置通过 `.env` 文件注入，不硬编码

---

## 🌐 部署架构

前端（Vue 3 SPA）通过 REST API 调用后端（Spring Boot），后端通过 JDBC 读写 MySQL、通过 MQTT 与设备双向通信。所有服务可部署在同一台云服务器上，设备通过 MQTT Broker 接入。

---

## 📚 文档索引

| 文档 | 位置 | 说明 |
| :--- | :--- | :--- |
| **后端接口汇总** | `backend/docs/backend-api-summary.md` | 所有 REST API 详细说明 |
| **前端联调接口** | `backend/docs/frontend-api.md` | 前端调用的接口规范与示例 |
| **MQTT 协议说明** | `backend/docs/mqtt.md` | MQTT 主题、消息格式完整说明 |
| **单板接入指南** | `backend/docs/hardware/single-board-integration.md` | 单板一体硬件接入 |
| **双板接入指南** | `backend/docs/hardware/dual-board-integration.md` | 双板分体硬件接入 |
| **Topic 速查表** | `backend/docs/hardware/device-topic-field-cheatsheet.md` | 一页版 MQTT 主题字段速查 |
| **命令 ACK 模板** | `backend/docs/hardware/b-board-command-ack-template.md` | B 板命令执行与 ACK 回传模板 |
| **前端设计文档** | `前端开发文档.md` | 前端详细设计与组件说明 |
| **后端设计文档** | `后端开发文档.md` | 后端详细设计与架构说明 |
| **数据库脚本** | `backend/src/main/resources/sql/schema.sql` | 完整建表语句 |
| **毕业论文** | `毕业论文.pdf` | 毕业论文 |

---

## 🧪 环境要求

| 组件 | 要求 |
| :--- | :--- |
| **JDK** | 17+ |
| **Maven** | 3.6+ |
| **MySQL** | 8.0+（需 utf8mb4 支持） |
| **Node.js** | 18+ |
| **MQTT Broker** | EMQX / Mosquitto 等 |
| **ESP32** | 开发板 + PlatformIO |
| **STM32** | STM32F103C8 + Keil MDK |

---

## 📄 License

本项目为毕业设计作品，仅供学习参考。

---

> **关键词**：物联网 · 环境监测 · Spring Boot · Vue 3 · ESP32 · STM32 · MQTT · 阈值控制 · AI 建议 · 智能农业
