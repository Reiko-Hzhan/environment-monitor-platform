<script setup>
import { RouterLink } from 'vue-router'
</script>

<template>
  <section class="notfound-shell panel-card">
    <p class="eyebrow">404</p>
    <h3>页面未找到</h3>
    <p class="muted-copy">你访问的页面不存在或已被移动，请返回首页继续操作。</p>
    <div class="tag-row wrap" style="justify-content: center;">
      <RouterLink class="back-link" to="/devices">返回首页</RouterLink>
      <RouterLink class="back-link" to="/login">回到登录</RouterLink>
    </div>
  </section>
</template>
