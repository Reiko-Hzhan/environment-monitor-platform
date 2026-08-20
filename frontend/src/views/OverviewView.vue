<script setup>
import { computed, ref, watch } from 'vue'
import { RouterLink } from 'vue-router'
import { ElMessage } from 'element-plus'
import { getDashboard, getRecentEnvironment } from '../services/api'
import { appState, selectedDevice, setSelectedDeviceId } from '../stores/appState'
import { getSensorMeta } from '../utils/capabilityLabels'

const range = ref('24h')
const loading = ref(false)
const dashboard = ref(null)
const recentRows = ref([])
const errorText = ref('')

const stats = computed(() => dashboard.value?.stats || {})
const curve = computed(() => (Array.isArray(dashboard.value?.curveData) ? dashboard.value.curveData : []))
const latest = computed(() => curve.value.at(-1) || recentRows.value[0] || null)
const selectedName = computed(() => selectedDevice.value?.deviceName || '未选择设备')
const selectedStatus = computed(() => (Number(selectedDevice.value?.status) === 1 ? '在线' : '离线'))
const hasDevices = computed(() => appState.devices.length > 0)
const selectedSensorIds = computed(() => normalizeSensorList(selectedDevice.value?.sensors))
const selectedMetricMeta = computed(() => selectedSensorIds.value.map((sensorId) => getSensorMeta(sensorId)).filter(Boolean))

const overviewCards = computed(() => [
  { label: '设备总数', value: appState.devices.length, hint: '已接入平台' },
  { label: '在线设备', value: appState.devices.filter((item) => Number(item.status) === 1).length, hint: '在线统计' },
  { label: '采样条数', value: curve.value.length || recentRows.value.length || 0, hint: '最近数据量' },
  { label: '最后采集', value: latest.value?.collectTime ? formatTime(latest.value.collectTime) : '--', hint: '最后一次上报' },
])

const metricCards = computed(() =>
  selectedMetricMeta.value.map((meta) => ({
    ...meta,
    value: formatMetric(latest.value?.[meta.key], meta.unit),
    stat: stats.value?.[meta.key] || null,
    path: buildPath(curve.value, meta.key),
  })),
)

const tableColumns = computed(() => selectedMetricMeta.value)

watch(
  () => [appState.selectedDeviceId, appState.devices.length, appState.bootstrapping, range.value],
  () => loadData(),
  { immediate: true },
)

async function loadData() {
  if (appState.bootstrapping) return

  if (!hasDevices.value) {
    dashboard.value = null
    recentRows.value = []
    errorText.value = ''
    return
  }

  if (!selectedDevice.value) {
    dashboard.value = null
    recentRows.value = []
    errorText.value = '请先在顶部选择一个设备'
    const firstDevice = appState.devices[0]
    if (firstDevice?.deviceId) {
      setSelectedDeviceId(firstDevice.deviceId)
    }
    return
  }

  loading.value = true
  errorText.value = ''
  try {
    const [dash, recent] = await Promise.all([
      getDashboard(appState.selectedDeviceId, range.value),
      getRecentEnvironment(appState.selectedDeviceId, 20),
    ])
    dashboard.value = dash || null
    recentRows.value = Array.isArray(recent) ? recent : []
  } catch (error) {
    errorText.value = error?.message || '看板加载失败'
    ElMessage.error(errorText.value)
  } finally {
    loading.value = false
  }
}

function formatTime(value) {
  if (!value) return '--'
  const date = new Date(String(value).replace(' ', 'T'))
  if (Number.isNaN(date.getTime())) return String(value)
  return date.toLocaleString('zh-CN', { hour12: false })
}

function formatMetric(value, unit) {
  if (value === undefined || value === null || value === '') return '--'
  const number = Number(value)
  const text = Number.isFinite(number) ? (Math.abs(number) >= 100 ? Math.round(number) : Math.round(number * 100) / 100) : value
  return unit ? `${text}${unit}` : String(text)
}

function normalizeSensorList(value) {
  if (Array.isArray(value)) {
    return value.map((item) => String(item).trim()).filter(Boolean)
  }

  if (typeof value === 'string') {
    return value
      .split(',')
      .map((item) => String(item).trim())
      .filter(Boolean)
  }

  return []
}


function buildPath(list, key, width = 260, height = 80, padding = 8) {
  const values = list.map((item) => Number(item?.[key])).filter((item) => Number.isFinite(item))
  if (!values.length) return ''

  const min = Math.min(...values)
  const max = Math.max(...values)
  const span = max - min || 1
  const step = values.length > 1 ? (width - padding * 2) / (values.length - 1) : 0

  return values
    .map((value, index) => {
      const x = padding + step * index
      const y = padding + (height - padding * 2) - ((value - min) / span) * (height - padding * 2)
      return `${index === 0 ? 'M' : 'L'} ${x.toFixed(1)} ${y.toFixed(1)}`
    })
    .join(' ')
}
</script>

