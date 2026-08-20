<script setup>
import { computed, onMounted, reactive, ref } from 'vue'
import { ElMessage, ElMessageBox } from 'element-plus'
import { useRouter } from 'vue-router'
import { getCurrentUser, updateCurrentUser } from '../services/api'
import { appState, logoutSession } from '../stores/appState'

const loading = ref(false)
const saving = ref(false)
const loggingOut = ref(false)
const router = useRouter()
const form = reactive({
  nickname: '',
  email: '',
  phone: '',
})

const profileStats = computed(() => [
  { label: '用户名', value: appState.user?.username || '--' },
  { label: '设备数量', value: appState.devices.length },
  { label: '当前设备', value: appState.devices.find((item) => String(item.deviceId) === String(appState.selectedDeviceId))?.deviceName || '未选择' },
])

onMounted(() => {
  fillForm()
})

function fillForm() {
  form.nickname = appState.user?.nickname || ''
  form.email = appState.user?.email || ''
  form.phone = appState.user?.phone || ''
}

async function refreshProfile() {
  loading.value = true
  try {
    appState.user = await getCurrentUser()
    fillForm()
    ElMessage.success('资料已刷新')
  } catch (error) {
    ElMessage.error(error?.message || '刷新失败')
  } finally {
    loading.value = false
  }
}

async function saveProfile() {
  saving.value = true
  try {
    await updateCurrentUser({
      nickname: form.nickname,
      email: form.email,
      phone: form.phone,
    })
    appState.user = await getCurrentUser()
    fillForm()
    ElMessage.success('个人信息已更新')
  } catch (error) {
    ElMessage.error(error?.message || '保存失败')
  } finally {
    saving.value = false
  }
}

async function handleLogout() {
  if (loggingOut.value) return

  try {
    await ElMessageBox.confirm('确认退出当前账号吗？', '退出登录', {
      type: 'warning',
      confirmButtonText: '退出登录',
      cancelButtonText: '取消',
      autofocus: false,
    })
  } catch {
    return
  }

  loggingOut.value = true
  try {
    logoutSession()
    ElMessage.success('已退出登录')
    await router.replace('/login')
  } finally {
    loggingOut.value = false
  }
}
</script>

<template>
  <section class="page-stack profile-layout">
    <article class="panel-card section-card profile-summary">
      <div class="section-head">
        <div>
          <p class="eyebrow">个人中心</p>
          <h3>{{ appState.user?.username || '未登录用户' }}</h3>
        </div>
        <div class="tag-row wrap">
          <el-button plain :loading="loading" @click="refreshProfile">刷新</el-button>
          <el-button type="danger" plain :loading="loggingOut" @click="handleLogout">退出登录</el-button>
        </div>
      </div>

      <div class="summary-grid">
        <article v-for="item in profileStats" :key="item.label" class="profile-info">
          <span>{{ item.label }}</span>
          <strong>{{ item.value }}</strong>
        </article>
      </div>

      <div class="profile-tags wrap">
        <el-tag type="success" effect="light">资料管理</el-tag>
        <el-tag effect="plain">设备联动</el-tag>
        <el-tag effect="plain">账户偏好</el-tag>
      </div>
    </article>

    <article class="panel-card section-card">
      <div class="section-head">
        <div>
          <p class="eyebrow">编辑资料</p>
          <h3>更新昵称、邮箱和手机号</h3>
        </div>
      </div>

      <div class="form-grid two-cols">
        <el-form-item label="昵称">
          <el-input v-model="form.nickname" placeholder="请输入昵称" />
        </el-form-item>
        <el-form-item label="邮箱">
          <el-input v-model="form.email" placeholder="请输入邮箱" />
        </el-form-item>
      </div>

      <el-form-item label="手机号">
        <el-input v-model="form.phone" placeholder="请输入手机号" />
      </el-form-item>

      <div class="form-actions">
        <el-button :loading="saving" type="primary" @click="saveProfile">保存资料</el-button>
      </div>
    </article>
  </section>
</template>

