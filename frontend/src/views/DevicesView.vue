<script setup>
import { computed, onMounted, reactive, ref, watch } from 'vue'
import { ElMessage, ElMessageBox } from 'element-plus'
import { QuestionFilled } from '@element-plus/icons-vue'
import { createDevice, deleteDevice, updateDevice } from '../services/api'
import { appState, bootstrapSession, selectedDevice, setSelectedDeviceId } from '../stores/appState'
import { getActuatorLabel, getSensorLabel } from '../utils/capabilityLabels'

const loading = ref(false)
const saving = ref(false)
const editingId = ref('')
const filterText = ref('')
const showGuideDialog = ref(false)
const showDeviceDialog = ref(false)

const deviceGuide = {
  eyebrow: '设备先创建，再进入管理',
  title: '按硬件能力建立设备档案',
  description:
    '每台硬件先创建独立设备 ID，再绑定可检测参数与执行器件。WiFi 配置时请把设备 ID 一并保存到硬件内存里，MQTT 也按 ID 订阅独立主题，避免多设备冲突。',
}

const defaultSensors = [
  'air_temperature',
  'air_humidity',
  'co2',
  'air_quality',
  'light_intensity',
  'smoke',
  'flame',
  'soil_temperature',
  'soil_humidity',
  'soil_ph',
  'soil_nitrogen',
  'soil_phosphorus',
  'soil_potassium',
]
const defaultActuators = ['light', 'fan', 'pump', 'buzzer', 'backup_1', 'backup_2']

const form = reactive({
  deviceName: '',
  description: '',
  selectedSensors: [],
  selectedActuators: [],
})

const sensorOptions = computed(() =>
  normalizeList(appState.capabilities?.sensors, defaultSensors).map((item) => ({
    value: item,
    label: getSensorLabel(item),
  })),
)
const actuatorOptions = computed(() => {
  const merged = [
    ...(Array.isArray(appState.capabilities?.actuators) ? appState.capabilities.actuators : []),
    ...defaultActuators,
  ]

  return [...new Set(merged.map((item) => String(item).trim()).filter(Boolean))].map((item) => ({
    value: item,
    label: getActuatorLabel(item),
  }))
})

const filteredDevices = computed(() => {
  const keyword = filterText.value.trim().toLowerCase()
  if (!keyword) return appState.devices
  return appState.devices.filter((item) => {
    const text = [item.deviceName, item.description, item.deviceId].join(' ').toLowerCase()
    return text.includes(keyword)
  })
})

const deviceStats = computed(() => [
  { label: '设备总数', value: appState.devices.length },
  { label: '在线数量', value: appState.devices.filter((item) => Number(item.status) === 1).length },
  { label: '当前选中', value: selectedDevice.value?.deviceName || '未选择' },
])

const displayDevices = computed(() => filteredDevices.value.map((item) => normalizeDevice(item)))

onMounted(() => {
  resetForm()
})

watch(
  () => appState.devices,
  () => {
    if (!editingId.value) resetForm()
  },
)

function normalizeList(value, fallback = []) {
  const list = Array.isArray(value) ? value.map((item) => String(item).trim()).filter(Boolean) : []
  return list.length ? list : [...fallback]
}

function normalizeSelection(value) {
  return Array.isArray(value) ? value.map((item) => String(item).trim()).filter(Boolean) : []
}

function formatSensorLabel(value) {
  return getSensorLabel(value)
}

function formatActuatorLabel(value) {
  return getActuatorLabel(value)
}

function getDeviceSensors(device) {
  return normalizeList(device?.sensors)
}

function getDeviceActuators(device) {
  return normalizeList(device?.actuators)
}

function hasDeviceCapabilities(device) {
  return getDeviceSensors(device).length > 0 || getDeviceActuators(device).length > 0
}

function isDeviceOnline(device) {
  return Number(device?.status) === 1
}

function isDeviceActivated(device) {
  if (typeof device?.activated === 'boolean') return device.activated
  if (typeof device?.isActivated === 'boolean') return device.isActivated
  if (typeof device?.isActive === 'boolean') return device.isActive
  if (device?.active !== undefined) return Number(device.active) === 1
  if (device?.isActive !== undefined) return Number(device.isActive) === 1
  return Number(device?.status) === 1
}

function getRecommendedTopics(device) {
  const deviceId = device?.deviceId
  if (!deviceId) return []

  const prefix = `iot/device/${deviceId}`
  return [
    { label: '设备注册', value: `${prefix}/register` },
    { label: '环境数据上报', value: `${prefix}/data` },
    { label: '状态上报', value: `${prefix}/status` },
    { label: '命令下发', value: `${prefix}/command` },
  ]
}

