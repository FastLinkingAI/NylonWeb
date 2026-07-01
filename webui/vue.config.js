const { defineConfig } = require('@vue/cli-service')
module.exports = defineConfig({
  transpileDependencies: true,
  pages: {
    index: {
      entry: 'src/main.js',
      title: 'NylonWeb'
    }
  },
  devServer: {
    proxy: {
      '/rest': {
        target: 'http://127.0.0.1:8080',
        changeOrigin: true
      }
    }
  }
})
