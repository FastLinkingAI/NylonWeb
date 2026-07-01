<template>
  <div v-if="isLoginRoute" class="auth-shell">
    <router-view />
  </div>
  <div v-else class="app-shell">
    <Sidebar />
    <div class="app-main">
      <Topbar :theme="theme" @toggle-theme="toggleTheme" />
      <main class="app-content">
        <router-view />
      </main>
    </div>
  </div>
</template>

<script>
import { computed, onMounted, ref } from 'vue'
import { useRoute } from 'vue-router'
import Sidebar from './components/Sidebar.vue'
import Topbar from './components/Topbar.vue'

const THEME_KEY = 'nylonweb-theme'

export default {
  name: 'App',
  components: { Sidebar, Topbar },
  setup() {
    const route = useRoute()
    const theme = ref(localStorage.getItem(THEME_KEY) || 'light')

    const applyTheme = (value) => {
      document.documentElement.setAttribute('data-theme', value)
      localStorage.setItem(THEME_KEY, value)
    }

    onMounted(() => applyTheme(theme.value))

    const toggleTheme = () => {
      theme.value = theme.value === 'light' ? 'dark' : 'light'
      applyTheme(theme.value)
    }

    const isLoginRoute = computed(() => route.name === 'login')

    return { theme, toggleTheme, isLoginRoute }
  }
}
</script>
