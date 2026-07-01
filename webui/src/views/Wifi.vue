<template>
  <div>
    <div class="grid">
      <Card v-for="iface in interfaces" :key="iface.ref" :title="iface.ssid || iface.ref" :subtitle="iface.device">
        <div class="field">
          <label>{{ t('wifi.ssid') }}</label>
          <input v-model="iface.ssid" />
        </div>
        <div class="field">
          <label>{{ t('wifi.password') }}</label>
          <input v-model="iface.key" type="text" />
        </div>
        <div class="field-row">
          <ToggleSwitch
            :model-value="iface.disabled !== '1'"
            :label="t('wifi.enabled')"
            @update:modelValue="(v) => (iface.disabled = v ? '0' : '1')"
          />
          <button class="primary" @click="save(iface)" :disabled="saving === iface.ref">
            {{ saving === iface.ref ? t('common.saving') : t('common.save') }}
          </button>
        </div>
      </Card>
    </div>
    <p v-if="error" class="error">{{ error }}</p>
    <p v-if="message" class="success">{{ message }}</p>
  </div>
</template>

<script>
import { onMounted, ref } from 'vue'
import { useI18n } from 'vue-i18n'
import Card from '../components/Card.vue'
import ToggleSwitch from '../components/ToggleSwitch.vue'
import { api } from '../services/api'

export default {
  name: 'WifiView',
  components: { Card, ToggleSwitch },
  setup() {
    const { t } = useI18n()
    const interfaces = ref([])
    const error = ref('')
    const message = ref('')
    const saving = ref('')

    const load = async () => {
      try {
        const result = await api.get('/wifi')
        interfaces.value = (result.wireless || []).filter((s) => s.type === 'wifi-iface')
        error.value = ''
      } catch (e) {
        error.value = e.message
      }
    }

    const save = async (iface) => {
      saving.value = iface.ref
      message.value = ''
      error.value = ''
      try {
        await api.patch('/wifi', {
          section: iface.ref,
          ssid: iface.ssid,
          key: iface.key,
          disabled: iface.disabled
        })
        message.value = t('wifi.updated', { ssid: iface.ssid })
        await load()
      } catch (e) {
        error.value = e.message
      } finally {
        saving.value = ''
      }
    }

    onMounted(load)

    return { t, interfaces, error, message, saving, save }
  }
}
</script>

<style scoped>
.field {
  display: flex;
  flex-direction: column;
  gap: 4px;
  margin-bottom: 10px;
}

.field label {
  font-size: 12px;
  color: var(--md-on-surface-variant);
}

.field-row {
  display: flex;
  align-items: center;
  justify-content: space-between;
  margin-top: 8px;
}

.error {
  color: var(--md-error);
}

.success {
  color: var(--md-success);
}
</style>
