import DefaultTheme from 'vitepress/theme'
import type { Theme } from 'vitepress'
import SimpleHome from './SimpleHome.vue'
import './style.css'

export default {
  extends: DefaultTheme,
  enhanceApp: ({ app }) => { app.component('SimpleHome', SimpleHome) }
} satisfies Theme
