import { createI18n } from 'vue-i18n'
import zhHant from './locales/zh-Hant'
import en from './locales/en'

export const LOCALE_KEY = 'nylonweb-locale'
export const SUPPORTED_LOCALES = [
  { code: 'zh-Hant', label: '繁體中文' },
  { code: 'en', label: 'English' }
]
export const DEFAULT_LOCALE = 'zh-Hant'

function detectLocale() {
  const saved = localStorage.getItem(LOCALE_KEY)
  if (saved && SUPPORTED_LOCALES.some((l) => l.code === saved)) {
    return saved
  }
  return DEFAULT_LOCALE
}

const i18n = createI18n({
  legacy: false,
  locale: detectLocale(),
  fallbackLocale: DEFAULT_LOCALE,
  messages: {
    'zh-Hant': zhHant,
    en
  }
})

export function setLocale(code) {
  i18n.global.locale.value = code
  localStorage.setItem(LOCALE_KEY, code)
  document.documentElement.setAttribute('lang', code)
}

export default i18n
