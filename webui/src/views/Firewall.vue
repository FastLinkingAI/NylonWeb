<template>
  <div>
    <Card :title="t('firewall.addRuleTitle')">
      <div class="form-row">
        <input v-model="newRule.name" :placeholder="t('firewall.ruleName')" />
        <select v-model="newRule.proto">
          <option value="tcp">TCP</option>
          <option value="udp">UDP</option>
        </select>
        <input v-model="newRule.dest_port" :placeholder="t('firewall.port')" />
        <select v-model="newRule.target">
          <option value="ACCEPT">ACCEPT</option>
          <option value="REJECT">REJECT</option>
          <option value="DROP">DROP</option>
        </select>
        <button class="primary" @click="addRule" :disabled="adding">
          {{ adding ? t('common.adding') : t('firewall.addRule') }}
        </button>
      </div>
    </Card>

    <Card :title="t('firewall.listTitle')">
      <table>
        <thead>
          <tr>
            <th>{{ t('firewall.colName') }}</th>
            <th>{{ t('firewall.colProto') }}</th>
            <th>{{ t('firewall.colPort') }}</th>
            <th>{{ t('firewall.colTarget') }}</th>
            <th></th>
          </tr>
        </thead>
        <tbody>
          <tr v-for="rule in rules" :key="rule.ref">
            <td>{{ rule.name }}</td>
            <td>{{ rule.proto }}</td>
            <td>{{ rule.dest_port }}</td>
            <td>{{ rule.target }}</td>
            <td><button @click="removeRule(rule)">{{ t('common.delete') }}</button></td>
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
  name: 'FirewallView',
  components: { Card },
  setup() {
    const { t } = useI18n()
    const rules = ref([])
    const error = ref('')
    const message = ref('')
    const adding = ref(false)
    const newRule = ref({ name: '', proto: 'tcp', dest_port: '', target: 'ACCEPT' })

    const load = async () => {
      try {
        const result = await api.get('/firewall')
        rules.value = (result.firewall || []).filter((s) => s.type === 'rule')
        error.value = ''
      } catch (e) {
        error.value = e.message
      }
    }

    const addRule = async () => {
      adding.value = true
      error.value = ''
      try {
        await api.post('/firewall', {
          type: 'rule',
          name: newRule.value.name,
          src: 'wan',
          proto: newRule.value.proto,
          dest_port: newRule.value.dest_port,
          target: newRule.value.target,
          enabled: '1'
        })
        message.value = t('firewall.ruleAdded')
        newRule.value = { name: '', proto: 'tcp', dest_port: '', target: 'ACCEPT' }
        await load()
      } catch (e) {
        error.value = e.message
      } finally {
        adding.value = false
      }
    }

    const removeRule = async (rule) => {
      error.value = ''
      try {
        await api.del('/firewall', { section: rule.ref })
        message.value = t('firewall.ruleDeleted', { name: rule.name })
        await load()
      } catch (e) {
        error.value = e.message
      }
    }

    onMounted(load)

    return { t, rules, error, message, adding, newRule, addRule, removeRule }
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

.form-row input,
.form-row select {
  width: auto;
  flex: 1;
  min-width: 120px;
}

.error {
  color: var(--md-error);
}

.success {
  color: var(--md-success);
}
</style>
