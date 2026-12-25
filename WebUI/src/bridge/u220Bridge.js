import { createUniversalSynthBridge } from '@abdsynths/shared/standalone-host';
import {
  buildDefaultRomplerFlatState, extractRomplerPatchMeta, flattenRomplerStateJson,
} from '@abdsynths/shared/components/SynthEngines/StructuredRompler/romplerStateFlatten.js';
import { U220_FACTORY_PRESETS, U220_PARAM_INDEX } from './u220Presets.js';
import { ensureNativeBank } from './rpcResult.js';

const FX_DEFAULTS = {
  'chorus.enabled': 1, 'chorus.mode': 0, 'chorus.rate': 0.35, 'chorus.depth': 0.45, 'chorus.mix': 0.25,
  'reverb.enabled': 1, 'reverb.program': 2, 'reverb.mix': 0.28, 'dac32k.enabled': 1,
};
const FX_KEYS = Object.keys(FX_DEFAULTS);

export function createU220Bridge() {
  return createUniversalSynthBridge({
    descriptor: {
      typeId: 'u220_synth',
      displayName: 'ABDRU220 (Roland U-220 / U-110 / CM-32P)',
      supportsDrumMode: true,
      supportsBankArchives: true,
    },
    defaultState: { ...buildDefaultRomplerFlatState({ filterModel: 5, filterCutoffHz: 16000 }), ...FX_DEFAULTS },
    paramIndexMap: U220_PARAM_INDEX,
    factoryPresets: U220_FACTORY_PRESETS,
    processorName: 'abd-universal-wasm-processor',
    workletUrls: ['/wasm/universalSynthWorklet.js', './wasm/universalSynthWorklet.js'],
    wasmUrls: ['/wasm/abdru220_dsp.wasm', './wasm/abdru220_dsp.wasm'],
    bankFetchUrls: ['./banks/Roland_U110_U220.abdbank', '/banks/Roland_U110_U220.abdbank'],
    parseStateJson: (str, parsed) => {
      const flat = flattenRomplerStateJson(str, 'u220_synth');
      if (Array.isArray(parsed.fx)) {
        FX_KEYS.forEach((k, i) => {
          const v = Number(parsed.fx[i]);
          if (Number.isFinite(v)) flat[k] = v;
        });
      }
      const meta = extractRomplerPatchMeta(str);
      return { flat, patchMeta: (meta?.partials?.length || meta?.populatedDrumNotes?.length) ? meta : null };
    },
    customMethods: ({ rpc, isNative }) => ({
      ensureWaveBankLoaded: async () => (isNative ? ensureNativeBank(rpc) : true),
    }),
  });
}
