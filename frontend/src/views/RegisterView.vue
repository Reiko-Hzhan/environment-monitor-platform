<script setup>
import { reactive, ref } from 'vue'
import { RouterLink, useRouter } from 'vue-router'
import { ElMessage } from 'element-plus'
import { registerApi } from '../services/api'

const LOGIN_ROUTE = '/login'

const router = useRouter()
const loading = ref(false)
const formRef = ref()
const form = reactive({
  username: '',
  password: '',
  confirmPassword: '',
  nickname: '',
  email: '',
  phone: '',
})

const validateConfirmPassword = (_, value, callback) => {
  if (!value) {
    callback(new Error('请再次输入密码'))
    return
  }

  if (value !== form.password) {
    callback(new Error('两次输入的密码不一致'))
    return
  }

  callback()
}

const validatePhone = (_, value, callback) => {
  if (!/^1\d{10}$/.test(value)) {
    callback(new Error('请输入 11 位手机号'))
    return
  }

  callback()
}

const rules = {
  username: [
    { required: true, message: '请输入用户名', trigger: 'blur' },
    { min: 2, max: 30, message: '用户名长度需为 2-30 位', trigger: 'blur' },
  ],
  password: [
    { required: true, message: '请输入密码', trigger: 'blur' },
    { min: 6, message: '密码至少 6 位', trigger: 'blur' },
  ],
  confirmPassword: [{ validator: validateConfirmPassword, trigger: ['blur', 'change'] }],
  nickname: [{ required: true, message: '请输入昵称', trigger: 'blur' }],
  email: [
    { required: true, message: '请输入邮箱', trigger: 'blur' },
    { type: 'email', message: '请输入有效邮箱地址', trigger: ['blur', 'change'] },
  ],
  phone: [
    { required: true, message: '请输入手机号', trigger: 'blur' },
    { validator: validatePhone, trigger: ['blur', 'change'] },
  ],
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

function buildRegisterPayload() {
  return {
    username: form.username.trim(),
    password: form.password,
    nickname: form.nickname.trim(),
    email: form.email.trim(),
    phone: form.phone.trim(),
  }
}

function resolveRegisterErrorMessage(error) {
  if (error?.status === 409) return '用户名已存在，请更换后重试'
  return error?.message || '注册失败'
}

async function handleSubmit() {
  if (loading.value) {
    return
  }

  const valid = await validateForm()
  if (!valid) {
    ElMessage.warning('请完善注册信息')
    return
  }

  loading.value = true
  try {
    await registerApi(buildRegisterPayload())
    ElMessage.success('注册成功，请返回登录')
    await router.replace(LOGIN_ROUTE)
  } catch (error) {
    ElMessage.error(resolveRegisterErrorMessage(error))
  } finally {
    loading.value = false
  }
}
</script>

<template>
  <div class="auth-form-block auth-form-block--compact register-view auth-form-shell">
    <div class="form-head auth-form-head">
      <h3>创建账号</h3>
      <span>注册后即可登录平台，查看设备状态、告警与历史数据。</span>
    </div>

    <el-form
      ref="formRef"
      :model="form"
      :rules="rules"
      :hide-required-asterisk="true"
      status-icon
      class="auth-inline-form register-form-grid"
      label-position="left"
      label-width="88px"
      @submit.prevent="handleSubmit"
    >
      <el-form-item label="用户名" prop="username">
        <el-input v-model.trim="form.username" placeholder="请输入用户名" size="large" autocomplete="username" clearable />
      </el-form-item>
      <el-form-item label="昵称" prop="nickname">
        <el-input v-model.trim="form.nickname" placeholder="请输入昵称" size="large" autocomplete="nickname" clearable />
      </el-form-item>
      <el-form-item label="密码" prop="password">
        <el-input
          v-model="form.password"
          type="password"
          show-password
          placeholder="请输入密码"
          size="large"
          autocomplete="new-password"
          clearable
        />
      </el-form-item>
      <el-form-item label="确认密码" prop="confirmPassword">
        <el-input
          v-model="form.confirmPassword"
          type="password"
          show-password
          placeholder="请再次输入密码"
          size="large"
          autocomplete="new-password"
          clearable
        />
      </el-form-item>
      <el-form-item label="邮箱" prop="email">
        <el-input v-model.trim="form.email" placeholder="请输入邮箱" size="large" autocomplete="email" clearable />
      </el-form-item>
      <el-form-item label="手机" prop="phone">
        <el-input v-model.trim="form.phone" placeholder="请输入手机号" size="large" autocomplete="tel" clearable maxlength="11" />
      </el-form-item>
      <p class="form-tip auth-form-tip">建议使用 6 位以上强密码，保护账号安全。</p>
      <el-button :loading="loading" type="primary" native-type="submit" size="large" class="full-width auth-submit">
        完成注册
      </el-button>
    </el-form>

    <p class="switch-link">已有账号？<RouterLink to="/login">返回登录</RouterLink></p>
  </div>
</template>