function normalizeDevice(device, payload = {}) {
  if (!device || typeof device !== 'object') {
    return {
      ...payload,
      deviceId: payload.deviceId || '',
    }
  }

  return {
    ...payload,
    ...device,
    deviceId: device.deviceId || device.id || payload.deviceId || '',
    deviceName: device.deviceName || device.name || payload.deviceName || '',
    description: device.description || payload.description || '',
    sensors: normalizeList(device.sensors || device.sensorList || payload.sensors),
    actuators: normalizeList(device.actuators || device.actuatorList || payload.actuators),
  }
}

function resetForm() {
  editingId.value = ''
  form.deviceName = ''
  form.description = ''
  form.selectedSensors = []
  form.selectedActuators = []
  showDeviceDialog.value = false
}

function openCreateDialog() {
  editingId.value = ''
  form.deviceName = ''
  form.description = ''
  form.selectedSensors = []
  form.selectedActuators = []
  showDeviceDialog.value = true
}

function isDuplicateDeviceName(name) {
  const keyword = String(name || '').trim().toLowerCase()
  if (!keyword) return false

  return appState.devices.some((item) => {
    const sameName = String(item?.deviceName || '').trim().toLowerCase() === keyword
    if (!sameName) return false
    if (!editingId.value) return true
    return String(item?.deviceId) !== String(editingId.value)
  })
}

function editDevice(device) {
  editingId.value = String(device.deviceId)
  form.deviceName = device.deviceName || ''
  form.description = device.description || ''
  form.selectedSensors = normalizeSelection(device.sensors)
  form.selectedActuators = normalizeSelection(device.actuators)
  showDeviceDialog.value = true
}

async function submitForm() {
  if (saving.value) return

  const normalizedName = form.deviceName.trim()
  if (!normalizedName) {
    ElMessage.warning('请输入设备名称')
    return
  }

  if (isDuplicateDeviceName(normalizedName)) {
    ElMessage.warning('设备名称已存在，请使用其他名称')
    return
  }

  if (!form.selectedSensors.length && !form.selectedActuators.length) {
    ElMessage.warning('请至少选择 1 项能力（传感器或执行器）')
    return
  }

  saving.value = true
  try {
    const payload = {
      deviceName: normalizedName,
      description: form.description.trim(),
      sensors: [...new Set(form.selectedSensors)],
      actuators: [...new Set(form.selectedActuators)],
    }

    const response = editingId.value
      ? await updateDevice(editingId.value, payload)
      : await createDevice(payload)

    const deviceInfo = normalizeDevice(response, payload)

    await bootstrapSession()

    if (deviceInfo.deviceId) {
      setSelectedDeviceId(deviceInfo.deviceId)
    }

    ElMessage.success(editingId.value ? `设备更新成功：${deviceInfo.deviceName || deviceInfo.deviceId}` : `设备创建成功：${deviceInfo.deviceName || deviceInfo.deviceId}`)

    resetForm()
  } catch (error) {
    const rawMessage = String(error?.message || '')
    if (rawMessage.includes('系统繁忙')) {
      ElMessage.error(editingId.value ? '更新失败：服务暂时不可用，请稍后重试' : '创建失败：请检查设备名称是否重复后重试')
    } else {
      ElMessage.error(rawMessage || '保存失败')
    }
  } finally {
    saving.value = false
  }
}

async function removeDevice(device) {
  try {
    await ElMessageBox.confirm(`确认删除设备「${device.deviceName || device.deviceId}」吗？`, '提示', {
      confirmButtonText: '删除',
      cancelButtonText: '取消',
      type: 'warning',
    })
  } catch {
    return
  }

  try {
    loading.value = true
    await deleteDevice(device.deviceId)
    ElMessage.success('设备已删除')
    if (String(selectedDevice.value?.deviceId) === String(device.deviceId)) {
      setSelectedDeviceId('')
    }
    await bootstrapSession()
  } catch (error) {
    ElMessage.error(error?.message || '删除失败')
  } finally {
    loading.value = false
  }
}
</script>

