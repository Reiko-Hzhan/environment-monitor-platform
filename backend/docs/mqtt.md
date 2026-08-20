# MQTT 协议说明

> 最后对齐时间：2026-04-15（基于 `application.yml` 与 MQTT 相关服务实现）

## 1. 总览

MQTT 用于设备端与后端的实时双向通信。

- 设备端：上报 `register/data/status/ack`
- 后端：消费上报主题并发布 `command/{targetBoard}` 与 `telemetry/latest`

## 2. 连接配置

配置来源：`src/main/resources/application.yml`

关键项：

- `spring.mqtt.url`
- `spring.mqtt.username`
- `spring.mqtt.password`
- `spring.mqtt.sub-client-id`
- `spring.mqtt.pub-client-id`
- `spring.mqtt.sub-topics`

当前入站订阅主题（5 个）：

- `iot/device/+/register`
- `iot/device/+/data`
- `iot/device/+/status`
- `iot/device/+/ack`
- `iot/device/+/+/ack`

## 3. Topic 约定

### 3.1 设备注册

```text
iot/device/{deviceId}/register
```

- 后端主要以 topic 中的 `deviceId` 为准
- `payload` 解析失败不阻断激活流程

示例：

```json
{
  "deviceId": "10001",
  "timestamp": "2026-04-07 12:00:00",
  "firmwareVersion": "1.0.0",
  "hardwareVersion": "v1"
}
```

### 3.2 环境数据上报

```text
iot/device/{deviceId}/data
```

- 后端入库到 `tb_environment_data`
- 入库后会触发阈值规则评估
- 入库后会广播 `telemetry/latest`

示例：

```json
{
  "collectTime": "2026-04-07T12:00:00",
  "data": {
    "air_temperature": 26.5,
    "air_humidity": 55.2,
    "co2": 820,
    "air_quality": 92,
    "light_intensity": 1200,
    "smoke": 0,
    "flame": 0,
    "soil_temperature": 24.8,
    "soil_humidity": 41.2,
    "soil_ph": 6.5,
    "soil_nitrogen": 12.3,
    "soil_phosphorus": 8.7,
    "soil_potassium": 9.2
  }
}
```

字段说明：

- `collectTime` 建议 `yyyy-MM-ddTHH:mm:ss` 或 `yyyy-MM-dd HH:mm:ss`
- `data` 字段名使用下划线风格

### 3.3 状态上报

```text
iot/device/{deviceId}/status
```

推荐 payload：

```json
{
  "status": 1
}
```

状态兼容解析（`DeviceServiceImpl.resolveStatus`）：

- JSON：`{"status":1}` 或 `{"online":true}`
- 纯文本：`online/offline`、`true/false`、`1/0`
- 非法值：按在线心跳处理

### 3.4 命令下发（后端 -> 设备）

```text
iot/device/{deviceId}/command/{targetBoard}
```

`targetBoard`：`control` / `display` / `collector`（默认 `control`）。

示例：

```json
{
  "commandId": 123,
  "type": "fan",
  "value": "ON",
  "targetBoard": "control"
}
```

### 3.5 最新快照广播（后端 -> 设备）

```text
iot/device/{deviceId}/telemetry/latest
```

用途：A 板上报 `data` 后，后端将最新 payload 原样广播给 B 板显示端。

## 4. ACK 回执

ACK 主题：

```text
iot/device/{deviceId}/ack
iot/device/{deviceId}/{targetBoard}/ack
```

建议 payload：

```json
{
  "commandId": 123,
  "result": "done",
  "message": "执行成功"
}
```

`result` 映射到 `Command.status`：

- `accepted` -> `1`（已受理）
- `done` -> `2`（成功）
- `success` -> `2`（兼容）
- `failed` -> `3`（失败）
- 其他值 -> `3`

## 5. 后端入站路由

消费入口：`MqttMessageHandler`

- `.../register` -> `DeviceService.handleRegister`
- `.../data` -> `EnvironmentDataService.saveData`
- `.../status` -> `DeviceService.handleStatus`
- `.../ack` 与 `.../{targetBoard}/ack` -> `CommandService.handleCommandAck`

说明：`.../command/...` 为下行主题，不在入站订阅列表。

## 6. 命令来源

命令记录 `source` 支持：

- `manual`：前端手动
- `ai`：AI 自动控制
- `rule`：阈值规则自动触发

## 7. 联调顺序建议

1. 连接 MQTT 并订阅命令主题
2. 上线先发 `register`
3. 周期发 `data`
4. 按需发 `status`
5. 执行命令后回 `accepted`（可选）+ `done/failed`（必需）
6. 双板场景让 B 板订阅 `telemetry/latest`

## 8. 相关文档

- 硬件接入总览：[`hardware/README.md`](hardware/README.md)
- 单板接入：[`hardware/single-board-integration.md`](hardware/single-board-integration.md)
- 双板接入：[`hardware/dual-board-integration.md`](hardware/dual-board-integration.md)
- 速查表：[`hardware/device-topic-field-cheatsheet.md`](hardware/device-topic-field-cheatsheet.md)


