import '@abdsynths/midi-keyb/keyboard.css';
import '@abdsynths/shared/styles';
import './styles/u220-standalone.css';

import { createStandaloneSynthShell, createThemeManager, MidiMonitorModal } from '@abdsynths/shared/components';
import { createU220EnginePanel } from '@abdsynths/shared/components/synth-engines';
import { createKeyboard } from '@abdsynths/midi-keyb';
import { createU220Bridge } from './bridge/u220Bridge.js';
import { mountU220FxStrip } from './ui/u220FxStrip.js';

export async function mountStandaloneU220(rootEl, options = {}) {
  const bridge = options.bridge || createU220Bridge();
  const themeMgr = createThemeManager({ defaultFamily: 'u220', familyStorageKey: 'abdru220.themeFamily', schemeStorageKey: 'abdru220.polarity' });
  const midiMon = new MidiMonitorModal();

  const shell = createStandaloneSynthShell(rootEl, {
    appName: 'ABDRU220',
    subtitle: 'Roland U-220 / U-110 / CM-32P RS-PCM',
    themeManager: themeMgr,
    aboutDialog: {
      appName: 'ABDRU220',
      subtitle: 'Roland U-220 / U-110 / CM-32P RS-PCM Sound Module',
      version: '0.1.0',
      repo: 'ajabadia/ABDRU220',
      imageSrc: './assets/models/roland-u220.webp',
    },
    menus: [
      { id: 'tools', label: 'Herramientas', items: [{ id: 'midi-monitor', label: 'MIDI Monitor...', onSelect: () => midiMon.open() }] },
    ],
  });

  const panel = createU220EnginePanel(shell.bodyEl, bridge, { engineTypeId: 'u220_synth', locale: 'es', showHeaderBar: true });
  const fxStrip = mountU220FxStrip(shell.bodyEl, bridge, { locale: 'es', onParamInput: panel?.lcdApi?.onParamInput });
  const kbd = createKeyboard(shell.keyboardEl, {
    octaves: 5,
    startOctave: 2,
    onNoteOn: (n, v) => { midiMon.log?.({ dir: 'INT', bytes: [0x90, n, Math.round(v * 127)] }); bridge.noteOn(n, v); },
    onNoteOff: (n) => { midiMon.log?.({ dir: 'INT', bytes: [0x80, n, 0] }); bridge.noteOff(n); },
    onPitchBend: (v) => bridge.setPitchBend?.(v),
    onModWheel: (v) => bridge.setModWheel?.(v),
    onSustain: (down) => bridge.setSustainPedal?.(down),
  });

  shell.registerCleanup(() => { midiMon.destroy?.(); fxStrip?.destroy?.(); panel?.destroy?.(); kbd?.destroy?.(); themeMgr.destroy(); bridge.destroy?.(); });
  document.body?.classList.add('is-ready');
  return { shell, panel, bridge, kbd, destroy: () => shell.destroy() };
}

if (typeof document !== 'undefined' && document.getElementById('app')) void mountStandaloneU220(document.getElementById('app'));
