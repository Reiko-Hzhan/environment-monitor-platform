import { createRouter, createWebHistory } from 'vue-router'
import { isAuthenticated } from '../stores/appState'
import AuthLayout from '../layouts/AuthLayout.vue'
import AdminLayout from '../layouts/AdminLayout.vue'
import LoginView from '../views/LoginView.vue'
import RegisterView from '../views/RegisterView.vue'
import OverviewView from '../views/OverviewView.vue'
import DevicesView from '../views/DevicesView.vue'
import AiView from '../views/AiView.vue'
import CommandsView from '../views/CommandsView.vue'
import ThresholdRulesView from '../views/ThresholdRulesView.vue'
import ProfileView from '../views/ProfileView.vue'
import NotFoundView from '../views/NotFoundView.vue'

const APP_TITLE = '物联网智能环境参数检测平台'

const routes = [
  {
    path: '/',
    component: AuthLayout,
    children: [
      {
        path: 'login',
        name: 'login',
        component: LoginView,
        meta: { title: '登录' },
      },
      {
        path: 'register',
        name: 'register',
        component: RegisterView,
        meta: { title: '注册' },
      },
    ],
  },
  {
    path: '/',
    component: AdminLayout,
    meta: { requiresAuth: true },
    children: [
      {
        path: 'dashboard',
        name: 'dashboard',
        component: OverviewView,
        meta: { title: '环境看板' },
      },
      {
        path: 'devices',
        name: 'devices',
        component: DevicesView,
        meta: { title: '设备管理' },
      },
      {
        path: 'threshold-rules',
        name: 'threshold-rules',
        component: ThresholdRulesView,
        meta: { title: '阈值规则' },
      },
      {
        path: 'ai',
        name: 'ai',
        component: AiView,
        meta: { title: 'AI 建议' },
      },
      {
        path: 'commands',
        name: 'commands',
        component: CommandsView,
        meta: { title: '命令审计' },
      },
      {
        path: 'profile',
        name: 'profile',
        component: ProfileView,
        meta: { title: '个人中心' },
      },
    ],
  },
  {
    path: '/:pathMatch(.*)*',
    name: 'not-found',
    component: NotFoundView,
    meta: { title: '页面不存在' },
  },
]

const router = createRouter({
  history: createWebHistory(),
  routes,
  scrollBehavior() {
    return { top: 0 }
  },
})

router.beforeEach((to) => {
  if (to.path === '/') {
    return isAuthenticated.value ? '/devices' : '/login'
  }

  if (to.meta?.requiresAuth && !isAuthenticated.value) {
    return '/login'
  }

  if ((to.name === 'login' || to.name === 'register') && isAuthenticated.value) {
    return '/devices'
  }

  return true
})

router.afterEach((to) => {
  const pageTitle = to.meta?.title ? `${to.meta.title} · ${APP_TITLE}` : APP_TITLE
  if (typeof document !== 'undefined') {
    document.title = pageTitle
  }
})

export default router
