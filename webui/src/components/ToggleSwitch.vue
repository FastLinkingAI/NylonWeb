<template>
  <label class="toggle">
    <span v-if="label" class="toggle-label">{{ label }}</span>
    <span
      class="toggle-track"
      :class="{ on: modelValue }"
      @click="$emit('update:modelValue', !modelValue)"
    >
      <span class="toggle-thumb"></span>
    </span>
  </label>
</template>

<script>
export default {
  name: 'ToggleSwitch',
  props: {
    modelValue: { type: Boolean, default: false },
    label: { type: String, default: '' }
  },
  emits: ['update:modelValue']
}
</script>

<style scoped>
.toggle {
  display: flex;
  align-items: center;
  gap: 8px;
  cursor: pointer;
  font-size: 13px;
  color: var(--md-on-surface-variant);
  user-select: none;
}

.toggle-track {
  width: 40px;
  height: 22px;
  border-radius: 999px;
  background: var(--md-outline);
  position: relative;
  transition: background 0.2s ease;
  flex-shrink: 0;
}

.toggle-track.on {
  background: var(--md-primary);
}

.toggle-thumb {
  position: absolute;
  top: 2px;
  left: 2px;
  width: 18px;
  height: 18px;
  border-radius: 50%;
  background: var(--md-surface);
  transition: transform 0.2s ease;
}

.toggle-track.on .toggle-thumb {
  transform: translateX(18px);
}
</style>
