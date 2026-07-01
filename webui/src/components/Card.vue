<template>
  <section class="card">
    <header v-if="title" class="card-header">
      <h3>{{ title }}</h3>
      <p v-if="subtitle" class="card-subtitle">{{ subtitle }}</p>
    </header>
    <div class="card-body">
      <slot />
    </div>
  </section>
</template>

<script>
export default {
  name: 'AppCard',
  props: {
    title: { type: String, default: '' },
    subtitle: { type: String, default: '' }
  }
}
</script>

<style scoped>
.card-header h3 {
  margin: 0 0 4px;
  font-size: 16px;
}

.card-subtitle {
  margin: 0 0 12px;
  font-size: 12px;
  color: var(--md-on-surface-variant);
}
</style>
