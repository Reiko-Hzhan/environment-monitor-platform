const API_BASE = import.meta.env.VITE_API_BASE_URL || '/api'
const TOKEN_KEY = 'environment-monitor-token'

function isBrowser() {
  return typeof window !== 'undefined'
}

export function getStoredToken() {
  if (!isBrowser()) return ''
  return window.localStorage.getItem(TOKEN_KEY) || ''
}

export function setStoredToken(token) {
  if (!isBrowser()) return
  if (token) window.localStorage.setItem(TOKEN_KEY, token)
  else window.localStorage.removeItem(TOKEN_KEY)
}

export function clearStoredToken() {
  setStoredToken('')
}

function normalizeQuery(query = {}) {
  const params = new URLSearchParams()
  Object.entries(query).forEach(([key, value]) => {
    if (value === undefined || value === null || value === '') return
    if (Array.isArray(value)) {
      value.forEach((item) => params.append(key, item))
      return
    }
    params.append(key, value)
  })
  return params.toString()
}

async function request(path, options = {}) {
  const {
    method = 'GET',
    query,
    body,
    token = true,
    headers = {},
  } = options

  const queryString = normalizeQuery(query)
  const url = `${API_BASE}${path}${queryString ? `?${queryString}` : ''}`
  const requestHeaders = {
    'Content-Type': 'application/json',
    ...headers,
  }

  if (token) {
    const storedToken = getStoredToken()
    if (storedToken) {
      requestHeaders.Authorization = `Bearer ${storedToken}`
    }
  }

  const response = await fetch(url, {
    method,
    headers: requestHeaders,
    body: body === undefined ? undefined : JSON.stringify(body),
  })

  let payload = null
  const text = await response.text()
  if (text) {
    try {
      payload = JSON.parse(text)
    } catch {
      payload = text
    }
  }

  if (response.status === 401) {
    clearStoredToken()
    const error = new Error('登录已过期，请重新登录')
    error.status = 401
    throw error
  }

  if (!response.ok) {
    const message = payload?.message || payload || `请求失败 (${response.status})`
    const error = new Error(message)
    error.status = response.status
    throw error
  }

  if (payload && typeof payload === 'object' && 'code' in payload) {
    if (payload.code !== 200) {
      const error = new Error(payload.message || '业务请求失败')
      error.code = payload.code
      throw error
    }
    return payload.data
  }

  return payload
}

export { API_BASE, request }

export function loginApi(body) {
  return request('/user/login', { method: 'POST', token: false, body })
}

export function registerApi(body) {
  return request('/user/register', { method: 'POST', token: false, body })
}

export function getCurrentUser() {
  return request('/user/info')
}

export function updateCurrentUser(body) {
  return request('/user/update', { method: 'PUT', body })
}

export function getDeviceList() {
  return request('/device/list')
}

export function createDevice(body) {
  return request('/device/create', { method: 'POST', body })
}

export function updateDevice(deviceId, body) {
  return request(`/device/${deviceId}`, { method: 'PUT', body })
}

export function deleteDevice(deviceId) {
  return request(`/device/${deviceId}`, { method: 'DELETE' })
}

export function getCapabilities() {
  return request('/device/capabilities')
}

export function getRecentEnvironment(deviceId, limit = 20) {
  return request(`/environment/recent/${deviceId}`, {
    query: { limit },
  })
}

export function getDashboard(deviceId, range = '24h') {
  return request(`/environment/dashboard/${deviceId}`, {
    query: { range },
  })
}

export function sendCommand(body) {
  return request('/command/send', { method: 'POST', body })
}

export function getCommands(query = {}) {
  return request('/command/list', { query })
}

export function getAdvices(query = {}) {
  return request('/advice/list', { query })
}

export function generateAdvice(deviceId) {
  return request('/advice/generate', {
    method: 'POST',
    query: { deviceId },
    body: { deviceId },
  })
}

export function getAdviceTrace(adviceId) {
  return request(`/advice/trace/${adviceId}`)
}

export function executeAiControl(deviceId) {
  return request(`/ai-control/execute/${deviceId}`, { method: 'POST' })
}

export function getThresholdRules(deviceId) {
  return request(`/threshold-rule/${deviceId}`)
}

export function saveThresholdRules(deviceId, rules = []) {
  return request(`/threshold-rule/${deviceId}`, {
    method: 'POST',
    body: { rules },
  })
}

// Keep local references so static analysis does not flag the exported helpers as unused in this module.
void [
  loginApi,
  registerApi,
  getCurrentUser,
  updateCurrentUser,
  getDeviceList,
  createDevice,
  updateDevice,
  deleteDevice,
  getCapabilities,
  getRecentEnvironment,
  getDashboard,
  sendCommand,
  getCommands,
  getAdvices,
  generateAdvice,
  getAdviceTrace,
  executeAiControl,
  getThresholdRules,
  saveThresholdRules,
]

