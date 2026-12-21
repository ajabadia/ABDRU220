/**
 * ABDRU220 Dual-Host Bridge (Native WebView2 RPC + Web AudioWorklet WASM fallback).
 * Strictly < 150 lines.
 */
import { BaseWasmAudioBridge } from '@abdsynths/shared/utils';

const U220_DEFAULT_STATE = {
  level: 0.88, pan: 0, 'p1.level': 0.92, 'p1.cutoffHz': 16000, 'p1.resonance': 0.08,
  'p1.coarse': 0, 'p1.fine': 0, 'p1.ampAttackMs': 2, 'p1.ampDecayMs': 120, 'p1.ampSustain': 0.72, 'p1.ampReleaseMs': 260,
  'chorus.enabled': 1, 'chorus.mode': 0, 'chorus.rate': 0.35, 'chorus.depth': 0.45, 'chorus.mix': 0.25,
  'reverb.enabled': 1, 'reverb.program': 2, 'reverb.mix': 0.28,
};

export function createU220Bridge() {
  const native = typeof window !== 'undefined' ? window.__ABD_BRIDGE__ : null;
  const isNative = Boolean(native);
  const state = { ...U220_DEFAULT_STATE };
  const listeners = new Set();
  let presetName = 'A.PIANO 1';
  let wasm = null;

  const emit = () => { const snap = { ...state }; listeners.forEach((fn) => fn(snap)); };

  async function ensureWasm() {
    if (isNative || wasm) return;
    wasm = new BaseWasmAudioBridge({
      processorName: 'u220-wasm-processor',
      workletUrls: ['/wasm/u220Worklet.js', './wasm/u220Worklet.js'],
      wasmUrls: ['/wasm/abdru220_dsp.wasm', './wasm/abdru220_dsp.wasm'],
    });
    wasm.onMessage?.((msg) => {
      if (msg?.type === 'WASM_READY' && typeof fetch === 'function') {
        void fetch('./banks/Roland_U110_U220.abdbank')
          .then((r) => (r?.ok ? r.arrayBuffer() : null))
          .then((buf) => { if (buf?.byteLength) wasm?.post?.({ type: 'MOUNT_BANK', binary: buf }); })
          .catch(() => {});
      }
    });
    await wasm.initAudio();
  }

  return {
    isNative,
    getDescriptor: () => ({ typeId: 'u220_synth', displayName: 'ABDRU220 (Roland U-220 / U-110 / CM-32P)', supportsDrumMode: true, supportsBankArchives: true }),
    getState: () => ({ ...state }),
    getParam: (k) => state[k] ?? 0,
    setParam: (k, v) => {
      state[k] = Number(v);
      if (isNative) native.setParam?.(k, Number(v));
      else wasm?.post?.({ type: 'SET_STATE_JSON', stateJson: JSON.stringify({ [k]: Number(v) }) });
      emit();
    },
    getPresetName: () => presetName,
    listFactoryPresets: () => ['A.PIANO 1', 'A.PIANO 3', 'A.PIANO 5', 'E.PIANO 1', 'VIB 2', 'SLAP 1', 'STRINGS 1', 'FANTASIA'],
    loadFactoryPreset: (idx) => {
      if (isNative) native.callRpc?.('loadFactoryPreset', String(idx));
      else wasm?.post?.({ type: 'SET_STATE_JSON', stateJson: JSON.stringify({ factoryPresetIndex: idx }) });
      emit();
      return true;
    },
    noteOn: (note, vel = 0.85) => {
      if (isNative) native.noteOn?.(note, vel);
      else void ensureWasm().then(() => wasm?.post?.({ type: 'NOTE_ON', note, velocity: vel }));
    },
    noteOff: (note) => {
      if (isNative) native.noteOff?.(note);
      else wasm?.post?.({ type: 'NOTE_OFF', note });
    },
    allNotesOff: () => {
      if (isNative) native.callRpc?.('allNotesOff', '');
      else wasm?.post?.({ type: 'ALL_NOTES_OFF' });
    },
    onStateChange: (fn) => { listeners.add(fn); return () => listeners.delete(fn); },
    destroy: () => { listeners.clear(); wasm?.destroy?.(); },
  };
}
