# B 板联调模板：前端下发 ↔ 设备执行 ↔ ACK 回传

> 最后对齐时间：2026-04-15

本文给一份可直接套用的最小模板，适用于双板方案中的 **B 板（control/display）**。

- A 板：采集上报（`register/data/status`）
- B 板：订阅命令并执行执行器，回传 ACK

---

## 1. 端到端链路

1. 前端调用后端接口：`POST /api/command/send`
2. 后端发布 MQTT：`iot/device/{deviceId}/command/{targetBoard}`
3. B 板收到命令，执行执行器
4. B 板回传 ACK：`iot/device/{deviceId}/ack` 或 `iot/device/{deviceId}/{targetBoard}/ack`
5. 后端根据 ACK 更新 `tb_command.status`

---

## 2. Topic 对照

### 2.1 B 板必须订阅

```text
iot/device/{deviceId}/command/control
iot/device/{deviceId}/command/display   # 仅当显示板也要接收命令
```

### 2.2 B 板建议上报

```text
iot/device/{deviceId}/ack
iot/device/{deviceId}/{targetBoard}/ack
```

> 建议优先用 `iot/device/{deviceId}/ack`，实现简单。

---

## 3. 前端下发模板（HTTP）

接口：`POST /api/command/send`

```json
{
  "deviceId": "10001",
  "commandType": "pump",
  "commandValue": "ON",
  "source": "manual",
  "targetBoard": "control"
}
```

字段要求：

- `deviceId`：必须与 B 板使用的 `deviceId` 一致
- `commandType`：以设备档案 `actuators` 为准（常用：`light/fan/pump/buzzer`）
- `commandValue`：建议统一 `ON` / `OFF`
- `targetBoard`：建议控制执行器时固定 `control`

---

## 4. B 板接收命令模板（MQTT Payload）

后端发布到 `.../command/{targetBoard}` 的消息：

```json
{
  "commandId": 123,
  "type": "pump",
  "value": "ON",
  "targetBoard": "control"
}
```

---

## 5. B 板执行与 ACK 模板（伪代码）

```text
on_boot:
  network_connect()
  mqtt_connect(clientId = "10001-control")
  mqtt_subscribe("iot/device/10001/command/control")
  mqtt_subscribe("iot/device/10001/command/display")   # 可选

on_message(topic, payload):
  if topic contains "/command/":
    cmd = parse_json(payload)

    # 1) 先回 accepted（推荐）
    mqtt_publish("iot/device/10001/ack", {
      "commandId": cmd.commandId,
      "result": "accepted",
      "message": "received"
    })

    # 2) 执行硬件动作
    ok = execute_actuator(cmd.type, cmd.value)

    # 3) 回最终结果
    if ok:
      mqtt_publish("iot/device/10001/ack", {
        "commandId": cmd.commandId,
        "result": "done",
        "message": "ok"
      })
    else:
      mqtt_publish("iot/device/10001/ack", {
        "commandId": cmd.commandId,
        "result": "failed",
        "message": "gpio error"
      })
```

---

## 6. ACK 标准模板

### 6.1 已接收（处理中）

```json
{
  "commandId": 123,
  "result": "accepted",
  "message": "received"
}
```

### 6.2 执行成功

```json
{
  "commandId": 123,
  "result": "done",
  "message": "执行成功"
}
```

### 6.3 执行失败

```json
{
  "commandId": 123,
  "result": "failed",
  "message": "继电器未响应"
}
```

`result` 推荐值：`accepted` / `done` / `failed`（`success` 可兼容为 `done`）。

`commandId` 必填；缺失时后端不会更新命令状态。

---

## 7. 后端状态映射（用于前端排查）

- `0`：待发送
- `1`：已发送 / 已受理（收到 `accepted`）
- `2`：执行成功（收到 `done` 或 `success`）
- `3`：执行失败（收到 `failed` 或非法 `result`）

---

## 8. 快速排查清单

### 8.1 前端点了开关但设备无动作

- 确认 `targetBoard` 是否发成了 `control`
- 确认 B 板是否订阅 `iot/device/{deviceId}/command/control`
- 确认 `deviceId` 与数据库设备一致
- 确认 `commandValue` 与固件约定一致（`ON/OFF` 或 `1/0`）

### 8.2 命令状态一直是 `1`

- 说明后端已下发，但设备没回最终 ACK
- 检查 B 板是否发布了包含 `commandId` 的 ACK
- 检查是否只回了 `accepted`，遗漏了最终 `done/failed`

### 8.3 状态 `2` 但硬件没开

- 固件逻辑把命令判定为成功，但 GPIO/继电器映射可能错误
- 检查 `type -> pin`、高低电平反相、驱动电源是否正常

---

## 9. 建议固定约定（避免联调反复）

- 执行板统一使用 `targetBoard=control`
- ACK 统一发到 `iot/device/{deviceId}/ack`
- 执行值统一用大写 `ON/OFF`
- 所有 ACK 都必须带 `commandId`

