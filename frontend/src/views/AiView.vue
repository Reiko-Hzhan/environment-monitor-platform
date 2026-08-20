<script setup>
import { computed, onMounted, ref, watch } from 'vue'
import { ElMessage } from 'element-plus'
import { executeAiControl, generateAdvice, getAdviceTrace, getAdvices } from '../services/api'
import { appState } from '../stores/appState'
import { getActuatorLabel } from '../utils/capabilityLabels'

const loading = ref(false)
const adviceRows = ref([])
const traceDetail = ref(null)
const latestResult = ref(null)
const traceLoading = ref(false)

const hasDevice = computed(() => Boolean(appState.selectedDeviceId))
const selectedDeviceName = computed(() => {
  const device = appState.devices.find((item) => String(item.deviceId) === String(appState.selectedDeviceId))
  return device?.deviceName || '未选择设备'
})
const aiStats = computed(() => [
  { label: '当前设备', value: selectedDeviceName.value },
  { label: '建议总数', value: adviceRows.value.length },
  { label: '最新结果', value: latestResult.value?.message || latestResult.value?.advice || '--' },
])

onMounted(() => loadAdvices())
watch(
  () => appState.selectedDeviceId,
  () => {
    traceDetail.value = null
    latestResult.value = null
    loadAdvices()
  },
)

function formatCommandTypeLabel(value) {
  return getActuatorLabel(value)
}

function repairMojibake(text) {
  const source = String(text || '')
  if (!source) return ''
  // Fix common UTF-8-as-Latin1 mojibake, e.g. "æ ¹æ®...".
  if (!/[ÃÂæåçé]/.test(source)) return source

  try {
    const bytes = Uint8Array.from([...source].map((char) => char.charCodeAt(0) & 0xff))
    const decoded = new TextDecoder('utf-8').decode(bytes)
    if (decoded && /[\u4e00-\u9fa5]/.test(decoded)) return decoded
  } catch {
    // keep original value if decoding fails
  }
  return source
}

function normalizeAdviceText(value) {
  const text = String(value || '').trim()
  return repairMojibake(text)
}

function normalizeAdviceRow(item) {
  if (typeof item === 'string') {
    return {
      adviceId: '',
      createTime: '',
      advice: normalizeAdviceText(item),
      raw: item,
    }
  }

  return {
    ...item,
    adviceId: item?.adviceId || item?.id || '',
    createTime: item?.createTime || item?.createAt || item?.updateTime || '',
    advice: normalizeAdviceText(item?.advice || item?.adviceText || item?.content || item?.message || ''),
  }
}

function getTimestamp(value) {
  if (!value) return 0
  const timestamp = new Date(value).getTime()
  return Number.isFinite(timestamp) ? timestamp : 0
}

function pickLatestAdviceRow(rows) {
  if (!Array.isArray(rows) || !rows.length) return null

  return [...rows].sort((a, b) => {
    const timeDiff = getTimestamp(b?.createTime) - getTimestamp(a?.createTime)
    if (timeDiff !== 0) return timeDiff
    return String(b?.adviceId || '').localeCompare(String(a?.adviceId || ''), 'en')
  })[0]
}

function toLatestResultFromAdvice(row) {
  if (!row) return null
  return {
    message: '最新建议',
    advice: normalizeAdviceText(row.advice),
    autoExecuted: false,
    commandType: '',
    commandValue: '',
  }
}

function normalizeLatestResult(payload, fallbackMessage = '已完成') {
  if (typeof payload === 'string') {
    return {
      message: fallbackMessage,
      advice: normalizeAdviceText(payload),
      autoExecuted: false,
    }
  }

  if (!payload || typeof payload !== 'object') {
    return {
      message: fallbackMessage,
      advice: '',
      autoExecuted: false,
    }
  }

  return {
    ...payload,
    message: normalizeAdviceText(payload.message || fallbackMessage),
    advice: normalizeAdviceText(payload.advice || payload.adviceText || payload.content || ''),
    commandType: payload.commandType || payload.type || '',
    commandValue: payload.commandValue || payload.value || '',
  }
}

function normalizeTraceDetail(payload) {
  if (!payload || typeof payload !== 'object') return null

  const commands = Array.isArray(payload.commands)
    ? payload.commands.map((item) => ({
      ...item,
      commandType: item?.commandType || item?.type || '',
      commandValue: item?.commandValue || item?.value || '',
    }))
    : []

  return {
    ...payload,
    advice: {
      ...payload.advice,
      advice: normalizeAdviceText(
        payload?.advice?.advice || payload?.advice?.adviceText || payload?.advice?.content || payload?.advice || '',
      ),
    },
    commands,
  }
}

async function loadAdvices(options = {}) {
  const { syncLatest = true } = options

  if (!appState.selectedDeviceId) {
    adviceRows.value = []
    latestResult.value = null
    return
  }

  loading.value = true
  try {
    const rows = await getAdvices({ deviceId: appState.selectedDeviceId })
    adviceRows.value = Array.isArray(rows) ? rows.map((item) => normalizeAdviceRow(item)) : []
    if (syncLatest) {
      latestResult.value = toLatestResultFromAdvice(pickLatestAdviceRow(adviceRows.value))
    }
  } catch (error) {
    ElMessage.error(error?.message || '建议加载失败')
  } finally {
    loading.value = false
  }
}

