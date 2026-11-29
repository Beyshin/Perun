import react from '@vitejs/plugin-react'
import tailwindcss from '@tailwindcss/vite'
import { defineConfig } from 'vite'

// https://vite.dev/config/
export default defineConfig({
  plugins: [react(), tailwindcss()],
  server: {
    host: true,
    watch: {
      usePolling: true,
    },
    proxy: {
      '/api': {
        target: 'http://perun_server:18080',
        changeOrigin: true,
      },
      '/ws': {
        target: 'ws://perun_server:18080',
        ws: true,
      }
    }
  }
})
