<template>
  <div>
    <div class="grid">
      <Card v-for="iface in interfaces" :key="iface.ref" :title="iface.ref" :subtitle="iface.proto">
        <div class="field">
          <label>{{ t('network.proto') }}</label>
          <input v-model="iface.proto" />
        </div>
        <div class="field" v-if="iface.proto === 'static'">
          <label>{{ t('network.ipAddress') }}</label>
          <input v-model="iface.ipaddr" />
        </div>
        <div class="field" v-if="iface.proto === 'static'">
          <label>{{ t('network.netmask') }}</label>
          <input v-model="iface.netmask" />
        </div>
        <button class="primary" @click="save(iface)" :disabled="saving === iface.ref">
          {{ saving === iface.ref ? t('common.saving') : t('common.save') }}
        </button>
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
import { api } from '../services/api'

export default {
  name: 'NetworkView',
  components: { Card },
  setup() {
    const { t } = useI18n()
    const interfaces = ref([])
    const error = ref('')
    const message = ref('')
    const saving = ref('')

    const load = async () => {
      try {
        const result = await api.get('/network')
        interfaces.value = (result.network || []).filter((s) => s.type === 'interface' && s.ref !== 'loopback')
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
        const payload = { section: iface.ref, proto: iface.proto }
        if (iface.proto === 'static') {
          payload.ipaddr = iface.ipaddr
          payload.netmask = iface.netmask
        }
        await api.patch('/network', payload)
        message.value = t('network.updated', { ref: iface.ref })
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

.error {
  color: var(--md-error);
}

.success {
  color: var(--md-success);
}
</style>
