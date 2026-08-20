<script setup>
import { computed, onMounted, ref } from 'vue'
import { RouterLink, RouterView, useRouter } from 'vue-router'
import { ElMessage } from 'element-plus'
import { UserFilled } from '@element-plus/icons-vue'
import ThemeToggle from '../components/ThemeToggle.vue'
import { bootstrapSession, appState, logoutSession, selectedDevice, setSelectedDeviceId } from '../stores/appState'

const router = useRouter()
const drawerVisible = ref(false)

const menu = [
  { path: '/devices', label: '设备管理', hint: '设备 CRUD 与能力配置' },
  { path: '/dashboard', label: '环境看板', hint: '总览与实时数据' },
  { path: '/threshold-rules', label: '阈值规则', hint: '规则配置与自动触发' },
  { path: '/ai', label: 'AI 建议', hint: '建议生成与自动控制' },
  { path: '/commands', label: '命令审计', hint: '命令下发与历史追踪' },
  { path: '/profile', label: '个人中心', hint: '账户资料与偏好' },
]

const displayName = computed(() => appState.user?.nickname || appState.user?.username || '用户')
const userName = computed(() => appState.user?.username || 'user')

onMounted(async () => {
  if (!appState.token) {
    router.replace('/login')
    return
  }

  try {
    await bootstrapSession()
  } catch (error) {
    ElMessage.error(error?.message || '会话初始化失败')
    logoutSession()
    router.replace('/login')
  }
})

</script>

<template>
  <div class="admin-page-shell">
    <div class="admin-shell">
      <aside class="sidebar panel-card desktop-only">
        <div class="sidebar-brand-head">
          <div class="brand-mark">ENV</div>
          <h1>物联网智能环境参数检测平台</h1>
        </div>

        <nav class="menu-list">
          <RouterLink v-for="item in menu" :key="item.path" :to="item.path" class="menu-item">
            <span>{{ item.label }}</span>
            <small>{{ item.hint }}</small>
          </RouterLink>
        </nav>

        <div class="sidebar-info">
          <span>当前设备</span>
          <strong>{{ selectedDevice?.deviceName || '未选择' }}</strong>
          <small>{{ selectedDevice?.deviceId || '-' }}</small>
        </div>
      </aside>

      <section class="admin-main">
        <header class="auth-topbar admin-topbar">
          <div class="auth-topbar-inner auth-panel-head admin-topbar-inner-right">
            <button class="mobile-menu-btn mobile-only" type="button" @click="drawerVisible = true">☰</button>
            <div class="admin-user-nav">
              <div class="admin-user-meta">
                <span class="admin-user-name">{{ displayName }}</span>
                <small class="admin-user-id">@{{ userName }}</small>
              </div>
              <el-avatar class="admin-user-avatar" :size="36">
                <el-icon><UserFilled /></el-icon>
              </el-avatar>
              <ThemeToggle class="admin-theme-toggle" />
            </div>
          </div>
        </header>


      <main class="workspace">
        <RouterView />
      </main>
      </section>

      <el-drawer v-model="drawerVisible" title="导航菜单" size="82%" direction="ltr" class="mobile-drawer">
        <div class="drawer-device-block">
          <span>当前设备</span>
          <el-select
            :model-value="appState.selectedDeviceId"
            placeholder="选择设备"
            filterable
            clearable
            class="drawer-device-select"
            @change="setSelectedDeviceId"
          >
            <el-option
              v-for="device in appState.devices"
              :key="device.deviceId"
              :label="`${device.deviceName || '未命名设备'} · ${device.deviceId}`"
              :value="String(device.deviceId)"
            />
          </el-select>
        </div>

        <nav class="menu-list mobile-menu">
          <RouterLink
            v-for="item in menu"
            :key="item.path"
            :to="item.path"
            class="menu-item"
            @click="drawerVisible = false"
          >
            <span>{{ item.label }}</span>
            <small>{{ item.hint }}</small>
          </RouterLink>
        </nav>
      </el-drawer>
    </div>
  </div>
</template>

