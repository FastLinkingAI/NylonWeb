<template>
  <div class="login-card card">
    <h2>{{ t('login.title') }}</h2>
    <p class="hint">{{ t('login.hint') }}</p>
    <form @submit.prevent="submit">
      <label>{{ t('login.username') }}</label>
      <input v-model="username" type="text" autocomplete="username" required />
      <label>{{ t('login.password') }}</label>
      <input v-model="password" type="password" autocomplete="current-password" required />
      <p v-if="error" class="error">{{ error }}</p>
      <button class="primary" type="submit" :disabled="loading">
        {{ loading ? t('login.loggingIn') : t('login.loginButton') }}
      </button>
    </form>
    <p class="default-hint">{{ t('login.defaultHint') }}</p>
  </div>
</template>

<script>
import { ref } from 'vue'
import { useRouter } from 'vue-router'
import { useI18n } from 'vue-i18n'
import { api } from '../services/api'
import { auth } from '../services/auth'

export default {
  name: 'LoginView',
  setup() {
    const router = useRouter()
    const { t } = useI18n()
    const username = ref('')
    const password = ref('')
    const error = ref('')
    const loading = ref(false)

    const submit = async () => {
      error.value = ''
      loading.value = true
      try {
        const result = await api.post('/user', { username: username.value, password: password.value })
        auth.login(result.token, result.username)
        router.push({ name: 'dashboard' })
      } catch (e) {
        error.value = e.message || t('login.failed')
      } finally {
        loading.value = false
      }
    }

    return { t, username, password, error, loading, submit }
  }
}
</script>

<style scoped>
.login-card {
  width: 360px;
  text-align: center;
}

.hint {
  color: var(--md-on-surface-variant);
  font-size: 13px;
  margin-top: 0;
}

form {
  display: flex;
  flex-direction: column;
  gap: 8px;
  text-align: left;
  margin-top: 16px;
}

label {
  font-size: 12px;
  color: var(--md-on-surface-variant);
}

.error {
  color: var(--md-error);
  font-size: 13px;
}

button.primary {
  margin-top: 12px;
  width: 100%;
}

.default-hint {
  margin-top: 20px;
  font-size: 11px;
  color: var(--md-on-surface-variant);
}
</style>