<template>
  <section class="page-stack">
    <div v-if="!hasDevices" class="notice-card">
      <strong>当前还没有设备</strong>
      <p class="muted-copy">请先到设备管理页创建设备，填写可检测参数和执行器件后，才能在这里看到环境看板数据。</p>
      <RouterLink class="back-link" to="/devices">前往创建设备</RouterLink>
    </div>

    <template v-else>
      <div v-if="errorText" class="notice-card">{{ errorText }}</div>

      <div class="hero-banner panel-card">
        <div class="hero-copy-block">
          <p class="eyebrow">环境总览</p>
          <h3>{{ selectedName }}</h3>
          <p class="hero-copy">
            这里展示当前设备的环境趋势、统计值和最近采样数据，支持 1h / 24h 切换并保持桌面端与移动端自适应。
          </p>
          <div class="hero-meta wrap">
            <el-tag :type="selectedDevice ? 'success' : 'info'" effect="light">{{ selectedStatus }}</el-tag>
            <el-tag effect="plain">设备 ID：{{ selectedDevice?.deviceId || '--' }}</el-tag>
            <el-tag effect="plain">采样范围：{{ range }}</el-tag>
          </div>
        </div>

        <div class="hero-panel">
          <el-radio-group v-model="range" size="large">
            <el-radio-button label="1h">1h</el-radio-button>
            <el-radio-button label="24h">24h</el-radio-button>
          </el-radio-group>
          <el-button :loading="loading" plain @click="loadData">刷新看板</el-button>
        </div>
      </div>

      <div class="summary-grid">
        <article v-for="card in overviewCards" :key="card.label" class="stat-card panel-card">
          <span>{{ card.label }}</span>
          <strong>{{ card.value }}</strong>
          <small>{{ card.hint }}</small>
        </article>
      </div>

      <div v-if="selectedMetricMeta.length" class="metric-grid">
        <article v-for="metric in metricCards" :key="metric.key" class="chart-card panel-card">
          <div class="card-head">
            <div>
              <span>{{ metric.label }}</span>
              <strong>{{ metric.value }}</strong>
            </div>
            <el-tag :style="{ background: metric.color, color: '#fff', border: 'none' }">{{ metric.key }}</el-tag>
          </div>

          <svg viewBox="0 0 260 80" class="sparkline" preserveAspectRatio="none">
            <path v-if="metric.path" :d="metric.path" :stroke="metric.color" fill="none" stroke-width="2.5" />
            <text v-else x="14" y="42" class="spark-empty">暂无数据</text>
          </svg>

          <div v-if="metric.stat" class="mini-stats wrap">
            <span>平均 {{ formatMetric(metric.stat.average, metric.unit) }}</span>
            <span>最大 {{ formatMetric(metric.stat.max, metric.unit) }}</span>
            <span>最小 {{ formatMetric(metric.stat.min, metric.unit) }}</span>
          </div>
        </article>
      </div>

      <div v-else class="notice-card">
        <strong>当前设备未配置可检测参数</strong>
        <p class="muted-copy">请先到设备管理页为该设备勾选传感器后，再返回这里查看看板数据。</p>
      </div>

      <article class="panel-card section-card" v-loading="loading">
        <div class="section-head">
          <div>
            <p class="eyebrow">最近环境数据</p>
            <h3>最近 20 条采样记录</h3>
          </div>
          <span class="section-subtitle">最后更新：{{ latest?.collectTime ? formatTime(latest.collectTime) : '--' }}</span>
        </div>

        <el-table v-if="recentRows.length && tableColumns.length" :data="recentRows" stripe border class="data-table" height="360">
          <el-table-column prop="collectTime" label="时间" min-width="170">
            <template #default="scope">{{ formatTime(scope.row.collectTime) }}</template>
          </el-table-column>
          <el-table-column
            v-for="column in tableColumns"
            :key="column.key"
            :prop="column.key"
            :label="column.label"
            :width="column.key === 'co2' ? 100 : 110"
          >
            <template #default="scope">{{ formatMetric(scope.row[column.key], column.unit) }}</template>
          </el-table-column>
        </el-table>

        <el-empty
          v-else
          :description="selectedMetricMeta.length ? '暂无采样数据，请先选择设备或检查后端接口' : '当前设备暂无可展示的传感器数据'"
        />
      </article>
    </template>
  </section>
</template>

