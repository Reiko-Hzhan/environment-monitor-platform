# 双板分体接入指南（A 板采集上传 + B 板显示与执行）

> 最后对齐时间：2026-04-15

本文面向农业大棚双板方案：

- **A 板（collector）**：只负责传感器采集与上报
- **B 板（display/control）**：负责屏幕显示与执行器控制

本方案采用“云端解耦”：A/B 不依赖本地串口或总线通信，通过 MQTT 与后端协作。

## 1. 架构与职责

### 1.1 A 板（collector）

- 发布 `register`、`data`、`status`
- 不处理执行器控制逻辑
- 可选订阅 `command/collector`（仅当 collector 侧有特殊命令）

### 1.2 B 板（display/control）

- 订阅 `telemetry/latest`，用于屏幕实时显示
- 订阅 `command/control`、`command/display`
- 执行控制命令并回传 ACK
- 可按需发布 `status`

说明：B 板通常无需发布 `register/data`，核心职责是订阅显示与命令 topic。

### 1.3 后端

- 接收 A 板 `data` 入库后，发布 `telemetry/latest`
- 向 B 板下发 `command/{targetBoard}`
- 处理 ACK 并更新命令状态
- 支持人工 / AI / 阈值规则三种命令来源

## 2. 主题约定

与 `docs/mqtt.md` 保持一致。

### 2.1 A 板上行主题

- `iot/device/{deviceId}/register`
- `iot/device/{deviceId}/data`
- `iot/device/{deviceId}/status`

### 2.2 B 板订阅主题

- `iot/device/{deviceId}/telemetry/latest`
- `iot/device/{deviceId}/command/control`
- `iot/device/{deviceId}/command/display`

### 2.3 ACK 主题（B 板上行）

- `iot/device/{deviceId}/ack`
- `iot/device/{deviceId}/{targetBoard}/ack`

### 2.4 双板 Topic 实例（可直接联调）

假设当前温室逻辑设备编号是 `deviceId=10001`。

A 板（collector）上行示例：

- `iot/device/10001/register`
- `iot/device/10001/data`
- `iot/device/10001/status`

B 板（display/control）订阅示例：

- `iot/device/10001/telemetry/latest`
- `iot/device/10001/command/control`
- `iot/device/10001/command/display`

B 板 ACK 上行示例：

- `iot/device/10001/ack`
- `iot/device/10001/control/ack`

### 2.5 ID 约定与常见疑问

**问题：B 的 ID 要不要“获取 A 的 ID”？**

结论：在当前后端协议下，A/B 需要共享同一个 `deviceId`（表示同一台温室设备）。

- `deviceId`：业务设备标识，决定 topic 路由与数据归属
- MQTT `clientId`：连接标识，A/B 必须不同（例如 `10001-collector`、`10001-control`）
- `targetBoard`：命令路由标识（`collector` / `control` / `display`）

ACK 关联规则：后端使用 `deviceId + commandId` 进行关联，因此 B 板 ACK 必须回传正确 `commandId`。

反例：如果 B 使用 `deviceId=20001`，A 使用 `deviceId=10001`，则 B 订阅不到 `iot/device/10001/telemetry/latest`，命令与 ACK 也无法在同一设备链路正确关联。

## 3. 消息格式

### 3.1 A 板注册

```json
{
  "deviceId": "10001",
  "timestamp": "2026-04-14 10:00:00",
  "firmwareVersion": "1.0.0",
  "hardwareVersion": "collector-v1"
}
```

### 3.2 A 板数据上报

```json
{
  "collectTime": "2026-04-14T10:01:00",
  "data": {
    "air_temperature": 26.5,
    "air_humidity": 55.2,
    "co2": 820,
    "light_intensity": 1200,
    "soil_temperature": 24.8,
    "soil_humidity": 41.2,
    "soil_ph": 6.5,
    "soil_nitrogen": 12.3,
    "soil_phosphorus": 8.7,
    "soil_potassium": 9.2
  }
}
```

### 3.3 B 板接收命令

```json
{
  "commandId": 123,
  "type": "pump",
  "value": "ON",
  "targetBoard": "control"
}
```

### 3.4 B 板 ACK

```json
{
  "commandId": 123,
  "result": "done",
  "message": "执行成功"
}
```

`result` 建议值：`accepted` / `done` / `failed`（`success` 兼容按 `done` 处理）。

建议先回 `accepted`，执行完成后再回 `done/failed`。

## 4. 端到端时序

1. A 板连接 MQTT 并发布 `register`
2. A 板周期发布 `data`
3. 后端入库后发布 `telemetry/latest`
4. B 板订阅 `telemetry/latest` 并刷新屏幕
5. 后端根据人工 / AI / 阈值规则策略向 `command/{targetBoard}` 下发命令
6. B 板执行命令并发布 ACK
7. 后端更新命令状态与审计记录

## 5. 两块板的最小实现建议

### 5.1 A 板主循环（采集上传）

```text
on_boot:
  network_connect()
  mqtt_connect()
  mqtt_publish(register_topic, register_payload)
  mqtt_publish(status_topic, {"status":1})

loop:
  mqtt_loop()
  if collect_interval_elapsed:
    payload = build_sensor_payload()
    mqtt_publish(data_topic, payload)
```

### 5.2 B 板主循环（显示+执行）

```text
on_boot:
  network_connect()
  mqtt_connect()
  mqtt_subscribe("iot/device/{deviceId}/telemetry/latest")
  mqtt_subscribe("iot/device/{deviceId}/command/control")
  mqtt_subscribe("iot/device/{deviceId}/command/display")

on_message(topic, payload):
  if topic endsWith "/telemetry/latest":
    screen_render(payload)
  if topic contains "/command/":
    command = parse(payload)
    mqtt_publish(ack_topic, {"commandId":command.id, "result":"accepted"})
    result = execute_actuator(command.type, command.value)
    mqtt_publish(ack_topic, {"commandId":command.id, "result":result})
```

## 6. 异常与容错

- A 板断线重连后必须恢复数据上报
- B 板断线重连后必须重新订阅 `telemetry/latest` 与命令主题
- B 板应对同一 `commandId` 做幂等保护，避免重复执行
- ACK 发送失败应短重试，避免命令状态长期停留处理中
- B 板重连后应立即恢复命令与 `telemetry/latest` 订阅

## 7. 联调验收清单

- [ ] A 板可发布 `register` / `data` / `status`
- [ ] 后端可发布 `telemetry/latest`
- [ ] B 板可显示最新环境数据
- [ ] B 板可接收 `command/control` 与 `command/display`
- [ ] B 板可执行设备档案内允许的执行器动作
- [ ] B 板可回传带 `commandId` 的 ACK 并驱动命令状态更新

## 8. 适用场景

- 农业大棚分体设备
- A 板安装在采集点、B 板安装在控制柜/显示端
- 需要降低 A/B 本地通信复杂度的部署

