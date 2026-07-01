<template>
  <div>
    <div class="grid">
      <Card :title="t('dashboard.uptimeTitle')" subtitle="uptime">
        <p class="stat">{{ uptimeText }}</p>
      </Card>
      <Card :title="t('dashboard.memoryTitle')" subtitle="memory">
        <div class="gauge">
          <div class="gauge-fill" :style="{ width: memPercent + '%' }"></div>
        </div>
        <p class="stat-small">{{ memUsedText }}</p>
      </Card>
      <Card :title="t('dashboard.wifiTitle')" subtitle="wireless">
        <p class="stat">{{ enabledOfText }}</p>
      </Card>
      <Card :title="t('dashboard.devicesTitle')" subtitle="devices">
        <p class="stat">{{ status.connectedDevices ?? 0 }}</p>
      </Card>
      <Card :title="t('dashboard.firewallTitle')" subtitle="firewall">
        <p class="stat">{{ status.firewallRules ?? 0 }}</p>
      </Card>
      <Card :title="t('dashboard.hostnameTitle')" subtitle="hostname">
        <p class="stat">{{ status.hostname || t('dashboard.hostnameFallback') }}</p>
      </Card>
    </div>
    <p v-if="error" class="error">{{ error }}</p>
  </div>
</template>

<script>
import { computed, onMounted, onUnmounted, ref } from 'vue'
import { useI18n } from 'vue-i18n'
import Card from '../components/Card.vue'
import { api } from '../services/api'

export default {
  name: 'DashboardView',
  components: { Card },
  setup() {
    const { t } = useI18n()
    const status = ref({})
    const error = ref('')
    let timer = null

    const load = async () => {
      try {
        status.value = await api.get('/status')
        error.value = ''
      } catch (e) {
        error.value = e.message
      }
    }

    onMounted(() => {
      load()
      timer = setInterval(load, 5000)
    })

    onUnmounted(() => {
      if (timer) {
        clearInterval(timer)
      }
    })

    const uptimeText = computed(() => {
      const seconds = Math.floor(status.value.uptime || 0)
      const days = Math.floor(seconds / 86400)
      const hours = Math.floor((seconds % 86400) / 3600)
      const minutes = Math.floor((seconds % 3600) / 60)
      return t('dashboard.uptimeFormat', { days, hours, minutes })
    })

    const memTotalMb = computed(() => Math.round((status.value.memTotalKb || 0) / 1024))
    const memUsedMb = computed(() => {
      const total = status.value.memTotalKb || 0
      const available = status.value.memAvailableKb ?? status.value.memFreeKb ?? 0
      return Math.max(0, Math.round((total - available) / 1024))
    })
    const memPercent = computed(() => {
      const total = status.value.memTotalKb || 0
      if (!total) {
        return 0
      }
      return Math.min(100, Math.round((memUsedMb.value * 1024 * 100) / total))
    })
    const memUsedText = computed(() =>
      t('dashboard.memUsed', { percent: memPercent.value, used: memUsedMb.value, total: memTotalMb.value })
    )
    const enabledOfText = computed(() =>
      t('dashboard.enabledOf', { enabled: status.value.wifiNetworksEnabled ?? 0, total: status.value.wifiNetworks ?? 0 })
    )

    return { t, status, error, uptimeText, memPercent, memUsedMb, memTotalMb, memUsedText, enabledOfText }
  }
}
</script>

<style scoped>
.stat {
  font-size: 28px;
  font-weight: 700;
  margin: 0;
}

.stat-small {
  font-size: 12px;
  color: var(--md-on-surface-variant);
  margin: 8px 0 0;
}

.gauge {
  height: 10px;
  background: var(--md-surface-variant);
  border-radius: 999px;
  overflow: hidden;
}

.gauge-fill {
  height: 100%;
  background: var(--md-primary);
  transition: width 0.4s ease;
}

.error {
  color: var(--md-error);
}
</style>
