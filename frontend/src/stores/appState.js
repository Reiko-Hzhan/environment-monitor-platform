import { computed, reactive } from 'vue'
import {
  clearStoredToken,
  getCapabilities,
  getCurrentUser,
  getDeviceList,
  getStoredToken,
  setStoredToken,
} from '../services/api'

const STORAGE_SELECTED_DEVICE = 'environment-monitor-selected-device'

function readSelectedDeviceId() {
  if (typeof window === 'undefined') return ''
  return window.localStorage.getItem(STORAGE_SELECTED_DEVICE) || ''
}

function writeSelectedDeviceId(deviceId) {
  if (typeof window === 'undefined') return
  if (deviceId) window.localStorage.setItem(STORAGE_SELECTED_DEVICE, String(deviceId))
  else window.localStorage.removeItem(STORAGE_SELECTED_DEVICE)
}

export const appState = reactive({
  token: getStoredToken(),
  user: null,
  devices: [],
  capabilities: { sensors: [], actuators: [] },
  selectedDeviceId: readSelectedDeviceId(),
  bootstrapping: false,
})

export const isAuthenticated = computed(() => Boolean(appState.token))
export const selectedDevice = computed(
  () => appState.devices.find((item) => String(item.deviceId) === String(appState.selectedDeviceId)) || null,
)

export function setAuthToken(token) {
  appState.token = token || ''
  setStoredToken(token || '')
}

export function logoutSession() {
  clearStoredToken()
  appState.token = ''
  appState.user = null
  appState.devices = []
  appState.capabilities = { sensors: [], actuators: [] }
  appState.selectedDeviceId = ''
  writeSelectedDeviceId('')
}

export function setSelectedDeviceId(deviceId) {
  appState.selectedDeviceId = deviceId ? String(deviceId) : ''
  writeSelectedDeviceId(appState.selectedDeviceId)
}

export async function bootstrapSession() {
  if (!appState.token) return false

  appState.bootstrapping = true
  try {
    const [userResult, devicesResult, capabilitiesResult] = await Promise.allSettled([
      getCurrentUser(),
      getDeviceList(),
      getCapabilities(),
    ])

    if (userResult.status === 'rejected') {
      throw userResult.reason
    }

    if (devicesResult.status === 'rejected' && devicesResult.reason?.status === 401) {
      throw devicesResult.reason
    }

    if (capabilitiesResult.status === 'rejected' && capabilitiesResult.reason?.status === 401) {
      throw capabilitiesResult.reason
    }

    appState.user = userResult.value || null
    appState.devices = devicesResult.status === 'fulfilled' && Array.isArray(devicesResult.value) ? devicesResult.value : []
    appState.capabilities = capabilitiesResult.status === 'fulfilled' && capabilitiesResult.value
      ? capabilitiesResult.value
      : { sensors: [], actuators: [] }

    const deviceExists = appState.devices.some((item) => String(item.deviceId) === String(appState.selectedDeviceId))
    if (!deviceExists) {
      const firstDevice = appState.devices[0]
      setSelectedDeviceId(firstDevice?.deviceId || '')
    }

    return true
  } catch (error) {
    if (error?.status === 401) {
      logoutSession()
    }
    throw error
  } finally {
    appState.bootstrapping = false
  }
}

export function setAuthenticatedFromLogin(token, user = null) {
  setAuthToken(token)
  if (user) appState.user = user
}

void [isAuthenticated, selectedDevice, bootstrapSession, setAuthenticatedFromLogin]

