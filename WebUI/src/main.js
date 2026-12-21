import '@abdsynths/midi-keyb/keyboard.css';
import '@abdsynths/shared/styles';
import './styles/u220-standalone.css';

import {
  createStandaloneSynthShell, createThemeManager, ensureWorkspaceGate,
  MidiMonitorModal, MultiBusFxRackModal,
} from '@abdsynths/shared/components';
import { openHardwareMidiModal } from '@abdsynths/shared/components/BankManager/index.js';
import rolandU220Contract from '@abdsynths/shared/contracts/roland_u220.json';
import { createWorkspaceStorageDriver } from '@abdsynths/shared/utils/BanksStorage/index.js';
import { createU220EnginePanel } from '@abdsynths/shared/components/synth-engines';
import { createKeyboard } from '@abdsynths/midi-keyb';
import { createU220Bridge } from './bridge/u220Bridge.js';
import { mountU220FxStrip } from './ui/u220FxStrip.js';
import { buildU220NavMenus } from './ui/u220NavSetup.js';

export async function mountStandaloneU220(rootEl, options = {}) {
  const bridge = options.bridge || createU220Bridge();
  const locale = options.locale || 'es';
  if (bridge.isNative) {
    const storageDriver = createWorkspaceStorageDriver({});
    const gate = await ensureWorkspaceGate({
      synthName: 'ABDRU220',
      locale,
      storageDriver,
      onProvision: () => bridge.rpc('bootstrapWorkspace', {}),
    });
    if (gate?.configured !== true) return null;
  }

  const themeMgr = createThemeManager({ defaultFamily: 'u220', familyStorageKey: 'abdru220.themeFamily', schemeStorageKey: 'abdru220.polarity' });
  const polarity = options.initialPolarity || themeMgr.getRenderedScheme();
  const midiMon = new MidiMonitorModal();
  const fxRack = new MultiBusFxRackModal({ bridge, locale });
  const aboutDialog = {
    appName: 'ABDRU220',
    subtitle: 'Roland U-220 / U-110 / CM-32P RS-PCM Sound Module',
    version: '0.1.0',
    repo: 'ajabadia/ABDRU220',
    imageSrc: './assets/models/roland-u220.webp',
  };

  let shell = null;
  let kbd = null;
  let kbdVisible = true;
  shell = createStandaloneSynthShell(rootEl, {
    unitId: 'abdru220',
    themeFamily: 'u220',
    initialTheme: polarity,
    navBar: {
      brand: 'ABDRU220',
      locale,
      menus: buildU220NavMenus(),
      aboutDialog,
      onAction: (action) => {
        if (action === 'initPatch') bridge.loadFactoryPreset(0);
        else if (action === 'panic') bridge.allNotesOff();
        else if (action === 'openMidiMonitor') midiMon.open();
        else if (action === 'openFxRack') fxRack.open();
        else if (action === 'scanHardware') void openHardwareMidiModal({ contracts: [rolandU220Contract], locale });
        else if (action === 'toggleKeyboard') { kbdVisible = !kbdVisible; if (shell.keyboardEl) shell.keyboardEl.hidden = !kbdVisible; }
      },
    },
  });

  const panel = createU220EnginePanel(shell.bodyEl, bridge, { engineTypeId: 'u220_synth', locale, showHeaderBar: true });
  const fxStrip = mountU220FxStrip(shell.bodyEl, bridge, { locale, onParamInput: panel?.lcdApi?.onParamInput });
  kbd = createKeyboard(shell.keyboardEl, {
    octaves: 5,
    startOctave: 2,
    onNoteOn: (n, v) => { midiMon.log?.({ dir: 'INT', bytes: [0x90, n, Math.round(v * 127)] }); bridge.noteOn(n, v); },
    onNoteOff: (n) => { midiMon.log?.({ dir: 'INT', bytes: [0x80, n, 0] }); bridge.noteOff(n); },
    onPitchBend: (v) => bridge.setPitchBend?.(v),
    onModWheel: (v) => bridge.setModWheel?.(v),
    onSustain: (down) => bridge.setSustainPedal?.(down),
  });

  shell.registerCleanup(() => { fxRack.destroy?.(); midiMon.destroy?.(); fxStrip?.destroy?.(); panel?.destroy?.(); kbd?.destroy?.(); themeMgr.destroy(); bridge.destroy?.(); });
  document.body?.classList.add('is-ready');
  return { shell, panel, bridge, kbd, destroy: () => shell.destroy() };
}

if (typeof document !== 'undefined' && document.getElementById('app')) void mountStandaloneU220(document.getElementById('app'));
