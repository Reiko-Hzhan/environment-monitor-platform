<script setup>
import { computed, reactive, ref, watch } from 'vue'
import { ElMessage } from 'element-plus'
import { getCommands, sendCommand } from '../services/api'
import { appState } from '../stores/appState'
import { getActuatorLabel, normalizeCapabilityId } from '../utils/capabilityLabels'

const loading = ref(false)
const rows = ref([])
const switchSending = reactive({})
const actuatorSwitchState = reactive({})
const filter = reactive({
  deviceId: '',
  limit: 20,
})

const ACTUATOR_ALIAS_MAP = {
  fan: 'fan',
  '风扇': 'fan',
  '风机': 'fan',
  pump: 'pump',
  '水泵': 'pump',
  '泵': 'pump',
  light: 'light',
  '补光灯': 'light',
  '灯': 'light',
  lamp: 'light',
  led: 'light',
  fill_light: 'light',
  buzzer: 'buzzer',
  alarm: 'buzzer',
  '蜂鸣器': 'buzzer',
  '报警器': 'buzzer',
}

const deviceName = computed(() => {
  const device = appState.devices.find((item) => String(item.deviceId) === String(appState.selectedDeviceId))
  return device?.deviceName || '未选择设备'
})
const commandStats = computed(() => [
  { label: '当前设备', value: deviceName.value },
  { label: '历史条数', value: rows.value.length },
  { label: '执行器数量', value: commandTypeOptions.value.length },
])
const selectedDeviceActuators = computed(() => {
  const selectedDevice = appState.devices.find((item) => String(item.deviceId) === String(appState.selectedDeviceId))
  const raw = Array.isArray(selectedDevice?.actuators)
    ? selectedDevice.actuators
    : Array.isArray(selectedDevice?.actuatorList)
      ? selectedDevice.actuatorList
      : []

  return [...new Set(raw.map((item) => normalizeActuatorType(item)).filter(Boolean))]
})

const commandTypeOptions = computed(() =>
  selectedDeviceActuators.value.map((value) => ({
    value,
    label: getActuatorLabel(value),
  })),
)
const hasActuators = computed(() => commandTypeOptions.value.length > 0)

function formatCommandTypeLabel(value) {
  return getActuatorLabel(value)
}

function normalizeActuatorType(value) {
  const normalized = normalizeCapabilityId(value)
  return ACTUATOR_ALIAS_MAP[normalized] || normalized
}

function parseCommandValueToSwitch(value) {
  const text = String(value || '').trim().toUpperCase()
  if (!text) return null
  if (['ON', '1', 'TRUE', 'OPEN', 'START'].includes(text)) return true
  if (['OFF', '0', 'FALSE', 'CLOSE', 'STOP'].includes(text)) return false
  return null
}

function ensureSwitchStateKeys() {
  const validKeys = new Set(commandTypeOptions.value.map((item) => item.value))

  commandTypeOptions.value.forEach((item) => {
    if (!(item.value in actuatorSwitchState)) actuatorSwitchState[item.value] = false
    if (!(item.value in switchSending)) switchSending[item.value] = false
  })

  Object.keys(actuatorSwitchState).forEach((key) => {
    if (!validKeys.has(key)) delete actuatorSwitchState[key]
  })
  Object.keys(switchSending).forEach((key) => {
    if (!validKeys.has(key)) delete switchSending[key]
  })
}

function syncSwitchStateFromRows() {
  ensureSwitchStateKeys()

  commandTypeOptions.value.forEach((item) => {
    const matched = rows.value.find((row) => normalizeActuatorType(row?.commandType) === item.value)
    const parsed = parseCommandValueToSwitch(matched?.commandValue)
    if (parsed !== null) actuatorSwitchState[item.value] = parsed
  })
}

watch(
  () => appState.selectedDeviceId,
  () => {
    filter.deviceId = appState.selectedDeviceId
    loadRows()
  },
  { immediate: true },
)

watch(
  () => commandTypeOptions.value,
  () => {
    syncSwitchStateFromRows()
  },
  { deep: true, immediate: true },
)

async function loadRows() {
  loading.value = true
  try {
    const data = await getCommands({
      deviceId: filter.deviceId || undefined,
      limit: filter.limit,
    })
    rows.value = Array.isArray(data) ? data : []
    syncSwitchStateFromRows()
  } catch (error) {
    ElMessage.error(error?.message || '命令历史加载失败')
  } finally {
    loading.value = false
  }
}

async function handleActuatorToggle(commandType, enabled) {
  const normalizedType = normalizeActuatorType(commandType)

  if (!commandTypeOptions.value.some((item) => item.value === normalizedType)) {
    ElMessage.warning('当前设备不支持该执行器')
    actuatorSwitchState[normalizedType] = !enabled
    return
  }

  if (!appState.selectedDeviceId) {
    ElMessage.warning('请先选择设备')
    actuatorSwitchState[normalizedType] = !enabled
    return
  }

  if (switchSending[normalizedType]) return

  switchSending[normalizedType] = true
  try {
    await sendCommand({
      deviceId: appState.selectedDeviceId,
      commandType: normalizedType,
      commandValue: enabled ? 'ON' : 'OFF',
      source: 'manual',
      targetBoard: 'control',
    })
    ElMessage.success(`${getActuatorLabel(normalizedType)}已${enabled ? '开启' : '关闭'}`)
    await loadRows()
  } catch (error) {
    actuatorSwitchState[normalizedType] = !enabled
    ElMessage.error(error?.message || '开关执行失败')
  } finally {
    switchSending[normalizedType] = false
  }
}