<template>
  <section class="page-stack">
    <div class="summary-grid">
      <article v-for="item in deviceStats" :key="item.label" class="stat-card panel-card">
        <span>{{ item.label }}</span>
        <strong>{{ item.value }}</strong>
        <small>平台实时同步</small>
      </article>
    </div>

    <div v-if="!appState.devices.length" class="notice-card">
      <div class="notice-head">
        <strong>当前还没有设备</strong>
        <el-button class="help-circle-btn" circle plain :icon="QuestionFilled" @click="showGuideDialog = true" />
      </div>
      <p class="muted-copy">请先创建第一台设备，创建成功后前端才会显示设备管理列表、ID、能力和推荐 MQTT 主题。</p>
      <div class="form-actions">
        <el-button type="primary" @click="openCreateDialog">创建设备</el-button>
      </div>
    </div>

    <el-dialog v-model="showGuideDialog" width="min(560px, calc(100vw - 24px))" title="设备创建提示" destroy-on-close>
      <div class="guide-dialog-copy">
        <p class="eyebrow">{{ deviceGuide.eyebrow }}</p>
        <h4>{{ deviceGuide.title }}</h4>
        <p class="muted-copy">{{ deviceGuide.description }}</p>
      </div>
    </el-dialog>


    <div class="device-grid">
      <article class="panel-card section-card device-grid-main">
        <div class="section-head">
          <div>
            <p class="eyebrow device-list-title">设备详情与列表</p>
          </div>
          <div class="device-list-tools">
            <el-input v-model="filterText" placeholder="搜索设备名称 / 描述 / ID" class="search-input" clearable />
            <el-button type="primary" @click="openCreateDialog">创建设备</el-button>
          </div>
        </div>

        <div v-if="displayDevices.length" class="device-preview-grid">
          <article v-for="device in displayDevices" :key="device.deviceId || device.deviceName" class="device-preview-card">
            <div class="device-preview-head">
              <div class="device-preview-meta">
                <h3 class="device-preview-title">{{ device.deviceName || '未命名设备' }}</h3>
                <el-tag class="device-preview-id-tag" :type="isDeviceOnline(device) ? 'success' : 'info'" effect="light">
                  ID：{{ device.deviceId || '--' }}
                </el-tag>
              </div>
              <div class="device-id-tools">
                <el-tag :type="isDeviceActivated(device) ? 'success' : 'info'" effect="light">
                  {{ isDeviceActivated(device) ? '已激活' : '未激活' }}
                </el-tag>
                <el-popover placement="bottom-end" :width="420" trigger="click">
                  <template #reference>
                    <el-button class="help-circle-btn device-info-popover-btn" circle plain :icon="QuestionFilled" />
                  </template>
                  <div class="device-help-popover">
                    <div class="device-help-section">
                      <p class="muted-copy">前端根据设备 ID 切换管理对象，硬件也应按相同 ID 订阅主题，避免多个节点同时写入同一通道。</p>
                    </div>
                    <div v-if="getRecommendedTopics(device).length" class="device-help-section">
                      <div class="tag-row topic-list-vertical">
                        <el-tag v-for="item in getRecommendedTopics(device)" :key="item.label" effect="light" type="success">
                          {{ item.label }}：{{ item.value }}
                        </el-tag>
                      </div>
                    </div>
                  </div>
                </el-popover>
              </div>
            </div>

            <div v-if="hasDeviceCapabilities(device)" class="device-detail-cards">
              <article v-if="getDeviceSensors(device).length" class="profile-info">
                <span>传感器数量</span>
                <strong>{{ getDeviceSensors(device).length }}</strong>
              </article>
              <article v-if="getDeviceActuators(device).length" class="profile-info">
                <span>执行器数量</span>
                <strong>{{ getDeviceActuators(device).length }}</strong>
              </article>
            </div>

            <div v-if="hasDeviceCapabilities(device)" class="capability-grid">
              <div v-if="getDeviceSensors(device).length">
                <p class="eyebrow">传感器</p>
                <div class="tag-row wrap">
                  <el-tag v-for="item in getDeviceSensors(device)" :key="item" size="small" effect="plain">{{ formatSensorLabel(item) }}</el-tag>
                </div>
              </div>
              <div v-if="getDeviceActuators(device).length">
                <p class="eyebrow">执行器</p>
                <div class="tag-row wrap">
                  <el-tag v-for="item in getDeviceActuators(device)" :key="item" size="small" effect="plain">{{ formatActuatorLabel(item) }}</el-tag>
                </div>
              </div>
            </div>

            <div class="device-preview-actions">
              <el-button class="full-width" type="primary" plain :disabled="loading" @click="editDevice(device)">
                修改设备
              </el-button>
              <el-button class="full-width" type="danger" plain :loading="loading" @click="removeDevice(device)">
                删除设备
              </el-button>
            </div>
          </article>
        </div>

        <el-table v-if="filteredDevices.length" :data="filteredDevices" stripe border class="data-table" v-loading="loading">
          <el-table-column prop="deviceId" label="设备 ID" width="120" />
          <el-table-column prop="deviceName" label="设备名称" min-width="160" />
          <el-table-column prop="description" label="描述" min-width="220" />
          <el-table-column prop="status" label="状态" width="90">
            <template #default="scope">
              <el-tag :type="Number(scope.row.status) === 1 ? 'success' : 'info'" size="small">
                {{ Number(scope.row.status) === 1 ? '在线' : '离线' }}
              </el-tag>
            </template>
          </el-table-column>
          <el-table-column label="操作" width="220" fixed="right">
            <template #default="scope">
              <div class="row-actions wrap">
                <el-button link type="primary" @click="setSelectedDeviceId(scope.row.deviceId)">选中</el-button>
                <el-button link type="warning" @click="editDevice(scope.row)">编辑</el-button>
                <el-button link type="danger" @click="removeDevice(scope.row)">删除</el-button>
              </div>
            </template>
          </el-table-column>
        </el-table>

        <el-empty v-else description="暂无设备数据，请先创建设备" />
      </article>
    </div>

    <el-dialog
      v-model="showDeviceDialog"
      width="min(720px, calc(100vw - 24px))"
      :title="editingId ? `编辑设备 #${editingId}` : '创建设备'"
      destroy-on-close
      @closed="resetForm"
    >
      <div class="form-grid two-cols">
        <el-form-item label="设备名称">
          <el-input v-model="form.deviceName" placeholder="请输入设备名称，如 greenhouse-01" />
        </el-form-item>
        <el-form-item label="设备描述">
          <el-input v-model="form.description" placeholder="请输入描述，如 温室一号监测节点" />
        </el-form-item>
      </div>

      <div class="capability-grid">
        <div>
          <p class="eyebrow">可检测参数 / 传感器</p>
          <el-checkbox-group v-model="form.selectedSensors" class="tag-row wrap">
            <el-checkbox v-for="item in sensorOptions" :key="item.value" :label="item.value" border>{{ item.label }}</el-checkbox>
          </el-checkbox-group>
        </div>
        <div>
          <p class="eyebrow">可执行器件</p>
          <el-checkbox-group v-model="form.selectedActuators" class="tag-row wrap">
            <el-checkbox v-for="item in actuatorOptions" :key="item.value" :label="item.value" border>{{ item.label }}</el-checkbox>
          </el-checkbox-group>
        </div>
      </div>


      <template #footer>
        <div class="form-actions">
          <el-button @click="resetForm">取消</el-button>
          <el-button :loading="saving" type="primary" @click="submitForm">{{ editingId ? '保存修改' : '创建设备' }}</el-button>
        </div>
      </template>
    </el-dialog>
  </section>