async function handleGenerate() {
  if (!appState.selectedDeviceId) {
    ElMessage.warning('请先选择设备')
    return
  }

  loading.value = true
  try {
    const result = await generateAdvice(appState.selectedDeviceId)
    latestResult.value = normalizeLatestResult(result, '建议已生成')
    ElMessage.success('建议已生成')
    await loadAdvices({ syncLatest: false })
  } catch (error) {
    ElMessage.error(error?.message || '生成失败')
  } finally {
    loading.value = false
  }
}

async function handleAutoExecute() {
  if (!appState.selectedDeviceId) {
    ElMessage.warning('请先选择设备')
    return
  }

  loading.value = true
  try {
    await executeAiControl(appState.selectedDeviceId)
    ElMessage.success('自动控制请求已执行')
    await loadAdvices()
  } catch (error) {
    ElMessage.error(error?.message || '自动执行失败')
  } finally {
    loading.value = false
  }
}

async function openTrace(adviceId) {
  if (!adviceId) return
  traceLoading.value = true
  try {
    const detail = await getAdviceTrace(adviceId)
    traceDetail.value = normalizeTraceDetail(detail)
  } catch (error) {
    ElMessage.error(error?.message || '追踪失败')
  } finally {
    traceLoading.value = false
  }
}
</script>

<template>
  <section class="page-stack">
    <div class="hero-banner panel-card">
      <div class="hero-copy-block">
        <p class="eyebrow">AI 控制</p>
        <h3>{{ selectedDeviceName }}</h3>
        <p class="hero-copy">围绕当前设备生成建议、下发自动控制命令并追踪建议执行链路，适合展示环境监测平台的智能联动能力。</p>
        <div class="hero-meta wrap">
          <el-tag :type="hasDevice ? 'success' : 'info'" effect="light">{{ hasDevice ? '已选择设备' : '未选择设备' }}</el-tag>
          <el-tag effect="plain">建议记录：{{ adviceRows.length }}</el-tag>
          <el-tag effect="plain">自动控制：{{ latestResult?.autoExecuted ? '已执行' : '待执行' }}</el-tag>
        </div>
      </div>

      <div class="hero-panel">
        <el-button type="primary" :loading="loading" @click="handleGenerate">生成建议</el-button>
        <el-button type="success" plain :loading="loading" @click="handleAutoExecute">自动执行</el-button>
        <el-button plain :loading="loading" @click="loadAdvices">刷新建议</el-button>
      </div>
    </div>

    <div class="summary-grid">
      <article v-for="item in aiStats" :key="item.label" class="stat-card panel-card">
        <span>{{ item.label }}</span>
        <strong>{{ item.value }}</strong>
        <small>智能分析结果</small>
      </article>
    </div>

    <div class="console-grid ai-console-grid">
      <article class="panel-card section-card">
        <div class="section-head">
          <div>
            <p class="eyebrow">建议结果</p>
            <h3>最新生成与执行结果</h3>
          </div>
        </div>

        <div v-if="latestResult" class="result-card">
          <div class="result-head">
            <strong>最新结果</strong>
            <span>{{ latestResult.message || '已完成' }}</span>
          </div>
          <p>{{ latestResult.advice || latestResult.message || '暂无建议内容' }}</p>
          <div class="tag-row wrap">
            <el-tag v-if="latestResult.autoExecuted" type="success">已自动执行</el-tag>
            <el-tag v-else type="info">仅保存建议</el-tag>
            <el-tag v-if="latestResult.commandType" effect="plain">{{ formatCommandTypeLabel(latestResult.commandType) }}</el-tag>
            <el-tag v-if="latestResult.commandValue" effect="plain">{{ latestResult.commandValue }}</el-tag>
          </div>
        </div>

        <el-empty v-else description="尚未生成建议，点击上方按钮开始分析" />
      </article>

      <article class="panel-card section-card">
        <div class="section-head">
          <div>
            <p class="eyebrow">建议列表</p>
            <h3>建议追踪与审计</h3>
          </div>
        </div>

        <el-table v-if="adviceRows.length" :data="adviceRows" stripe border class="data-table" v-loading="loading">
          <el-table-column prop="adviceId" label="建议 ID" width="110" />
          <el-table-column prop="createTime" label="时间" width="170">
            <template #default="scope">{{ scope.row.createTime || scope.row.createAt || '--' }}</template>
          </el-table-column>
          <el-table-column prop="advice" label="建议内容" min-width="280" />
          <el-table-column label="操作" width="110">
            <template #default="scope">
              <el-button link type="primary" :loading="traceLoading" @click="openTrace(scope.row.adviceId || scope.row.id)">追踪</el-button>
            </template>
          </el-table-column>
        </el-table>

        <el-empty v-else description="当前设备暂无建议记录" />
      </article>
    </div>

    <article v-if="traceDetail" class="panel-card trace-card">
      <div class="result-head">
        <strong>追踪详情</strong>
        <span>建议与命令链路</span>
      </div>
      <p>{{ traceDetail.advice?.advice || traceDetail.advice?.adviceText || traceDetail.advice?.content || traceDetail.advice || '暂无追踪详情' }}</p>
      <div class="trace-list">
        <article v-for="command in traceDetail.commands || []" :key="command.commandId || command.id" class="trace-item">
          <strong>{{ formatCommandTypeLabel(command.commandType) }} / {{ command.commandValue }}</strong>
          <span>{{ command.source || 'manual' }}</span>
          <small>{{ command.sendTime || command.executeTime || '--' }}</small>
        </article>
        <p v-if="!(traceDetail.commands || []).length" class="muted-copy">暂无关联命令</p>
      </div>
    </article>
  </section>
</template>

<style scoped>
.ai-console-grid {
  grid-template-columns: 1fr;
}
</style>

