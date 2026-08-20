<script setup>
import { computed, reactive, ref, watch } from 'vue'
import { ElMessage } from 'element-plus'
import { getThresholdRules, saveThresholdRules } from '../services/api'
import { appState } from '../stores/appState'
import { getActuatorLabel, getSensorLabel } from '../utils/capabilityLabels'

const loading = ref(false)
const saving = ref(false)
const showDialog = ref(false)
const editingIndex = ref(-1)
const rows = ref([])

const defaultActuators = ['light', 'fan', 'pump', 'buzzer', 'backup_1', 'backup_2']
const operatorOptions = [
  { value: 'gt', label: '>' },
  { value: 'gte', label: '>=' },
  { value: 'lt', label: '<' },
  { value: 'lte', label: '<=' },
]
const targetBoardOptions = ['control', 'display', 'collector']

const form = reactive({
  sensorKey: '',
  operator: 'gt',
  thresholdValue: undefined,
  commandType: 'fan',
  commandValue: 'ON',
  targetBoard: 'control',
  enabled: true,
  cooldownSeconds: 120,
})

const selectedDevice = computed(() =>
  appState.devices.find((item) => String(item.deviceId) === String(appState.selectedDeviceId)) || null,
)
const hasDevices = computed(() => appState.devices.length > 0)
const selectedDeviceName = computed(() => selectedDevice.value?.deviceName || '未选择设备')

const sensorOptions = computed(() => {
  const merged = [
    ...(Array.isArray(selectedDevice.value?.sensors) ? selectedDevice.value.sensors : []),
    ...(Array.isArray(appState.capabilities?.sensors) ? appState.capabilities.sensors : []),
  ]
  return [...new Set(merged.map((item) => String(item).trim()).filter(Boolean))].map((value) => ({
    value,
    label: getSensorLabel(value),
  }))
})

const actuatorOptions = computed(() => {
  const merged = [
    ...(Array.isArray(selectedDevice.value?.actuators) ? selectedDevice.value.actuators : []),
    ...(Array.isArray(appState.capabilities?.actuators) ? appState.capabilities.actuators : []),
    ...defaultActuators,
  ]
  return [...new Set(merged.map((item) => String(item).trim()).filter(Boolean))].map((value) => ({
    value,
    label: getActuatorLabel(value),
  }))
})

const stats = computed(() => [
  { label: '当前设备', value: selectedDeviceName.value },
  { label: '规则总数', value: rows.value.length },
  { label: '启用规则', value: rows.value.filter((item) => item.enabled).length },
])

watch(
  () => appState.selectedDeviceId,
  () => {
    rows.value = []
    loadRules()
  },
  { immediate: true },
)

function normalizeOperator(value) {
  const operator = String(value || '').trim().toLowerCase()
  const map = {
    '>': 'gt',
    '>=': 'gte',
    '<': 'lt',
    '<=': 'lte',
    gt: 'gt',
    gte: 'gte',
    lt: 'lt',
    lte: 'lte',
  }
  return map[operator] || 'gt'
}

function getOperatorLabel(value) {
  return operatorOptions.find((item) => item.value === normalizeOperator(value))?.label || value || '--'
}

function normalizeRule(rule) {
  return {
    sensorKey: String(rule?.sensorKey || '').trim(),
    operator: normalizeOperator(rule?.operator),
    thresholdValue: Number(rule?.thresholdValue),
    commandType: String(rule?.commandType || '').trim(),
    commandValue: rule?.commandValue === undefined || rule?.commandValue === null ? '' : String(rule.commandValue),
    targetBoard: targetBoardOptions.includes(String(rule?.targetBoard || '').trim()) ? String(rule.targetBoard).trim() : 'control',
    enabled: rule?.enabled === undefined ? true : Boolean(rule.enabled),
    cooldownSeconds: Number(rule?.cooldownSeconds || 0),
    lastTriggeredAt: rule?.lastTriggeredAt || '',
  }
}

function resolveBackupCommandType(commandType) {
  const normalized = String(commandType || '').trim()
  if (normalized && normalized !== 'backup') return normalized

  const backupFallback = actuatorOptions.value.find((item) => /^backup_?\d+$/i.test(String(item.value || '').trim()))?.value
  if (backupFallback) return backupFallback

  return normalized || actuatorOptions.value[0]?.value || 'fan'
}

