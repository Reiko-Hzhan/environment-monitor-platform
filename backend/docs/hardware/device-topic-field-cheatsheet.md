# 设备端 Topic 与字段速查表（一页版）

> 最后对齐时间：2026-04-15

用于硬件联调时快速查阅。完整说明请看 `docs/mqtt.md`。

## 1. Topic 总览

### 1.1 设备上行（设备 -> 后端）

- `iot/device/{deviceId}/register`
- `iot/device/{deviceId}/data`
- `iot/device/{deviceId}/status`
- `iot/device/{deviceId}/ack`
- `iot/device/{deviceId}/{targetBoard}/ack`

### 1.2 设备下行（后端 -> 设备）

- `iot/device/{deviceId}/command/{targetBoard}`

### 1.3 云端广播（后端 -> B 板显示）

- `iot/device/{deviceId}/telemetry/latest`

## 2. 上行字段速查

### 2.1 `register`

```json
{
  "deviceId": "10001",
  "timestamp": "2026-04-14 10:00:00",
  "firmwareVersion": "1.0.0",
  "hardwareVersion": "v1"
}
```

- 核心识别字段：topic 中的 `deviceId`
- `timestamp` 建议带上，便于日志排障

### 2.2 `data`

```json
{
  "collectTime": "2026-04-14T10:01:00",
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

- `collectTime`：建议 `yyyy-MM-ddTHH:mm:ss` 或 `yyyy-MM-dd HH:mm:ss`
- 字段命名统一下划线风格

### 2.3 `status`

```json
{
  "status": 1
}
```

- `1`：在线
- `0`：离线

兼容值：`{"online":true}`、`online`、`true`、`1`（离线同理）

## 3. 下行命令字段速查

### 3.1 `command/{targetBoard}`

```json
{
  "commandId": 123,
  "type": "fan",
  "value": "ON",
  "targetBoard": "control"
}
```

- `targetBoard`：`control` / `display` / `collector`（默认 `control`）
- `type`：以设备档案 `actuators` 为准（常用：`light/fan/pump/buzzer`）
- `commandId`：ACK 必须回传该值用于状态关联

## 4. ACK 字段速查

```json
{
  "commandId": 123,
  "result": "done",
  "message": "执行成功"
}
```

- 推荐 `result`：`accepted` / `done` / `failed`
- 兼容值：`success`（后端按 `done` 处理）
- 其他未知值会被后端按失败处理（状态 `3`）

## 5. 自动控制来源

- `manual`：前端手动下发
- `ai`：AI 自动控制下发
- `rule`：阈值规则命中自动下发

三种来源都会走同一命令下发与 ACK 状态更新链路。

## 6. 单板/双板订阅建议

### 6.1 单板一体（采集 + 显示 + 执行）

- 订阅 `iot/device/{deviceId}/command/control`
- 需要分屏控制时可加订阅 `.../command/display`

### 6.2 双板分体（A 采集，B 显示与控制）

- A 板发布 `register` / `data` / `status`
- B 板订阅 `.../telemetry/latest` 与 `.../command/{targetBoard}`
- B 板执行后发布 `ack`

## 7. 联调最小检查

- [ ] 连接后先发 `register`
- [ ] 周期发 `data`
- [ ] 按需发 `status`
- [ ] 命令执行后发 `ack`
- [ ] 断线重连后重新订阅命令主题

