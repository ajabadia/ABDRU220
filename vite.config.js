import { defineConfig } from 'vite';
import fs from 'node:fs';
import path from 'node:path';

function copyStaticAssetsPlugin() {
  return {
    name: 'abdru220-copy-static',
    closeBundle() {
      const distDir = path.resolve(__dirname, 'WebUI/dist');
      const copyFile = (src, rel) => {
        if (!fs.existsSync(src)) return;
        const dst = path.join(distDir, rel);
        fs.mkdirSync(path.dirname(dst), { recursive: true });
        fs.copyFileSync(src, dst);
      };
      copyFile(path.resolve(__dirname, '../ABDShared/Assets/models/roland-u220.webp'), 'assets/models/roland-u220.webp');
      copyFile(path.resolve(__dirname, '../ABDShared/Assets/models/roland-u110.webp'), 'assets/models/roland-u110.webp');
      copyFile(path.resolve(__dirname, 'WebUI/src/wasm/abdru220_dsp.js'), 'wasm/abdru220_dsp.js');
      copyFile(path.resolve(__dirname, 'WebUI/src/wasm/abdru220_dsp.wasm'), 'wasm/abdru220_dsp.wasm');
      copyFile(path.resolve(__dirname, 'WebUI/src/wasm/u220Worklet.js'), 'wasm/u220Worklet.js');
      copyFile(path.resolve(__dirname, 'Roland_U110_U220.abdbank'), 'banks/Roland_U110_U220.abdbank');
    },
  };
}

export default defineConfig({
  root: 'WebUI',
  base: './',
  plugins: [copyStaticAssetsPlugin()],
  build: { outDir: 'dist', emptyOutDir: true },
  server: { port: 5362, fs: { allow: [path.resolve(__dirname, '..')] } },
});
