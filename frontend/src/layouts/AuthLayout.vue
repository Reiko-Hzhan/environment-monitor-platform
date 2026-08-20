<script setup>
import { computed } from 'vue'
import { useRoute } from 'vue-router'
import { RouterView } from 'vue-router'
import ThemeToggle from '../components/ThemeToggle.vue'

const route = useRoute()
const isRegisterRoute = computed(() => route.name === 'register')
</script>

<template>
  <div class="auth-shell simple-auth-shell">
    <header class="auth-topbar">
      <div class="auth-topbar-inner auth-panel-head">
        <div class="brand-row auth-brand-only">
          <div class="brand-mark">ENV</div>
          <h1>物联网智能环境参数检测平台</h1>
        </div>

        <ThemeToggle />
      </div>
    </header>

    <section class="auth-panel panel-card" :class="{ 'auth-panel--wide': isRegisterRoute }">
      <RouterView />
    </section>
  </div>
</template>

