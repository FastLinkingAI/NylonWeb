<template>
  <aside class="sidebar">
    <div class="brand">
      <span class="brand-mark">N</span>
      <span class="brand-name">NylonWeb</span>
    </div>
    <nav class="nav">
      <router-link
        v-for="item in items"
        :key="item.name"
        :to="item.to"
        class="nav-item"
        active-class="nav-item-active"
      >
        {{ t(item.labelKey) }}
      </router-link>
    </nav>
    <button class="nav-item logout" type="button" @click="logout">{{ t('nav.logout') }}</button>
  </aside>
</template>

<script>
import { useRouter } from 'vue-router'
import { useI18n } from 'vue-i18n'
import { auth } from '../services/auth'

export default {
  name: 'AppSidebar',
  setup() {
    const router = useRouter()
    const { t } = useI18n()

    const items = [
      { name: 'dashboard', to: '/', labelKey: 'nav.dashboard' },
      { name: 'wifi', to: '/wifi', labelKey: 'nav.wifi' },
      { name: 'network', to: '/network', labelKey: 'nav.network' },
      { name: 'firewall', to: '/firewall', labelKey: 'nav.firewall' },
      { name: 'devices', to: '/devices', labelKey: 'nav.devices' },
      { name: 'system', to: '/system', labelKey: 'nav.system' }
    ]

    const logout = () => {
      auth.logout()
      router.push({ name: 'login' })
    }

    return { t, items, logout }
  }
}
</script>

<style scoped>
.sidebar {
  width: 240px;
  flex-shrink: 0;
  background: var(--md-surface);
  border-right: 1px solid var(--md-surface-variant);
  display: flex;
  flex-direction: column;
  padding: 20px 12px;
}

.brand {
  display: flex;
  align-items: center;
  gap: 10px;
  padding: 8px 12px 24px;
}

.brand-mark {
  width: 32px;
  height: 32px;
  border-radius: 10px;
  background: var(--md-primary);
  color: var(--md-on-primary);
  display: flex;
  align-items: center;
  justify-content: center;
  font-weight: 700;
}

.brand-name {
  font-size: 18px;
  font-weight: 700;
}

.nav {
  display: flex;
  flex-direction: column;
  gap: 4px;
  flex: 1;
}

.nav-item {
  display: block;
  padding: 12px 16px;
  border-radius: var(--md-radius-md);
  color: var(--md-on-surface-variant);
  text-decoration: none;
  font-size: 14px;
  font-weight: 500;
  border: none;
  background: transparent;
  text-align: left;
  cursor: pointer;
  width: 100%;
}

.nav-item:hover {
  background: var(--md-surface-variant);
}

.nav-item-active {
  background: var(--md-primary-container);
  color: var(--md-primary);
  font-weight: 700;
}

.logout {
  margin-top: 12px;
  color: var(--md-error);
}
</style>
