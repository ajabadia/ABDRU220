# Changelog — ABDRU220

## [0.1.1] - 2026-12-21
### Changed
- **Audit Remediation & Dual-Host WebUI**: Added `DiagnosticSignalProbe`, lock-free `SpscQueue<UiCommand>`, `choc::json` RPCs, multi-bank `.abdbank` mounting, `SET_PARAM_KEY` in `u220Worklet.js`, canonical `StandaloneSynthShell`, `ensureWorkspaceGate`, `MultiBusFxRackModal`, `openHardwareMidiModal`, `WORKING FOLDER` `_covers/` seeding, and verified `pnpm test` (`4/4`) + full `build.bat`.

## [0.1.0] - 2026-12-21
### Added
- **DSP Engine (`u220_synth`)**: Promoted `U220FactoryPresets.gen.h` (64 curated U-220 / U-110 RS-PCM tones mapped to `roland_u110_u220`) and `configureAsU220()` into `ABDShared::StructuredRompler`.
- **Native PluginWrapper (`0% JUCE`)**: Built `ABDRU220.clap`, `ABDRU220.vst3`, `ABDRU220.dll` (VST2), and `ABDRU220.exe` (Standalone `1024x768`) with `DspRolandJvChorus` and `DspRolandBossReverb`.
- **WASM / WebUI**: Built standalone `abdru220_dsp.wasm` via `WasmWrapper.cmake`, `u220Worklet.js`, `u220Bridge.js`, `.abd-boot-splash` (`roland-u220.webp`), `MidiMonitorModal`, `createU220EnginePanel`, and themes `u220` / `u220-light`.
- **Disk-First Factory Banks**: Seeded `WORKING FOLDER/ABDSynths/ABDRU220/Banks/Factory/` with `Roland_U110_U220.abdbank` (410 waves, 506 tones) and `Roland_U110_Drums.abdbank` (87 waves, 1 kit).
- **Zero-Leakage ABDMCX0X Integration**: Registered `u220_synth` (index `24`) in `McxEngineRegistry`, isolated `roland_u110_u220` out of `Structured Rompler`.
- **QA & Smoke Tests**: `ABDRU220_DrySmoke.exe` (`14/14 PASS`, 410 waves mounted, 5/5 presets finite non-silent stereo audio) and `Tests/suiteCompliance.test.js` (`4/4 PASS`).