</template>

<style scoped>
.device-list-title {
  font-size: 18px;
  font-weight: 800;
  margin: 0;
}

.device-preview-grid {
  display: grid;
  grid-template-columns: repeat(2, minmax(0, 1fr));
  gap: 14px;
}

.device-preview-card {
  display: flex;
  flex-direction: column;
  gap: 14px;
  min-height: 320px;
  padding: 20px;
  border-radius: 18px;
  border: 1px solid var(--border);
  background: var(--surface);
  box-shadow: var(--shadow);
}

.device-preview-head {
  display: flex;
  align-items: flex-start;
  justify-content: space-between;
  gap: 12px;
}

.device-preview-title {
  margin: 0;
}

.device-preview-meta {
  min-width: 0;
}

.device-preview-id-tag {
  margin-top: 6px;
  max-width: 100%;
  white-space: normal;
  word-break: break-all;
}


.device-id-tools {
  justify-content: flex-end;
  flex-wrap: nowrap;
}

.device-detail-cards {
  display: grid;
  grid-template-columns: repeat(2, minmax(0, 1fr));
  gap: 14px;
}

.device-preview-actions {
  margin-top: auto;
  display: grid;
  grid-template-columns: repeat(2, minmax(0, 1fr));
  gap: 12px;
}

.device-preview-actions .el-button + .el-button {
  margin-left: 0;
}

.device-detail-cards .profile-info {
  min-height: 112px;
  padding: 20px;
}

@media (max-width: 960px) {
  .device-preview-grid,
  .device-detail-cards {
    grid-template-columns: 1fr;
  }

  .device-preview-actions {
    grid-template-columns: 1fr;
  }

  .device-preview-card {
    min-height: auto;
  }
}
</style>