function resetForm() {
  editingIndex.value = -1
  form.sensorKey = sensorOptions.value[0]?.value || ''
  form.operator = 'gt'
  form.thresholdValue = undefined
  form.commandType = actuatorOptions.value[0]?.value || 'fan'
  form.commandValue = 'ON'
  form.targetBoard = 'control'
  form.enabled = true
  form.cooldownSeconds = 120
}

function openCreateDialog() {
  resetForm()
  showDialog.value = true
}

function editRule(index) {
  const row = rows.value[index]
  if (!row) return
  editingIndex.value = index
  form.sensorKey = row.sensorKey
  form.operator = normalizeOperator(row.operator)
  form.thresholdValue = Number(row.thresholdValue)
  form.commandType = row.commandType
  form.commandValue = row.commandValue
  form.targetBoard = row.targetBoard || 'control'
  form.enabled = Boolean(row.enabled)
  form.cooldownSeconds = Number(row.cooldownSeconds || 0)
  showDialog.value = true
}

function removeRule(index) {
  rows.value.splice(index, 1)
}

function saveRuleToList() {
  if (!form.sensorKey) {
    ElMessage.warning('请选择传感器字段')
    return
  }
  if (!form.commandType) {
    ElMessage.warning('请选择命令类型')
    return
  }
  if (!Number.isFinite(Number(form.thresholdValue))) {
    ElMessage.warning('请输入有效的阈值')
    return
  }

  const item = normalizeRule({
    sensorKey: form.sensorKey,
    operator: form.operator,
    thresholdValue: form.thresholdValue,
    commandType: form.commandType,
    commandValue: form.commandValue,
    targetBoard: form.targetBoard,
    enabled: form.enabled,
    cooldownSeconds: form.cooldownSeconds,
  })

  if (editingIndex.value >= 0) rows.value.splice(editingIndex.value, 1, item)
  else rows.value.push(item)

  showDialog.value = false
}

async function loadRules() {
  if (!appState.selectedDeviceId) {
    rows.value = []
    return
  }

  loading.value = true
  try {
    const data = await getThresholdRules(appState.selectedDeviceId)
    rows.value = Array.isArray(data) ? data.map((item) => normalizeRule(item)) : []
  } catch (error) {
    ElMessage.error(error?.message || '阈值规则加载失败')
  } finally {
    loading.value = false
  }
}

async function submitAll() {
  if (!appState.selectedDeviceId) {
    ElMessage.warning('请先选择设备')
    return
  }

  saving.value = true
  try {
    await saveThresholdRules(
      appState.selectedDeviceId,
      rows.value.map((item) => ({
        sensorKey: item.sensorKey,
        operator: normalizeOperator(item.operator),
        thresholdValue: Number(item.thresholdValue),
        commandType: resolveBackupCommandType(item.commandType),
        commandValue: item.commandValue,
        targetBoard: item.targetBoard || 'control',
        enabled: Boolean(item.enabled),
        cooldownSeconds: Number(item.cooldownSeconds || 0),
      })),
    )
    ElMessage.success('阈值规则已保存')
    await loadRules()
  } catch (error) {
    ElMessage.error(error?.message || '阈值规则保存失败')
  } finally {
    saving.value = false
  }
}
</script>

