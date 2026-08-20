# Environment Monitor Backend

物联网智能环境参数检测平台后端，提供设备注册、环境数据采集、设备看板、AI 建议、AI 自动控制和命令审计闭环。

## 主要能力

- 设备注册、在线状态、离线检测
- 环境参数采集与历史查询
- 设备状态看板（最近 1 小时 / 24 小时）
- AI 建议生成与自动控制执行器
- 命令来源审计（`manual / ai / rule`）

## 文档索引

- 前端联调接口文档：[`docs/frontend-api.md`](docs/frontend-api.md)
- 后端接口汇总表：[`docs/backend-api-summary.md`](docs/backend-api-summary.md)
- MQTT 协议说明：[`docs/mqtt.md`](docs/mqtt.md)
- 硬件接入文档索引：[`docs/hardware/README.md`](docs/hardware/README.md)
- ESP32 设备接入指南：[`docs/hardware/esp32-device.md`](docs/hardware/esp32-device.md)
- STM32 上行/下行接入指南：[`docs/hardware/stm32-uplink-downlink.md`](docs/hardware/stm32-uplink-downlink.md)
- 数据库初始化脚本：[`src/main/resources/sql/schema.sql`](src/main/resources/sql/schema.sql)

## 一键启动

> 以下命令适用于 Windows PowerShell。

### 1. 复制环境变量模板

```powershell
Copy-Item .env.example .env
```

然后打开 `.env`，填入你自己的数据库、MQTT、JWT 和 AI 配置。

### 2. 初始化数据库

如果是全新数据库，先执行：

```sql
source src/main/resources/sql/schema.sql;
```

### 3. 启动后端

```powershell
mvn spring-boot:run
```

可选：先打包再启动

```powershell
mvn clean package -DskipTests
java -jar target/*.jar
```

## 环境变量说明

### 必需环境变量

#### 数据库

- `DB_URL`：MySQL 连接串
- `DB_USERNAME`：数据库用户名
- `DB_PASSWORD`：数据库密码

#### MQTT

- `MQTT_USERNAME`：MQTT 用户名
- `MQTT_PASSWORD`：MQTT 密码
- `MQTT_URL`：MQTT Broker 地址

#### JWT

- `JWT_SECRET`：JWT 签名密钥，建议至少 64 字节随机字符串
- `JWT_EXPIRATION`：JWT 过期时间，单位毫秒，默认 `86400000`

#### AI

- `AI_API_KEY`：通义千问 / DashScope API Key

### 可选环境变量

- `MQTT_SUB_CLIENT_ID`：MQTT 订阅端客户端 ID
- `MQTT_PUB_CLIENT_ID`：MQTT 发布端客户端 ID
- `AI_MODEL`：通义千问模型名，默认 `qwen-plus`

### 说明

- `MQTT_SUB_CLIENT_ID` 和 `MQTT_PUB_CLIENT_ID` 必须互不相同
- 如果是多实例部署，建议给客户端 ID 加上环境或实例编号
- `.env.example` 只是模板文件，不要填写或提交真实密钥

## 目录说明

- `src/main/java`：后端业务代码
- `src/main/resources/application.yml`：运行配置模板
- `src/main/resources/sql`：数据库脚本
- `docs/`：接口文档与 MQTT 协议说明

## 当前功能摘要

- 用户：注册 / 登录 / 查询当前用户 / 更新用户信息
- 设备：创建设备 / 修改 / 删除 / 列表 / 能力查询
- 环境数据：原始历史查询、看板查询、参数平均 / 最大 / 最小值
- AI：通义千问建议生成、自动执行、建议追踪
- 命令：手动下发、命令历史、命令来源追踪

## 注意事项

- `application.yml` 已从环境变量和本地 `.env` 读取配置
- 设备执行器能力默认是：`light`、`fan`、`pump`、`buzzer`
- 命令 ACK 逻辑已预留，但 MQTT ACK 主题尚未正式接入
- `DB_URL`、`MQTT_URL`、`MQTT_USERNAME`、`MQTT_PASSWORD` 请替换为你自己的环境值
