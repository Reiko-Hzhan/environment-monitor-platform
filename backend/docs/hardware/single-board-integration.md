# 单板一体化接入指南（采集 + 显示 + 执行）

> 最后对齐时间：2026-04-15

本文面向“单块板同时具备采集模块与执行模块”的设备形态，适用于室内环境监测等场景。

该方案特点：

- 一块板完成传感器采集、数据上传、屏幕显示、执行器控制
- 上下行 topic 更集中，固件逻辑简单，联调链路短
- 适合中小规模设备，部署成本较低

## 1. 架构与职责

### 1.1 设备职责

- 采集环境参数（温湿度、CO2、光照等）
- 周期上报环境数据到后端
- 订阅控制命令并驱动执行器（风机、水泵、灯、蜂鸣器）
- 本地屏幕展示实时数据与执行状态
- 命令执行后回传 ACK

### 1.2 后端职责

- 处理 `register` / `data` / `status` / `ack`
- 下发 `command/{targetBoard}` 命令
- 记录命令执行状态与审计信息
- 支持 AI 与阈值规则自动下发（命令来源 `ai` / `rule`）

## 2. 主题约定

与 `docs/mqtt.md` 保持一致。

### 2.1 上行（设备 -> 后端）

- `iot/device/{deviceId}/register`
- `iot/device/{deviceId}/data`
- `iot/device/{deviceId}/status`
- `iot/device/{deviceId}/ack`（推荐）
- `iot/device/{deviceId}/{targetBoard}/ack`（可选）

### 2.2 下行（后端 -> 设备）

- `iot/device/{deviceId}/command/{targetBoard}`

单板方案建议固定订阅：

- `iot/device/{deviceId}/command/control`

如果你的屏幕模块也希望分板卡语义，可额外订阅：

- `iot/device/{deviceId}/command/display`

## 3. 消息格式

### 3.1 注册消息

```json
{
  "deviceId": "30001",
  "timestamp": "2026-04-14 10:00:00",
  "firmwareVersion": "1.0.0",
  "hardwareVersion": "AllInOne-V1"
}
```

### 3.2 环境数据上报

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

### 3.3 状态上报

```json
{
  "status": 1
}
```

- `1`：在线
- `0`：离线

### 3.4 命令消息（下行）

```json
{
  "commandId": 123,
  "type": "fan",
  "value": "ON",
  "targetBoard": "control"
}
```

执行器类型由设备档案 `actuators` 决定，常用值：`light`、`fan`、`pump`、`buzzer`。

### 3.5 ACK 消息（上行）

```json
{
  "commandId": 123,
  "result": "done",
  "message": "执行成功"
}
```

`result` 建议值：

- `accepted`：已接收，处理中
- `done`：执行成功
- `failed`：执行失败
- `success`：旧固件兼容值，后端按 `done` 处理

> ACK 必须带 `commandId`，否则后端会忽略该回执。

## 4. 设备端流程

命令来源说明：

- `manual`：前端手动控制
- `ai`：AI 自动控制
- `rule`：阈值规则命中自动控制

设备端处理命令时无需区分来源，只需执行并回 ACK。

### 4.1 启动流程

1. 连接网络（Wi-Fi/以太网）
2. 建立 MQTT 连接
3. 订阅 `command/control`（可选再订阅 `command/display`）
4. 发布 `register`
5. 发布 `status=1`
6. 进入采集上报与命令处理循环

### 4.2 主循环建议

- 每 5s/10s/60s 周期采集并发布 `data`
- 每 30s~120s 发布一次 `status=1`（或按心跳策略）
- MQTT 回调处理命令并立即回 ACK（至少先回 `accepted`）
- 执行完成后回 `done` / `failed`
- 本地屏幕同步刷新最新数据与执行器状态

建议：`accepted` 可选，但最终 `done/failed` 必须回，否则后台命令会长期停留在状态 `1`。

## 5. 最小伪代码

```text
on_boot:
  network_connect()
  mqtt_connect()
  mqtt_subscribe("iot/device/{deviceId}/command/control")
  mqtt_publish(register_topic, register_payload)
  mqtt_publish(status_topic, {"status":1})

main_loop:
  mqtt_loop()
  if collect_interval_elapsed:
    payload = build_sensor_payload()
    mqtt_publish(data_topic, payload)
    screen_render(payload)

on_command(topic, payload):
  command = parse(payload)
  mqtt_publish(ack_topic, {"commandId":command.id, "result":"accepted"})
  result = execute_actuator(command.type, command.value)
  mqtt_publish(ack_topic, {"commandId":command.id, "result":result})
```

## 6. 异常与容错建议

- MQTT 断线后自动重连，并重新订阅命令 topic
- 传感器读取失败时允许部分字段缺失，但保留 `collectTime`
- ACK 发布失败时进行短重试，避免命令状态长期停留处理中
- 执行器控制增加超时和保护逻辑，避免继电器卡死

## 7. 联调验收清单

- [ ] 设备可稳定连接 MQTT
- [ ] 启动后可发布 `register`
- [ ] 可周期性发布 `data` 并入库
- [ ] 可上报 `status`
- [ ] 可收到 `command/control` 并执行
- [ ] 可回传带 `commandId` 的 `ack` 并驱动命令状态更新
- [ ] 屏幕显示数据与执行状态一致

## 8. 适用场景

- 室内环境监测一体机
- 小型农业箱体/种植柜
- 对布线与维护复杂度敏感的项目

