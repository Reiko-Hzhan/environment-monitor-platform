# 后端接口汇总表

> 最后对齐时间：2026-04-15（基于当前 `controller` / `service` 实现）

## 1. 通用说明

- 基础路径：`/api`
- 返回结构：统一为 `Result<T>`，成功 `code=200`，失败 `code=500`
- 鉴权：`/api/user/login`、`/api/user/register` 免鉴权，其他 `/api/**` 需 JWT

```http
Authorization: Bearer <token>
```

## 2. 用户模块

| 方法 | 路径 | 功能 | 鉴权 |
| --- | --- | --- | --- |
| POST | `/api/user/register` | 注册 | 否 |
| POST | `/api/user/login` | 登录并返回 token | 否 |
| GET | `/api/user/info` | 获取当前用户信息 | 是 |
| PUT | `/api/user/update` | 更新当前用户信息 | 是 |

`/api/user/info` 返回字段：`id`、`username`、`nickname`、`email`、`phone`、`createTime`。

## 3. 设备模块

| 方法 | 路径 | 功能 | 鉴权 | 说明 |
| --- | --- | --- | --- | --- |
| GET | `/api/device/list` | 当前用户设备列表 | 是 | 仅返回当前登录用户设备 |
| POST | `/api/device/create` | 创建设备 | 是 | `deviceName`、`sensors` 必填 |
| PUT | `/api/device/{deviceId}` | 更新设备 | 是 | 仅可更新本人设备 |
| DELETE | `/api/device/{deviceId}` | 删除设备 | 是 | 仅可删除本人设备 |
| GET | `/api/device/capabilities` | 获取能力字典 | 是 | 返回 `Constants.CAPABILITIES` |

`DeviceResponse` 字段：`deviceId`、`deviceName`、`description`、`batteryLevel`、`status`、`isActive`、`lastSeen`、`createTime`、`sensors`、`actuators`。

当前能力字典：

- `sensors`：`air_temperature`、`air_humidity`、`co2`、`air_quality`、`light_intensity`、`soil_temperature`、`soil_humidity`、`soil_ph`、`soil_nitrogen`、`soil_phosphorus`、`soil_potassium`、`smoke`、`flame`
- `actuators`：`light`、`fan`、`pump`、`buzzer`、`heater`、`humidifier`、`alarm`、`backup`、`backup_1`、`backup_2`、`backup_3`、`backup_4`

## 4. 环境数据模块

| 方法 | 路径 | 功能 | 鉴权 | 说明 |
| --- | --- | --- | --- | --- |
| GET | `/api/environment/recent/{deviceId}` | 最近环境数据 | 是 | `limit` 默认 `20` |
| GET | `/api/environment/dashboard/{deviceId}` | 看板数据 | 是 | `range` 仅 `1h`/`24h`，默认 `24h` |

说明：`recent` 当前按 `deviceId` 直接查库，未做归属校验；`dashboard` 已做归属校验。

## 5. 命令模块

| 方法 | 路径 | 功能 | 鉴权 | 说明 |
| --- | --- | --- | --- | --- |
| POST | `/api/command/send` | 下发命令 | 是 | `deviceId`、`commandType` 必填 |
| GET | `/api/command/list` | 命令历史 | 是 | `limit` 默认 `20`，范围会被收敛到 `1~100` |

`SendCommandRequest` 字段：

- `deviceId`：必填
- `commandType`：必填，且必须在设备 `actuators` 中
- `commandValue`：可选
- `source`：可选，默认 `manual`，仅支持 `manual/ai/rule`
- `adviceId`：可选
- `targetBoard`：可选，默认 `control`，仅支持 `control/display/collector`

`Command.status` 含义：

- `0`：待发送
- `1`：已发送或已受理
- `2`：执行成功
- `3`：执行失败

ACK `result -> status` 映射：

- `accepted` -> `1`
- `done` -> `2`
- `success` -> `2`（兼容旧固件）
- `failed` -> `3`
- 其他未知值 -> `3`

## 6. AI 建议模块

| 方法 | 路径 | 功能 | 鉴权 |
| --- | --- | --- | --- |
| GET | `/api/advice/list` | 建议列表（可按 `deviceId` 过滤） | 是 |
| POST | `/api/advice/generate?deviceId=...` | 生成建议文本 | 是 |
| GET | `/api/advice/trace/{adviceId}` | 查询建议与关联命令链路 | 是 |

## 7. AI 自动控制模块

| 方法 | 路径 | 功能 | 鉴权 | 说明 |
| --- | --- | --- | --- | --- |
| POST | `/api/ai-control/execute/{deviceId}` | 生成建议并尝试自动下发 | 是 | 置信度阈值 `0.80` |

`AiAutoControlResponse`：`advice`、`autoExecuted`、`commandType`、`commandValue`、`confidence`、`message`。

## 8. 阈值自动控制模块

| 方法 | 路径 | 功能 | 鉴权 | 说明 |
| --- | --- | --- | --- | --- |
| GET | `/api/threshold-rule/{deviceId}` | 查询规则 | 是 | 返回 `List<ThresholdRuleResponse>` |
| POST | `/api/threshold-rule/{deviceId}` | 覆盖保存规则 | 是 | 先删后增，支持空数组清空 |

规则约束：

- `sensorKey` 必须在 `Constants.CAPABILITIES.sensors` 且设备已配置
- `commandType` 必须在 `Constants.CAPABILITIES.actuators` 且设备已配置
- `operator` 支持 `gt/gte/lt/lte`（兼容 `>`、`>=`、`<`、`<=`）
- `targetBoard` 默认 `control`，支持 `control/display/collector`
- `cooldownSeconds` 不能小于 `0`

自动触发链路：设备 `data` 入库 -> 评估启用规则 -> 命中且不在冷却期 -> 自动下发 `source=rule` 命令。

## 9. REST 与 MQTT 分工

- REST：用户、设备、历史数据、看板、命令管理、AI 建议、阈值规则
- MQTT：`register/data/status/ack` 上报，`command/{targetBoard}` 下发，`telemetry/latest` 广播

MQTT 细节见：[`mqtt.md`](mqtt.md)
