import { PARAMETERS_SPEC } from '../contracts/registry.gen.js';
/**
 * ABDRU220 — 64 factory tone names & 24 parameter index map (mirrors U220PluginAdapter.cpp).
 */
export const U220_FACTORY_PRESETS = [
  'A.PIANO 1', 'A.PIANO 3', 'A.PIANO 5', 'A.PIANO 7', 'A.PIANO 9', 'E.PIANO 1', 'E.PIANO 3', 'E.PIANO 5',
  'VIB 2', 'BELL 1', 'BELL 3', 'MARIMBA', 'A.GUITAR 2', 'A.GUITAR 4', 'E.GUITAR 1', 'E.GUITAR 3',
  'SLAP 1', 'SLAP 3', 'SLAP 5', 'SLAP 7', 'SLAP 9', 'SLAP 11', 'FINGERED 1', 'PICKED 1',
  'FRETLESS 1', 'AC.BASS', 'SYN.BASS 2', 'CHOIR 1', 'CHOIR 3', 'STRINGS 1', 'STRINGS 3', 'E.ORGAN 1',
  'E.ORGAN 3', 'E.ORGAN 5', 'E.ORGAN 7', 'E.ORGAN 9', 'E.ORGAN 11', 'E.ORGAN 13', 'SOFT TP 2', 'TP / TRB 1',
  'TP / TRB 3', 'TP / TRB 5', 'SAX 1', 'SAX 3', 'SAX 5', 'BRASS 2', 'BRASS 4', 'FLUTE 1',
  'SHAKU 1', 'DRUMS', 'JIG', 'TABLE', 'FANTASIA', 'SYN CHOIR', 'L.CALLIOPE', 'METAL HIT',
  'STRINGPAD1', 'PIZZAGOGO', 'SYNTH HARP', 'PULSEWAVE2', 'SAW WAVE 1', 'PIZZ', 'BREATH', 'SPECTRUM 1',
];

export const U220_PARAM_INDEX = Object.freeze(Object.fromEntries(PARAMETERS_SPEC.parameters.map((p) => [p.id, p.index])));
