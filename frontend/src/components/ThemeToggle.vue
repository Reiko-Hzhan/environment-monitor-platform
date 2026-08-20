<script setup>
import { computed } from 'vue'
import { isDarkTheme, toggleTheme } from '../stores/theme'

const buttonLabel = computed(() => (isDarkTheme.value ? '切换到浅色模式' : '切换到深色模式'))
</script>

<template>
  <el-button
    plain
    size="small"
    class="theme-toggle"
    :class="isDarkTheme ? 'is-dark' : 'is-light'"
    :aria-label="buttonLabel"
    :title="buttonLabel"
    @click="toggleTheme"
  >
    <span class="theme-toggle__icon" aria-hidden="true">
      <svg v-if="isDarkTheme" viewBox="0 0 24 24" focusable="false" aria-hidden="true">
        <path d="M12 2.75a1 1 0 0 1 1 1v1.01a1 1 0 1 1-2 0V3.75a1 1 0 0 1 1-1Zm0 15.49a1 1 0 0 1 1 1v1.01a1 1 0 1 1-2 0v-1.01a1 1 0 0 1 1-1ZM4.98 4.98a1 1 0 0 1 1.41 0l.72.72a1 1 0 0 1-1.41 1.41l-.72-.72a1 1 0 0 1 0-1.41Zm12.6 12.6a1 1 0 0 1 1.41 0l.72.72a1 1 0 1 1-1.41 1.41l-.72-.72a1 1 0 0 1 0-1.41ZM2.75 12a1 1 0 0 1 1-1h1.01a1 1 0 1 1 0 2H3.75a1 1 0 0 1-1-1Zm15.49 0a1 1 0 0 1 1-1h1.01a1 1 0 1 1 0 2h-1.01a1 1 0 0 1-1-1ZM4.98 19.02a1 1 0 0 1 0-1.41l.72-.72a1 1 0 1 1 1.41 1.41l-.72.72a1 1 0 0 1-1.41 0Zm12.6-12.6a1 1 0 0 1 0-1.41l.72-.72a1 1 0 1 1 1.41 1.41l-.72.72a1 1 0 0 1-1.41 0ZM12 7.1a4.9 4.9 0 1 1 0 9.8 4.9 4.9 0 0 1 0-9.8Z" />
      </svg>
      <svg v-else viewBox="0 0 24 24" focusable="false" aria-hidden="true">
        <path d="M20.36 14.78A8.5 8.5 0 0 1 9.22 3.64a.75.75 0 0 0-.91-.95A10 10 0 1 0 21.31 15.7a.75.75 0 0 0-.95-.92Z" />
      </svg>
    </span>
    <span class="sr-only">{{ isDarkTheme ? '浅色模式' : '深色模式' }}</span>
  </el-button>
</template>

