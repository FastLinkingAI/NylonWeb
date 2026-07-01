<template>
  <header class="topbar">
    <h1 class="page-title">{{ title }}</h1>
    <div class="topbar-actions">
      <span class="username">{{ username }}</span>
      <select class="lang-select" :value="locale" @change="onLocaleChange" :aria-label="t('topbar.language')">
        <option v-for="l in locales" :key="l.code" :value="l.code">{{ l.label }}</option>
      </select>
      <ToggleSwitch
        :model-value="theme === 'dark'"
        :label="t('topbar.darkMode')"
        @update:modelValue="$emit('toggle-theme')"
      />
    </div>
  </header>
</template>

<script>
import { computed } from 'vue'
import { useRoute } from 'vue-router'
import { useI18n } from 'vue-i18n'
import { auth } from '../services/auth'
import { setLocale, SUPPORTED_LOCALES } from '../i18n'
import ToggleSwitch from './ToggleSwitch.vue'

const TITLE_KEYS = {
  dashboard: 'nav.dashboard',
  wifi: 'nav.wifi',
  network: 'nav.network',
  firewall: 'nav.firewall',
  devices: 'nav.devices',
  system: 'nav.system'
}

export default {
  name: 'AppTopbar',
  components: { ToggleSwitch },
  props: {
    theme: { type: String, default: 'light' }
  },
  emits: ['toggle-theme'],
  setup() {
    const route = useRoute()
    const { t, locale } = useI18n()
    const title = computed(() => (TITLE_KEYS[route.name] ? t(TITLE_KEYS[route.name]) : t('app.title')))
    const username = computed(() => auth.username())

    const onLocaleChange = (event) => setLocale(event.target.value)

    return { t, title, username, locale, locales: SUPPORTED_LOCALES, onLocaleChange }
  }
}
</script>

<style scoped>
.topbar {
  display: flex;
  align-items: center;
  justify-content: space-between;
  padding: 16px 24px;
  border-bottom: 1px solid var(--md-surface-variant);
  background: var(--md-surface);
}

.page-title {
  font-size: 20px;
  margin: 0;
}

.topbar-actions {
  display: flex;
  align-items: center;
  gap: 16px;
}

.username {
  font-size: 14px;
  color: var(--md-on-surface-variant);
}

.lang-select {
  font-size: 13px;
  padding: 4px 8px;
  border-radius: var(--md-radius-md);
  border: 1px solid var(--md-outline);
  background: var(--md-surface);
  color: var(--md-on-surface);
}
</style>
