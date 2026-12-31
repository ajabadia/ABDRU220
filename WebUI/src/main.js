import '@abdsynths/midi-keyb/keyboard.css';
import { createKeyboard } from '@abdsynths/midi-keyb';
import '@abdsynths/shared/styles';
import './styles/u220-standalone.css';

import { mountStandaloneSynthApp } from '@abdsynths/shared/standalone-host';
import { createU220EnginePanel } from '@abdsynths/shared/components/SynthEngines/StructuredRompler/structuredRomplerPanel.js';
import rolandU220Contract from '@abdsynths/shared/contracts/roland_u220.json';
import manifest from '../../synth.manifest.json';
import { PARAMETERS_SPEC } from './contracts/registry.gen.js';
import { createU220Bridge } from './bridge/u220Bridge.js';
import * as i18n from './i18n/index.js';
import { createU220FxRackController } from './ui/u220FxRack.js';

export function mountStandaloneU220(rootEl, options = {}) {
  return mountStandaloneSynthApp(rootEl, {
    manifest,
    createBridge: createU220Bridge,
    createPanel: createU220EnginePanel,
    createFxRack: createU220FxRackController,
    openBankModal: (opts) => import('./ui/u220BankModal.js').then((m) => m.openU220UnifiedBankModal(opts)),
    hardwareContract: rolandU220Contract,
    parameters: PARAMETERS_SPEC.parameters,
    i18n,
    maxVoices: 16,
    aboutRepo: 'ABDSynths/ABDRU220',
    aboutVersion: '0.1.0',
    aboutImageSrc: './assets/models/roland-u220.webp',
    keyboardSpecs: {
      createKeyboardFn: (opts) => createKeyboard(opts),
      tuneSpec: { key: 'p1.fine', label: 'Fine', labelEs: 'Afin.', min: -50, max: 50, defaultValue: 0, bipolar: true },
      panSpec: { key: 'pan', label: 'Pan', labelEs: 'Pan', min: -1, max: 1, defaultValue: 0, bipolar: true },
      volumeSpec: { key: 'level', label: 'Level', labelEs: 'Volumen', min: 0, max: 1.5, defaultValue: 0.88 },
    },
    randomizeParams: [
      { key: 'p1.cutoffHz', min: 400, max: 14400, step: 1 },
      { key: 'p1.resonance', min: 0, max: 0.75, step: 0.01 },
      { key: 'chorus.mix', min: 0, max: 0.65, step: 0.01 },
      { key: 'reverb.mix', min: 0, max: 0.65, step: 0.01 },
    ],
    extraActions: (action, _value, { panel }) => {
      if (action === 'tabPartials') { panel?.shell?.selectTab?.('partials', false); return true; }
      if (action === 'tabMod') { panel?.shell?.selectTab?.('mod', false); return true; }
      return false;
    },
    options,
  });
}

if (typeof document !== 'undefined' && document.getElementById('app')) void mountStandaloneU220(document.getElementById('app'));
