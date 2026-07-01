import { createRouter, createWebHashHistory } from 'vue-router'
import { auth } from '../services/auth'
import Login from '../views/Login.vue'
import Dashboard from '../views/Dashboard.vue'
import Wifi from '../views/Wifi.vue'
import NetworkView from '../views/Network.vue'
import Firewall from '../views/Firewall.vue'
import Devices from '../views/Devices.vue'
import SystemView from '../views/System.vue'

const routes = [
  { path: '/login', name: 'login', component: Login, meta: { public: true } },
  { path: '/', name: 'dashboard', component: Dashboard },
  { path: '/wifi', name: 'wifi', component: Wifi },
  { path: '/network', name: 'network', component: NetworkView },
  { path: '/firewall', name: 'firewall', component: Firewall },
  { path: '/devices', name: 'devices', component: Devices },
  { path: '/system', name: 'system', component: SystemView }
]

const router = createRouter({
  history: createWebHashHistory(),
  routes
})

router.beforeEach((to) => {
  if (!to.meta.public && !auth.isAuthenticated()) {
    return { name: 'login' }
  }
  if (to.name === 'login' && auth.isAuthenticated()) {
    return { name: 'dashboard' }
  }
  return true
})

export default router
