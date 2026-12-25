import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { defineConfig } from 'vite';
import { createSynthViteConfig } from '../ABDShared/Components/StandaloneHost/createSynthViteConfig.js';

const __dirname = path.dirname(fileURLToPath(import.meta.url));

export default defineConfig(createSynthViteConfig({
  synthRoot: __dirname,
  devPort: 5362,
  bankModelId: 'roland-u220',
  sharedAssets: [
    'bender.png',
    'backgrounds/bg_tile512.webp',
    'models/roland-u220.webp',
    'models/roland-u110.webp',
    'fx/models/roland_jv_chorus.webp',
    'fx/models/roland_boss_reverb.webp',
    'fx/models/roland_dac_32k.webp',
  ],
  extraBanks: [{ src: '../WORKING FOLDER/ABDSynths/ABDRU220/Banks/Factory/Roland_U110_U220.abdbank', dest: 'Roland_U110_U220.abdbank' }],
}));
