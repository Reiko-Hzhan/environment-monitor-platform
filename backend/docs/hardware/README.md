# 硬件设备接入文档

> 最后对齐时间：2026-04-15（基于当前后端实现与 `docs/mqtt.md`）

## 文档索引

- [单板一体化接入指南（采集 + 显示 + 执行）](single-board-integration.md)
- [双板分体接入指南（A 板采集上传 + B 板显示与执行）](dual-board-integration.md)
- [设备端 Topic 与字段速查表（一页版）](device-topic-field-cheatsheet.md)
- [B 板命令与 ACK 联调模板](b-board-command-ack-template.md)
- [MQTT 协议说明（总协议）](../mqtt.md)

## 对接前确认

- MQTT Broker 地址、账号密码、TLS 策略
- 业务 `deviceId` 规则（同一业务设备建议 A/B 共用 `deviceId`）
- MQTT `clientId` 规划（A/B 必须不同）
- 设备实际 `sensors` / `actuators` 配置（需与后端设备档案一致）
- 命令路由策略（`targetBoard=control/display/collector`）

## 后端当前能力

- 上行：`register`、`data`、`status`、`ack` / `{targetBoard}/ack`
- 下行：`command/{targetBoard}`
- 广播：`telemetry/latest`
- 自动控制：AI 自动执行（`source=ai`）与阈值规则触发（`source=rule`）

## 推荐联调顺序

1. 打通 MQTT 连接与重连
2. 发布 `register`，确认设备激活/在线
3. 周期上报 `data`，确认后端入库
4. 发布 `status`，确认在线状态切换
5. 订阅 `command/{targetBoard}`，验证手动下发
6. 回传 ACK（建议 `accepted` + `done/failed`）
7. 双板场景订阅 `telemetry/latest` 做显示联调

## 说明

- `esp32-device.md` 与 `stm32-uplink-downlink.md` 当前仓库未提供，后续可按芯片平台补充分支实现指南。