</script>

<template>
  <section class="page-stack">
    <div class="hero-banner panel-card">
      <div class="hero-copy-block">
        <p class="eyebrow">命令控制</p>
        <h3>{{ deviceName }}</h3>
        <p class="hero-copy">在这里向设备下发控制命令并查看历史审计记录，支持 manual / ai / rule 三种来源标记。</p>
        <div class="hero-meta wrap">
          <el-tag type="success" effect="light">当前设备：{{ appState.selectedDeviceId || '--' }}</el-tag>
          <el-tag effect="plain">审计记录：{{ rows.length }}</el-tag>
        </div>
      </div>

      <div class="hero-panel">
        <el-button plain @click="loadRows">刷新历史</el-button>
      </div>
    </div>

    <div class="summary-grid">
      <article v-for="item in commandStats" :key="item.label" class="stat-card panel-card">
        <span>{{ item.label }}</span>
        <strong>{{ item.value }}</strong>
        <small>命令中心</small>
      </article>
    </div>

    <div class="console-grid commands-console-grid">
      <article v-if="hasActuators" class="panel-card section-card">
        <div class="section-head">
          <div>
            <p class="eyebrow">执行器开关</p>
            <h3>一键匹配执行器开关</h3>
          </div>
        </div>

        <div v-if="commandTypeOptions.length" class="quick-switch-grid">
          <article v-for="item in commandTypeOptions" :key="item.value" class="switch-item">
            <div class="switch-meta">
              <strong>{{ item.label }}</strong>
              <small>{{ item.value }}</small>
            </div>
            <div class="tag-row" style="align-items: center;">
              <el-tag :type="actuatorSwitchState[item.value] ? 'success' : 'info'" size="small">
                {{ actuatorSwitchState[item.value] ? '开启' : '关闭' }}
              </el-tag>
              <el-switch
                v-model="actuatorSwitchState[item.value]"
                :loading="switchSending[item.value]"
                :disabled="!appState.selectedDeviceId"
                inline-prompt
                active-text="ON"
                inactive-text="OFF"
                @change="(value) => handleActuatorToggle(item.value, value)"
              />
            </div>
          </article>
        </div>

        <el-empty v-else description="当前设备暂无可控制执行器" />
      </article>

      <article class="panel-card section-card">
        <div class="section-head">
          <div>
            <p class="eyebrow">历史记录</p>
            <h3>命令审计</h3>
          </div>
          <div class="history-tools">
            <el-select v-model="filter.deviceId" placeholder="按设备过滤" clearable filterable class="device-filter">
              <el-option
                v-for="device in appState.devices"
                :key="device.deviceId"
                :label="`${device.deviceName || '未命名设备'} · ${device.deviceId}`"
                :value="String(device.deviceId)"
              />
            </el-select>
            <el-input-number v-model="filter.limit" :min="1" :max="100" controls-position="right" />
            <el-button type="primary" plain @click="loadRows">查询</el-button>
          </div>
        </div>

        <el-table v-if="rows.length" :data="rows" stripe border class="data-table" v-loading="loading">
          <el-table-column prop="commandId" label="ID" width="90" />
          <el-table-column prop="deviceId" label="设备 ID" width="110" />
          <el-table-column prop="commandType" label="类型" width="110">
            <template #default="scope">{{ formatCommandTypeLabel(scope.row.commandType) }}</template>
          </el-table-column>
          <el-table-column prop="commandValue" label="值" width="100" />
          <el-table-column prop="source" label="来源" width="95">
            <template #default="scope">
              <el-tag size="small" effect="plain">{{ scope.row.source || 'manual' }}</el-tag>
            </template>
          </el-table-column>
          <el-table-column prop="status" label="状态" width="100">
            <template #default="scope">
              <el-tag :type="Number(scope.row.status) === 1 ? 'success' : 'info'" size="small">
                {{ scope.row.status || '未知' }}
              </el-tag>
            </template>
          </el-table-column>
          <el-table-column prop="sendTime" label="发送时间" min-width="160" />
          <el-table-column prop="resultMessage" label="结果" min-width="220" />
        </el-table>

        <el-empty v-else description="暂无命令记录，可先下发一条指令" />
      </article>
    </div>
  </section>
</template>

<style scoped>
.quick-switch-grid {
  display: grid;
  grid-template-columns: repeat(2, minmax(0, 1fr));
  gap: 12px;
}

.commands-console-grid {
  grid-template-columns: 1fr;
}

.switch-item {
  display: flex;
  align-items: center;
  justify-content: space-between;
  gap: 12px;
  padding: 12px 14px;
  border: 1px solid var(--border);
  border-radius: 12px;
  background: var(--surface);
}

.switch-meta {
  min-width: 0;
}

.switch-meta strong {
  display: block;
}

.switch-meta small {
  color: var(--text-sub);
}

@media (max-width: 960px) {
  .quick-switch-grid {
    grid-template-columns: 1fr;
  }
}
</style>

