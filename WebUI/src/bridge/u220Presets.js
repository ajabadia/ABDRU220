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

export const U220_PARAM_INDEX = {
  level: 0, pan: 1, 'p1.level': 2, 'p1.cutoffHz': 3, 'p1.resonance': 4, 'p1.coarse': 5, 'p1.fine': 6,
  'p1.ampAttackMs': 7, 'p1.ampDecayMs': 8, 'p1.ampSustain': 9, 'p1.ampReleaseMs': 10,
  'p2.enabled': 11, 'p2.level': 12, 'p2.cutoffHz': 13, 'lfo1.rate': 14, 'lfo1.depth': 15,
  'chorus.enabled': 16, 'chorus.mode': 17, 'chorus.rate': 18, 'chorus.depth': 19, 'chorus.mix': 20,
  'reverb.enabled': 21, 'reverb.program': 22, 'reverb.mix': 23, 'dac32k.enabled': 24,
};
