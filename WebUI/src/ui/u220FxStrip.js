/**
 * ABDRU220 — Roland Stereo Chorus & Digital Reverb strip (8 DSP FX params, LCD-wired).
 * Strictly < 80 lines. 0 #hex color literals.
 */
import { UnitBindingScope, createKitCard, mountKitKnob, mountKitSegmented, mountKitToggle } from '@abdsynths/shared/components/unit-kit';

const CHORUS_MODES = ['C1', 'C2', 'C3', 'FB', 'FLG', 'SH', 'DIM', 'ST'];
const REVERB_PROGS = ['RM1', 'RM2', 'HL1', 'HL2', 'PLT', 'DLY', 'PAN', 'GAT'];

export function mountU220FxStrip(hostEl, bridge, options = {}) {
  const scope = new UnitBindingScope();
  const wrap = document.createElement('div');
  wrap.className = 'abd-kit-grid-2 u220-fx-strip';
  hostEl.appendChild(wrap);
  const opts = { locale: options.locale || 'es', onParamInput: options.onParamInput };

  const cCh = createKitCard(wrap, { id: 'u220-chorus', title: 'Roland Stereo Chorus' });
  const chTop = document.createElement('div'); chTop.className = 'abd-kit-row';
  const chKnobs = document.createElement('div'); chKnobs.className = 'abd-kit-controls';
  cCh.bodyEl.append(chTop, chKnobs);
  mountKitToggle(chTop, scope, bridge, { key: 'chorus.enabled', label: 'Activo', default: 1 }, opts);
  mountKitSegmented(chTop, scope, bridge, { key: 'chorus.mode', label: 'Modo', choices: CHORUS_MODES, default: 0 }, opts);
  for (const [key, label, def] of [['chorus.rate', 'Vel.', 0.35], ['chorus.depth', 'Prof.', 0.45], ['chorus.mix', 'Mezcla', 0.25]]) {
    mountKitKnob(chKnobs, scope, bridge, { key, label, min: 0, max: 1, defaultValue: def }, { ...opts, size: 'sm' });
  }

  const cRv = createKitCard(wrap, { id: 'u220-reverb', title: 'Roland Digital Reverb' });
  const rvTop = document.createElement('div'); rvTop.className = 'abd-kit-row';
  const rvKnobs = document.createElement('div'); rvKnobs.className = 'abd-kit-controls';
  cRv.bodyEl.append(rvTop, rvKnobs);
  mountKitToggle(rvTop, scope, bridge, { key: 'reverb.enabled', label: 'Activo', default: 1 }, opts);
  mountKitSegmented(rvTop, scope, bridge, { key: 'reverb.program', label: 'Programa', choices: REVERB_PROGS, default: 2 }, opts);
  mountKitToggle(rvTop, scope, bridge, { key: 'dac32k.enabled', label: 'DAC 32 kHz', default: 1 }, opts);
  mountKitKnob(rvKnobs, scope, bridge, { key: 'reverb.mix', label: 'Mezcla', min: 0, max: 1, defaultValue: 0.28 }, { ...opts, size: 'sm' });

  const sync = (st) => scope.syncAll(st || bridge.getState?.() || {});
  const unsub = bridge.onStateChange?.(sync);
  sync();
  return { el: wrap, sync, destroy: () => { unsub?.(); scope.destroy(); wrap.remove(); } };
}
