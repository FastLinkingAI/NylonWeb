export default {
  common: {
    save: '儲存',
    saving: '儲存中...',
    add: '新增',
    adding: '新增中...',
    delete: '刪除',
    update: '更新密碼',
    updating: '更新中...'
  },
  app: {
    title: 'NylonWeb'
  },
  nav: {
    dashboard: '儀表板',
    wifi: 'Wi-Fi',
    network: '網路',
    firewall: '防火牆',
    devices: '裝置',
    system: '系統',
    logout: '登出'
  },
  topbar: {
    darkMode: '深色模式',
    language: '語言'
  },
  login: {
    title: 'NylonWeb 路由器管理',
    hint: '請輸入管理員帳號密碼登入',
    username: '帳號',
    password: '密碼',
    loginButton: '登入',
    loggingIn: '登入中...',
    defaultHint: '預設帳號：admin ／ 密碼：admin123',
    failed: '登入失敗'
  },
  dashboard: {
    uptimeTitle: '系統運行時間',
    memoryTitle: '記憶體使用量',
    wifiTitle: 'Wi-Fi 網路',
    devicesTitle: '已連線裝置',
    firewallTitle: '防火牆規則',
    hostnameTitle: '主機名稱',
    uptimeFormat: '{days} 天 {hours} 時 {minutes} 分',
    memUsed: '{percent}% 已使用（{used} / {total} MB）',
    enabledOf: '{enabled} / {total} 啟用中',
    hostnameFallback: '-'
  },
  wifi: {
    ssid: 'SSID',
    password: '密碼',
    enabled: '啟用',
    updated: '{ssid} 已更新'
  },
  network: {
    proto: 'Proto',
    ipAddress: 'IP Address',
    netmask: 'Netmask',
    updated: '{ref} 已更新'
  },
  firewall: {
    addRuleTitle: '新增規則',
    ruleName: '規則名稱',
    port: '連接埠',
    addRule: '新增規則',
    listTitle: '規則列表',
    colName: '名稱',
    colProto: '協定',
    colPort: '連接埠',
    colTarget: '動作',
    ruleAdded: '規則已新增',
    ruleDeleted: '{name} 已刪除'
  },
  devices: {
    addDeviceTitle: '新增裝置',
    deviceName: '裝置名稱',
    macAddress: 'MAC 位址',
    ipAddress: 'IP 位址',
    addDevice: '新增裝置',
    listTitle: '已連線裝置',
    colName: '名稱',
    deviceAdded: '裝置已新增',
    deviceDeleted: '{name} 已刪除'
  },
  system: {
    hostSettingsTitle: '主機設定',
    hostname: '主機名稱',
    timezone: '時區',
    systemUpdated: '系統設定已更新',
    changePasswordTitle: '變更管理員密碼',
    username: '帳號',
    currentPassword: '目前密碼',
    newPassword: '新密碼',
    passwordUpdated: '密碼已更新'
  }
}
