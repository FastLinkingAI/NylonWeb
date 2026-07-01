const BASE = '/rest'

async function request(method, resource, { params, body } = {}) {
  let url = `${BASE}${resource}`

  if (params) {
    const qs = new URLSearchParams(params).toString()
    if (qs) {
      url += `?${qs}`
    }
  }

  const options = { method, headers: {} }
  if (body !== undefined) {
    options.headers['Content-Type'] = 'application/json'
    options.body = JSON.stringify(body)
  }

  const res = await fetch(url, options)
  const text = await res.text()
  let data = null

  try {
    data = text ? JSON.parse(text) : null
  } catch (e) {
    data = { error: text }
  }

  if (!res.ok) {
    const message = (data && data.error) || `Request failed with status ${res.status}`
    throw new Error(message)
  }

  return data
}

export const api = {
  get: (resource, params) => request('GET', resource, { params }),
  post: (resource, body) => request('POST', resource, { body }),
  put: (resource, body) => request('PUT', resource, { body }),
  patch: (resource, body) => request('PATCH', resource, { body }),
  del: (resource, params) => request('DELETE', resource, { params })
}
