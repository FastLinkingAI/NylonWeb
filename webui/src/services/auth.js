const TOKEN_KEY = 'nylonweb_token'
const USER_KEY = 'nylonweb_username'

export const auth = {
  login(token, username) {
    localStorage.setItem(TOKEN_KEY, token || '')
    localStorage.setItem(USER_KEY, username || '')
  },
  logout() {
    localStorage.removeItem(TOKEN_KEY)
    localStorage.removeItem(USER_KEY)
  },
  isAuthenticated() {
    return !!localStorage.getItem(TOKEN_KEY)
  },
  username() {
    return localStorage.getItem(USER_KEY) || ''
  }
}
