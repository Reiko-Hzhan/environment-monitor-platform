# 物联网智能环境参数检测平台前端

基于 **Vue 3 + Vite + Element Plus** 的企业后台风格前端，已完成：

- 登录 / 注册
- 设备列表与设备能力展示
- 环境数据看板
- 阈值规则配置与覆盖保存
- AI 建议生成与自动执行
- 命令历史与建议追踪

## 启动方式

```bash
npm install
npm run dev
```

## 后端联调

默认前端请求地址为 `/api`，开发环境通过 `vite.config.js` 的代理转发到 `VITE_API_TARGET`。

如果你的后端地址不同，可在项目根目录新建 `.env.local`：

```bash
VITE_API_TARGET=http://127.0.0.1:8080
```

也可以直接指定前端请求基址（跳过代理）：

```bash
VITE_API_BASE_URL=http://127.0.0.1:8080/api
```

### 数据库地址说明

`gz-cynosdbmysql-grp-1nq2qzzv.sql.tencentcdb.com:28783` 是 MySQL 地址（给后端服务使用），不是前端可直接请求的 HTTP API 地址。

- 前端只需要配置 `VITE_API_TARGET` 或 `VITE_API_BASE_URL`
- 数据库连接信息应在后端服务配置中修改

## 主要接口

- `POST /api/user/login`
- `POST /api/user/register`
- `GET /api/device/list`
- `GET /api/environment/dashboard/{deviceId}`
- `GET /api/threshold-rule/{deviceId}`
- `POST /api/threshold-rule/{deviceId}`
- `POST /api/advice/generate`
- `POST /api/ai-control/execute/{deviceId}`

## 说明

- 登录成功后默认进入 `设备管理`（`/devices`）。
- 阈值配置页面路径为 `阈值规则`（`/threshold-rules`）。
- 登录成功后 token 会自动保存到本地存储。
- 页面内已包含侧边栏导航、顶部状态栏、表格和卡片布局，适合后续继续扩展。
- 构建验证已通过，可直接执行 `npm run build`。
