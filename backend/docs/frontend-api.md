# 前端联调接口文档

> 最后对齐时间：2026-04-15（基于当前后端代码）

## 1. 通用约定

### 1.1 基础路径

所有接口统一以 `/api` 开头。

### 1.2 鉴权

仅 `register/login` 免鉴权，其余接口需带 JWT：

```http
Authorization: Bearer <token>
```

### 1.3 返回结构

```json
{
  "code": 200,
  "message": "success",
  "data": {}
}
```

- `code=200`：成功
- `code=500`：业务异常或系统异常

## 2. 用户模块

### 2.1 注册

`POST /api/user/register`

```json
{
  "username": "admin",
  "password": "123456",
  "nickname": "管理员",
  "email": "admin@example.com",
  "phone": "13800000000"
}
```

### 2.2 登录

`POST /api/user/login`

```json
{
  "username": "admin",
  "password": "123456"
}
```

返回 `data` 为 JWT 字符串。

### 2.3 当前用户信息

`GET /api/user/info`

返回字段：`id`、`username`、`nickname`、`email`、`phone`、`createTime`。

### 2.4 更新用户信息

`PUT /api/user/update`

可传字段：`nickname`、`email`、`phone`。

## 3. 设备模块

### 3.1 设备列表

`GET /api/device/list`

返回 `List<DeviceResponse>`，常用字段：

- `deviceId`、`deviceName`、`description`
- `batteryLevel`、`status`（`0` 离线 / `1` 在线）
- `isActive`、`lastSeen`、`createTime`
- `sensors`、`actuators`

### 3.2 创建设备

`POST /api/device/create`

```json
{
  "deviceName": "温室1号",
  "description": "大棚环境监控设备",
  "batteryLevel": 86,
  "sensors": ["air_temperature", "air_humidity", "co2"],
  "actuators": ["fan", "pump", "light"]
}
```

必填：`deviceName`、`sensors`（非空数组）。

### 3.3 更新设备

`PUT /api/device/{deviceId}`

所有字段可选：`deviceName`、`description`、`batteryLevel`、`sensors`、`actuators`。

### 3.4 删除设备

`DELETE /api/device/{deviceId}`

### 3.5 能力字典

`GET /api/device/capabilities`

返回：

- `sensors`：`air_temperature`、`air_humidity`、`co2`、`air_quality`、`light_intensity`、`soil_temperature`、`soil_humidity`、`soil_ph`、`soil_nitrogen`、`soil_phosphorus`、`soil_potassium`、`smoke`、`flame`
- `actuators`：`light`、`fan`、`pump`、`buzzer`、`heater`、`humidifier`、`alarm`、`backup`、`backup_1`、`backup_2`、`backup_3`、`backup_4`

## 4. 环境数据模块

### 4.1 最近环境数据

`GET /api/environment/recent/{deviceId}?limit=20`

- 返回 `List<EnvironmentData>`
- `limit` 默认 `20`

### 4.2 看板数据

`GET /api/environment/dashboard/{deviceId}?range=24h`

- `range` 仅支持 `1h` 或 `24h`
- 返回 `EnvironmentDashboardResponse`

`curveData` 单点字段（驼峰）：`airTemperature`、`airHumidity`、`co2`、`airQuality`、`lightIntensity`、`smoke`、`flame`、`soilTemperature`、`soilHumidity`、`soilPh`、`soilNitrogen`、`soilPhosphorus`、`soilPotassium`。

`stats` 中每个参数包含：`average`、`max`、`min`。

## 5. 命令模块

### 5.1 下发命令

`POST /api/command/send`

```json
{
  "deviceId": "10001",
  "commandType": "fan",
  "commandValue": "ON",
  "source": "manual",
  "targetBoard": "control"
}
```

字段规则：

- `deviceId`、`commandType` 必填
- `commandType` 必须在该设备 `actuators` 中
- `source` 默认 `manual`，只允许 `manual/ai/rule`
- `targetBoard` 默认 `control`，只允许 `control/display/collector`
- `adviceId` 可选（AI 场景可传）

### 5.2 命令历史

`GET /api/command/list?deviceId=10001&limit=20`

- `deviceId` 可选；不传返回当前用户全部设备命令
- `limit` 默认 `20`，后端会收敛到 `1~100`

状态含义：

- `0`：待发送
- `1`：已发送 / 已受理
- `2`：成功（ACK `done` 或 `success`）
- `3`：失败（ACK `failed` 或未知 result）

## 6. AI 建议模块

### 6.1 建议列表

`GET /api/advice/list?deviceId=10001`

`deviceId` 可选。

### 6.2 生成建议

`POST /api/advice/generate?deviceId=10001`

返回 `data` 为建议文本（字符串）。

### 6.3 建议追踪

`GET /api/advice/trace/{adviceId}`

返回：

- `advice`
- `commands`

## 7. AI 自动控制模块

`POST /api/ai-control/execute/{deviceId}`

逻辑：生成建议 -> 校验 `autoExecute`、`confidence`（阈值 `0.80`）、设备执行器支持 -> 满足时自动下发命令（`source=ai`）。

返回 `AiAutoControlResponse`：`advice`、`autoExecuted`、`commandType`、`commandValue`、`confidence`、`message`。

## 8. 阈值自动控制模块

### 8.1 查询规则

`GET /api/threshold-rule/{deviceId}`

返回 `List<ThresholdRuleResponse>`。

### 8.2 覆盖保存规则

`POST /api/threshold-rule/{deviceId}`

```json
{
  "rules": [
    {
      "sensorKey": "air_temperature",
      "operator": "gt",
      "thresholdValue": 32.5,
      "commandType": "fan",
      "commandValue": "ON",
      "targetBoard": "control",
      "enabled": true,
      "cooldownSeconds": 120
    }
  ]
}
```

说明：

- 覆盖保存（先清空后重建）
- `rules` 可传空数组表示清空
- `operator` 支持 `gt/gte/lt/lte`，兼容 `>`、`>=`、`<`、`<=`
- 自动触发命令 `source` 固定 `rule`

## 9. 推荐联调顺序

1. 注册/登录，拿 token
2. 创建设备并确认 `sensors/actuators`
3. 设备侧打通 MQTT `register/data/status/ack`
4. 前端查看 `environment/dashboard`
5. 触发 `command/send` 并观察 `command/list`
6. 配置 `threshold-rule`，验证自动控制
7. 测试 `advice/generate` 与 `ai-control/execute`

## 10. 常见问题

### 10.1 401

- 检查 `Authorization: Bearer <token>`
- 检查 token 是否过期

### 10.2 命令状态长期为 `1`

- 设备通常只回了 `accepted`，未回最终 `done/failed`
- 检查 ACK payload 是否携带正确 `commandId`

### 10.3 看板无数据

- 检查设备是否有 `.../data` 上报
- 检查 `range` 是否为 `1h` 或 `24h`


