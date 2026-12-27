# ABDRU220 — Roland U-220 / U-110 / CM-32P RS-PCM Sound Module

Sintetizador/rompler virtual **0 % JUCE** de la familia **ABDSynths** que emula la serie **Roland RS-PCM (U-220 / U-110 / CM-32P)**: **506 tonos** y **410 ondas PCM** reales (ROMs internas + tarjetas `SN-U110`) más kit de percusión (`Roland_U110_Drums.abdbank`), motor de lectura PCM de 4 parciales con envolventes TVA/TVF, LFO, efectos Roland (Chorus + Reverb) y compatibilidad con `ABDMCX0X` (donde combinado con `ABDRMT32` forma un **CM-64** completo).

## Arquitectura
- **Motor DSP compartido:** `ABDShared::StructuredRompler` en perfil dedicado `u220_synth` (análogo a `jv880_synth`), con lectura PCM de alta precisión, filtro TVF resonante, envolventes ADSR y efectos canónicos `DspRolandJvChorus` + `DspRolandBossReverb`.
- **Bancos PCM (Disk-First):**
  - `Roland_U110_U220.abdbank` (506 tonos, 410 ondas PCM reales + tarjetas `SN-U110-08/09`)
  - `Roland_U110_Drums.abdbank` (87 ondas de percusión + Drum Kit)
- **Formatos objetivo:** Standalone (`1024×768`), VST3, CLAP, VST2, WASM (`AudioWorklet`) e integración dedicada Zero-Leakage en `ABDMCX0X` (`u220_synth`).
- **WebUI:** UnitKit v2, tema propio `u220` / `u220-light`, `SynthNavBar` + HUD, LCD bidireccional, `UnifiedBankModal`, `MidiMonitorModal`, `FxRack`, `@abdsynths/midi-keyb` y `.abd-boot-splash` (`roland-u220.webp`).

## Documentación del proyecto
- [CHANGELOG.md](./CHANGELOG.md) — historial de versiones
- [ROADMAP.md](./ROADMAP.md) — fases de desarrollo y estado
- [HANDOFF.md](./HANDOFF.md) — contexto técnico para retomar trabajo

## Paso 0 — SDKs y Bancos (`WORKING FOLDER`)

1. En un clon limpio de `ABDShared`, poblar los 7 SDKs fijados:
   ```bash
   node ../ABDShared/Scripts/ci/bootstrap_ci_workspace.mjs --skip-workspace
   ```
2. Hidratar bancos en `WORKING FOLDER`:
   ```bash
   node ../ABDShared/Scripts/abd-tools.mjs banks:hydrate --product abdru220
   ```
