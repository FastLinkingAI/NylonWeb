<template>
  <div>
    <Card :title="t('devices.addDeviceTitle')">
      <div class="form-row">
        <input v-model="newDevice.name" :placeholder="t('devices.deviceName')" />
        <input v-model="newDevice.mac" :placeholder="t('devices.macAddress')" />
        <input v-model="newDevice.ip" :placeholder="t('devices.ipAddress')" />
        <button class="primary" @click="addDevice" :disabled="adding">
          {{ adding ? t('common.adding') : t('devices.addDevice') }}
        </button>
      </div>
    </Card>

    <Card :title="t('devices.listTitle')">
      <table>
        <thead>
          <tr>
            <th>{{ t('devices.colName') }}</th>
            <th>MAC</th>
            <th>IP</th>
            <th></th>
          </tr>
        </thead>
        <tbody>
          <tr v-for="device in devices" :key="device.ref">
            <td>{{ device.name }}</td>
            <td>{{ device.mac }}</td>
            <td>{{ device.ip }}</td>
            <td><button @click="removeDevice(device)">{{ t('common.delete') }}</button></td>
          </tr>
        </tbody>
      </table>
    </Card>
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
  name: 'DevicesView',
  components: { Card },
  setup() {
    const { t } = useI18n()
    const devices = ref([])
    const error = ref('')
    const message = ref('')
    const adding = ref(false)
    const newDevice = ref({ name: '', mac: '', ip: '' })

    const load = async () => {
      try {
        const result = await api.get('/device')
        devices.value = result.devices || []
        error.value = ''
      } catch (e) {
        error.value = e.message
      }
    }

    const addDevice = async () => {
      adding.value = true
      error.value = ''
      try {
        await api.post('/device', { ...newDevice.value })
        message.value = t('devices.deviceAdded')
        newDevice.value = { name: '', mac: '', ip: '' }
        await load()
      } catch (e) {
        error.value = e.message
      } finally {
        adding.value = false
      }
    }

    const removeDevice = async (device) => {
      error.value = ''
      try {
        await api.del('/device', { section: device.ref })
        message.value = t('devices.deviceDeleted', { name: device.name })
        await load()
      } catch (e) {
        error.value = e.message
      }
    }

    onMounted(load)

    return { t, devices, error, message, adding, newDevice, addDevice, removeDevice }
  }
}
</script>

<style scoped>
.form-row {
  display: flex;
  gap: 8px;
  flex-wrap: wrap;
  align-items: center;
}

.form-row input {
  width: auto;
  flex: 1;
  min-width: 140px;
}

.error {
  color: var(--md-error);
}

.success {
  color: var(--md-success);
}
</style>
