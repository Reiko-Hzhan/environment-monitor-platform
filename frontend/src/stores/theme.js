import { computed, ref } from 'vue'

const STORAGE_THEME_KEY = 'environment-monitor-theme'

function isBrowser() {
  return typeof window !== 'undefined' && typeof document !== 'undefined'
}

function getSystemTheme() {
  if (!isBrowser()) return 'dark'
  return window.matchMedia?.('(prefers-color-scheme: dark)').matches ? 'dark' : 'light'
}

function readStoredTheme() {
  if (!isBrowser()) return ''
  const value = window.localStorage.getItem(STORAGE_THEME_KEY)
  return value === 'dark' || value === 'light' ? value : ''
}

function applyTheme(mode) {
  if (!isBrowser()) return
  const next = mode === 'light' ? 'light' : 'dark'
  document.documentElement.dataset.theme = next
  document.documentElement.style.colorScheme = next
}

export const themeMode = ref(readStoredTheme() || getSystemTheme())
export const isDarkTheme = computed(() => themeMode.value === 'dark')

export function setThemeMode(mode) {
  const next = mode === 'light' ? 'light' : 'dark'
  themeMode.value = next

  if (isBrowser()) {
    window.localStorage.setItem(STORAGE_THEME_KEY, next)
    applyTheme(next)
  }
}

export function toggleTheme() {
  setThemeMode(isDarkTheme.value ? 'light' : 'dark')
}

export function initializeTheme() {
  setThemeMode(readStoredTheme() || getSystemTheme())
}

void [themeMode, isDarkTheme, setThemeMode, toggleTheme, initializeTheme]