<template>
  <section class="page-stack">
    <div v-if="!hasDevices" class="notice-card">
      <strong>当前还没有设备</strong>
      <p class="muted-copy">请先到设备管理页面创建设备，然后再为设备配置阈值自动控制规则。</p>
    </div>

    <template v-else>
      <div class="hero-banner panel-card">
        <div class="hero-copy-block">
          <p class="eyebrow">阈值自动控制</p>
          <h3>{{ selectedDeviceName }}</h3>
          <p class="hero-copy">按设备配置传感器阈值，当数据命中条件时后端将自动下发命令（source=rule）。保存方式为覆盖保存。</p>
          <div class="hero-meta wrap">
            <el-tag :type="appState.selectedDeviceId ? 'success' : 'info'" effect="light">设备 ID：{{ appState.selectedDeviceId || '--' }}</el-tag>
            <el-tag effect="plain">规则数：{{ rows.length }}</el-tag>
          </div>
        </div>
        <div class="hero-panel">
          <el-button plain :loading="loading" @click="loadRules">刷新</el-button>
          <el-button type="primary" plain @click="openCreateDialog">新增规则</el-button>
          <el-button type="success" :loading="saving" @click="submitAll">保存规则</el-button>
        </div>
      </div>

      <div class="summary-grid">
        <article v-for="item in stats" :key="item.label" class="stat-card panel-card">
          <span>{{ item.label }}</span>
          <strong>{{ item.value }}</strong>
          <small>阈值中心</small>
        </article>
      </div>

      <article class="panel-card section-card" v-loading="loading">
        <div class="section-head">
          <div>
            <p class="eyebrow">规则列表</p>
            <h3>设备阈值规则</h3>
          </div>
        </div>

        <el-table v-if="rows.length" :data="rows" stripe border class="data-table">
          <el-table-column prop="sensorKey" label="传感器" min-width="140">
            <template #default="scope">{{ getSensorLabel(scope.row.sensorKey) }}</template>
          </el-table-column>
          <el-table-column prop="operator" label="条件" width="90">
            <template #default="scope">{{ getOperatorLabel(scope.row.operator) }}</template>
          </el-table-column>
          <el-table-column prop="thresholdValue" label="阈值" width="100" />
          <el-table-column prop="commandType" label="命令" min-width="120">
            <template #default="scope">{{ getActuatorLabel(scope.row.commandType) }}</template>
          </el-table-column>
          <el-table-column prop="commandValue" label="命令值" width="110" />
          <el-table-column prop="targetBoard" label="目标板卡" width="110" />
          <el-table-column prop="cooldownSeconds" label="冷却(秒)" width="100" />
          <el-table-column label="启用" width="80">
            <template #default="scope">
              <el-tag :type="scope.row.enabled ? 'success' : 'info'" size="small">{{ scope.row.enabled ? '是' : '否' }}</el-tag>
            </template>
          </el-table-column>
          <el-table-column prop="lastTriggeredAt" label="最近触发" min-width="160" />
          <el-table-column label="操作" width="130" fixed="right">
            <template #default="scope">
              <el-button link type="warning" @click="editRule(scope.$index)">编辑</el-button>
              <el-button link type="danger" @click="removeRule(scope.$index)">删除</el-button>
            </template>
          </el-table-column>
        </el-table>

        <el-empty v-else description="当前设备暂无阈值规则，可点击“新增规则”进行配置" />
      </article>
    </template>

    <el-dialog
      v-model="showDialog"
      width="min(760px, calc(100vw - 24px))"
      :title="editingIndex >= 0 ? '编辑阈值规则' : '新增阈值规则'"
      destroy-on-close
      @closed="resetForm"
    >
      <div class="form-grid two-cols">
        <el-form-item label="传感器字段">
          <el-select v-model="form.sensorKey" class="select-wide" filterable>
            <el-option v-for="item in sensorOptions" :key="item.value" :label="item.label" :value="item.value" />
          </el-select>
        </el-form-item>
        <el-form-item label="命令类型">
          <el-select v-model="form.commandType" class="select-wide" filterable>
            <el-option v-for="item in actuatorOptions" :key="item.value" :label="item.label" :value="item.value" />
          </el-select>
        </el-form-item>
      </div>

      <div class="form-grid two-cols">
        <el-form-item label="比较运算">
          <el-select v-model="form.operator" class="select-wide">
            <el-option v-for="item in operatorOptions" :key="item.value" :label="item.label" :value="item.value" />
          </el-select>
        </el-form-item>
        <el-form-item label="阈值">
          <el-input-number v-model="form.thresholdValue" :precision="2" :step="0.5" controls-position="right" class="select-wide" />
        </el-form-item>
      </div>

      <div class="form-grid two-cols">
        <el-form-item label="命令值">
          <el-input v-model="form.commandValue" placeholder="ON / OFF / 数值" />
        </el-form-item>
        <el-form-item label="目标板卡">
          <el-select v-model="form.targetBoard" class="select-wide">
            <el-option v-for="item in targetBoardOptions" :key="item" :label="item" :value="item" />
          </el-select>
        </el-form-item>
      </div>

      <div class="form-grid two-cols">
        <el-form-item label="冷却时间(秒)">
          <el-input-number v-model="form.cooldownSeconds" :min="0" :step="30" controls-position="right" class="select-wide" />
        </el-form-item>
        <el-form-item label="是否启用">
          <el-switch v-model="form.enabled" />
        </el-form-item>
      </div>

      <template #footer>
        <div class="form-actions">
          <el-button @click="showDialog = false">取消</el-button>
          <el-button type="primary" @click="saveRuleToList">保存到列表</el-button>
        </div>
      </template>
    </el-dialog>
  </section>
</template>

