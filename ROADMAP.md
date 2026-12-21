# Roadmap — ABDRU220 (Roland U-220 / U-110 / CM-32P)

## Completed (v0.1.0)
- [x] **Fase 0 (DSP + PluginWrapper)**: `u220_synth` in `ABDShared::StructuredRompler` with 64 RS-PCM factory tones, `DspRolandJvChorus` + `DspRolandBossReverb`, `CLAP` / `VST3` / `VST2` / `Standalone`, `ABDRU220_DrySmoke` (`14/14 PASS`).
- [x] **Fase 1 (WebUI + WASM + Disk-First)**: `abdru220_dsp.wasm`, UnitKit v2 UI, `u220`/`u220-light` themes, `.abd-boot-splash`, `MidiMonitorModal`, `WORKING FOLDER` seeding (`Roland_U110_U220.abdbank` + `Roland_U110_Drums.abdbank`).
- [x] **Fase 2 (ABDMCX0X Zero-Leakage)**: Dedicated `u220_synth` (index `24`) in `ABDMCX0X`, isolating `roland_u110_u220` from `Structured Rompler`.

## Planned (v0.2.0+)
- [ ] **SN-U110 PCM Expansion Cards**: Dedicated bank packs for SN-U110-01 through SN-U110-15 cards.
- [ ] **U-220 SysEx Patch/Timbre Dump Codec**: Bidirectional Roland `41 dev 2B` SysEx import/export.
- [ ] **Multi-Timbral Patch Mode (6+1 Rhythm Parts)**: Full U-220 6-part + Rhythm split/layer editor.
