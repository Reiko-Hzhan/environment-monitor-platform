<script setup>
import { reactive, ref } from 'vue'
import { RouterLink, useRouter } from 'vue-router'
import { ElMessage } from 'element-plus'
import { loginApi } from '../services/api'
import { bootstrapSession, setAuthenticatedFromLogin } from '../stores/appState'

const DEFAULT_AFTER_LOGIN_ROUTE = '/devices'

const router = useRouter()
const loading = ref(false)
const formRef = ref()
const form = reactive({
  username: '',
  password: '',
})

const rules = {
  username: [
    { required: true, message: '请输入用户名', trigger: 'blur' },
    { min: 2, max: 30, message: '用户名长度需为 2-30 位', trigger: 'blur' },
  ],
  password: [
    { required: true, message: '请输入密码', trigger: 'blur' },
    { min: 6, message: '密码至少 6 位', trigger: 'blur' },
  ],
}

function extractToken(result) {
  if (!result) return ''
  if (typeof result === 'string') return result.trim()

  const candidates = [
    result.token,
    result.accessToken,
    result.access_token,
    result?.data?.token,
    result?.data?.accessToken,
    result?.data?.access_token,
  ]
  return candidates.find((item) => typeof item === 'string' && item.trim())?.trim() || ''
}

function extractUser(result) {
  if (!result || typeof result === 'string') return null
  if (result.user) return result.user
  if (result?.data?.user) return result.data.user
  return result?.data && typeof result.data === 'object' ? result.data : null
}

async function validateForm() {
  if (!formRef.value) return false

  try {
    await formRef.value.validate()
    return true
  } catch {
    return false
  }
}

function buildLoginPayload() {
  return {
    username: form.username.trim(),
    password: form.password,
  }
}

function resolveLoginErrorMessage(error) {
  if (error?.status === 401) return '用户名或密码错误'
  return error?.message || '登录失败'
}

async function applyLoginResult(result) {
  const token = extractToken(result)
  if (!token) {
    throw new Error('登录接口未返回 token')
  }

  setAuthenticatedFromLogin(token, extractUser(result))
  await bootstrapSession()
  ElMessage.success('登录成功')
  await router.replace(DEFAULT_AFTER_LOGIN_ROUTE)
}

async function handleSubmit() {
  if (loading.value) {
    return
  }

  const valid = await validateForm()
  if (!valid) {
    ElMessage.warning('请完善登录信息')
    return
  }

  loading.value = true
  try {
    const result = await loginApi(buildLoginPayload())
    await applyLoginResult(result)
  } catch (error) {
    ElMessage.error(resolveLoginErrorMessage(error))
  } finally {
    loading.value = false
  }
}
</script>

<template>
  <div class="auth-form-block auth-form-block--compact login-view auth-form-shell">
    <div class="form-head auth-form-head">
      <h3>欢迎回来</h3>
      <span>登录后可查看设备状态、告警与历史数据。</span>
    </div>

    <el-form
      ref="formRef"
      :model="form"
      :rules="rules"
      status-icon
      class="auth-inline-form"
      label-position="left"
      label-width="72px"
      @submit.prevent="handleSubmit"
    >
      <el-form-item label="用户名" prop="username">
        <el-input v-model.trim="form.username" placeholder="请输入用户名" size="large" autocomplete="username" clearable />
      </el-form-item>
      <el-form-item label="密码" prop="password">
        <el-input
          v-model="form.password"
          type="password"
          show-password
          placeholder="请输入密码"
          size="large"
          autocomplete="current-password"
          clearable
        />
      </el-form-item>
      <p class="form-tip auth-form-tip">若登录失败，请确认账号状态或联系管理员重置密码。</p>
      <el-button :loading="loading" type="primary" native-type="submit" size="large" class="full-width auth-submit">
        进入平台
      </el-button>
    </el-form>

    <p class="switch-link">还没有账号？<RouterLink to="/register">立即注册</RouterLink></p>
  </div>
</template>

