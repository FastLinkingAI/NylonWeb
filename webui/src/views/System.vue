<template>
  <div class="grid">
    <Card :title="t('system.hostSettingsTitle')">
      <div class="field">
        <label>{{ t('system.hostname') }}</label>
        <input v-model="hostname" />
      </div>
      <div class="field">
        <label>{{ t('system.timezone') }}</label>
        <input v-model="timezone" />
      </div>
      <button class="primary" @click="saveSystem" :disabled="savingSystem">
        {{ savingSystem ? t('common.saving') : t('common.save') }}
      </button>
      <p v-if="systemMessage" class="success">{{ systemMessage }}</p>
      <p v-if="systemError" class="error">{{ systemError }}</p>
    </Card>

    <Card :title="t('system.changePasswordTitle')">
      <div class="field">
        <label>{{ t('system.username') }}</label>
        <input v-model="username" />
      </div>
      <div class="field">
        <label>{{ t('system.currentPassword') }}</label>
        <input v-model="currentPassword" type="password" />
      </div>
      <div class="field">
        <label>{{ t('system.newPassword') }}</label>
        <input v-model="newPassword" type="password" />
      </div>
      <button class="primary" @click="changePassword" :disabled="savingPassword">
        {{ savingPassword ? t('common.updating') : t('common.update') }}
      </button>
      <p v-if="passwordMessage" class="success">{{ passwordMessage }}</p>
      <p v-if="passwordError" class="error">{{ passwordError }}</p>
    </Card>
  </div>
</template>

<script>
import { onMounted, ref } from 'vue'
import { useI18n } from 'vue-i18n'
import Card from '../components/Card.vue'
import { api } from '../services/api'
import { auth } from '../services/auth'

export default {
  name: 'SystemView',
  components: { Card },
  setup() {
    const { t } = useI18n()
    const hostname = ref('')
    const timezone = ref('')
    const savingSystem = ref(false)
    const systemMessage = ref('')
    const systemError = ref('')

    const username = ref(auth.username() || 'admin')
    const currentPassword = ref('')
    const newPassword = ref('')
    const savingPassword = ref(false)
    const passwordMessage = ref('')
    const passwordError = ref('')

    const loadSystem = async () => {
      try {
        const result = await api.get('/system')
        const section = (result.system || []).find((s) => s.type === 'system')
        if (section) {
          hostname.value = section.hostname || ''
          timezone.value = section.timezone || ''
        }
      } catch (e) {
        systemError.value = e.message
      }
    }

    const saveSystem = async () => {
      savingSystem.value = true
      systemError.value = ''
      systemMessage.value = ''
      try {
        await api.patch('/system', { section: '@system[0]', hostname: hostname.value, timezone: timezone.value })
        systemMessage.value = t('system.systemUpdated')
      } catch (e) {
        systemError.value = e.message
      } finally {
        savingSystem.value = false
      }
    }

    const changePassword = async () => {
      savingPassword.value = true
      passwordError.value = ''
      passwordMessage.value = ''
      try {
        await api.patch('/user', {
          username: username.value,
          password: currentPassword.value,
          newPassword: newPassword.value
        })
        passwordMessage.value = t('system.passwordUpdated')
        currentPassword.value = ''
        newPassword.value = ''
      } catch (e) {
        passwordError.value = e.message
      } finally {
        savingPassword.value = false
      }
    }

    onMounted(loadSystem)

    return {
      t,
      hostname,
      timezone,
      savingSystem,
      systemMessage,
      systemError,
      saveSystem,
      username,
      currentPassword,
      newPassword,
      savingPassword,
      passwordMessage,
      passwordError,
      changePassword
    }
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
  margin-top: 8px;
}

.success {
  color: var(--md-success);
  margin-top: 8px;
}
</style>
