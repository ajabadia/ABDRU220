import '@abdsynths/midi-keyb/keyboard.css';
import '@abdsynths/shared/styles';
import './styles/u220-standalone.css';

import {
  createNoticeService, createStandaloneSynthShell, createThemeManager, ensureWorkspaceGate, getThemeFamily,
} from '@abdsynths/shared/components';
import { openHardwareMidiModal } from '@abdsynths/shared/components/BankManager/index.js';
import rolandU220Contract from '@abdsynths/shared/contracts/roland_u220.json';
import { createWorkspaceStorageDriver } from '@abdsynths/shared/utils/BanksStorage/index.js';
import { createU220EnginePanel } from '@abdsynths/shared/components/synth-engines';
import { createDisplayStateBus } from '@abdsynths/shared/components/unit-kit';
import { createU220Bridge } from './bridge/u220Bridge.js';
import { getLocale, initI18n, t } from './i18n/index.js';
import { buildU220NavMenus, createNavRightHud } from './ui/u220NavSetup.js';
import { mountTopLcdBar } from './ui/topLcdBar.js';
import { createU220FxRackController } from './ui/u220FxRack.js';
import { mountStandaloneKeyboard } from './ui/keyboardMount.js';
import { openU220UnifiedBankModal } from './ui/u220BankModal.js';
import { createU220ToolsController } from './ui/u220ToolsModals.js';
import { createU220CompareController, createU220PatchHistory, randomizeU220Patch } from './ui/patchHistory.js';

export async function mountStandaloneU220(rootEl, options = {}) {
  const bridge = options.bridge || createU220Bridge();
  let locale = initI18n(options.locale || getLocale());
  if (bridge.isNative) {
    const gate = await ensureWorkspaceGate({
      synthName: 'ABDRU220', locale, storageDriver: createWorkspaceStorageDriver({}),
      onProvision: () => bridge.rpc('bootstrapWorkspace', {}),
    });
    if (gate?.configured !== true) return null;
  }

  const themeMgr = createThemeManager({ defaultFamily: 'u220', familyStorageKey: 'abdru220.themeFamily', schemeStorageKey: 'abdru220.polarity' });
  let polarity = options.initialPolarity || themeMgr.getRenderedScheme();
  let activeFamily = themeMgr.getFamily();
  const displayBus = createDisplayStateBus({ idleTitle: bridge.getPresetName?.() || 'A.PIANO 1' });
  const compareCtrl = createU220CompareController(bridge, displayBus);
  let panel = null; let shell = null; let kbd = null; let topLcd = null; let compareBtn = null; let patchHistory = null;
  let rafId = 0; let pendingPeaks = null; let hardwareReady = false;
  const fxRack = createU220FxRackController(bridge, () => locale);
  const toolsModals = createU220ToolsController(bridge, {
    getLocale: () => locale, getPolarity: () => polarity, getFamily: () => activeFamily,
    onLocaleChange: setLocaleAll, onSchemeChange: (sch) => applyTheme(activeFamily, sch), onThemeFamilyChange: (fam) => applyTheme(fam, polarity),
  });
  const setNavMenus = () => shell?.navBar?.setMenus?.(buildU220NavMenus({ bulkEnabled: hardwareReady }));

  const hud = createNavRightHud(polarity, locale, {
    onUndo: () => patchHistory?.undo(), onRedo: () => patchHistory?.redo(),
    onInitAudio: () => { void bridge.initAudio(); }, onRouteMode: (m) => { bridge.setRouteMode(m); hud.setRouteMode(m); },
    onScanHardware: () => void openHardwareMidiModal({ contracts: [rolandU220Contract], locale, onStatusChange: (st) => { hardwareReady = Boolean(st?.connected); hud.setHardwareStatus({ connected: hardwareReady, portName: st?.deviceName || '' }); setNavMenus(); } }),
    onToggleTheme: () => applyTheme(activeFamily, polarity === 'dark' ? 'light' : 'dark'),
    onToggleLocale: () => setLocaleAll(locale === 'es' ? 'en' : 'es'),
  });
  patchHistory = createU220PatchHistory(bridge, { onRestored: () => { panel?.syncFromBridge?.(); topLcd?.sync?.(); }, onStatus: (st) => hud.setHistoryStatus(st) });

  function applyTheme(nextFam, nextPol) {
    if (nextFam) themeMgr.setFamily(nextFam);
    if (nextPol === 'light' || nextPol === 'dark') themeMgr.setScheme(nextPol);
    activeFamily = themeMgr.getFamily(); polarity = themeMgr.getRenderedScheme();
    const id = themeMgr.apply(polarity);
    if (shell) { shell.themeFamily = activeFamily; shell.applyTheme(id); }
    hud.setPolarity(polarity);
    shell?.navBar?.setActiveValues?.({ ...(shell.navBar.options.activeValues || {}), setThemeFamily: activeFamily, switchLocale: locale });
  }

  function setLocaleAll(nextLoc) {
    locale = initI18n(nextLoc);
    hud.setLocale(locale); panel?.setLocale?.(locale); topLcd?.setLocale?.(locale); kbd?.setLocale?.(locale); toolsModals.setLocale(locale); fxRack.setLocale(locale);
    if (compareBtn) compareBtn.textContent = t('navbar.compare');
    if (shell?.navBar) { shell.navBar.setLocale(locale); setNavMenus(); shell.navBar.setActiveValues?.({ ...(shell.navBar.options.activeValues || {}), setThemeFamily: activeFamily, switchLocale: locale }); }
  }

  const handleAction = (action, value) => {
    if (action === 'undo') patchHistory?.undo();
    else if (action === 'redo') patchHistory?.redo();
    else if (action === 'initPatch') bridge.loadFactoryPreset(0);
    else if (action === 'panic') bridge.allNotesOff();
    else if (action === 'compare') compareCtrl.toggle(compareBtn);
    else if (action === 'randomize') randomizeU220Patch(bridge, displayBus);
    else if (action === 'tabPartials') panel?.shell?.selectTab?.('partials', false);
    else if (action === 'tabMod') panel?.shell?.selectTab?.('mod', false);
    else if (action === 'tabFx') fxRack.toggle();
    else if (action === 'openFxTopology') fxRack.openTopology();
    else if (action === 'openUnifiedBankManager') openU220UnifiedBankModal({ bridge, locale });
    else if (action === 'openArpeggiator') toolsModals.openArpeggiator();
    else if (action === 'openPianoRoll') toolsModals.openPianoRoll();
    else if (action === 'openMpcPads') toolsModals.openMpcPads();
    else if (action === 'openMidiEffects') toolsModals.openMidiEffects();
    else if (action === 'openMidiLearn') toolsModals.openMidiLearn?.();
    else if (action === 'openMidiMonitor') toolsModals.openMidiMonitor();
    else if (action === 'diagnosticProbe') toolsModals.openDiagnosticProbe();
    else if (action === 'audioMidiSettings') void toolsModals.openSettings();
    else if (action === 'scanHardware' || action === 'sendBulkDump' || action === 'fetchBulkDump') hud.el.querySelector('[data-el="hw-scan"]')?.click();
    else if (action === 'togglePolarity') applyTheme(activeFamily, polarity === 'dark' ? 'light' : 'dark');
    else if (action === 'setThemeFamily' && value) applyTheme(value, polarity);
    else if (action === 'switchLocale' && value) setLocaleAll(value);
    else if (action === 'toggleKeyboard') document.querySelector('#piano-keyboard .kbd-collapse-btn')?.click();
  };

  const fm = getThemeFamily(activeFamily) || getThemeFamily('u220');
  shell = createStandaloneSynthShell(rootEl, {
    unitId: 'abdru220', themeFamily: activeFamily, initialTheme: polarity === 'light' ? fm.lightId : fm.darkId, initialPolarity: polarity, viewMode: 'unified',
    navBar: {
      brand: { title: 'ABDRU220', subtitle: 'ROLAND U-220 / U-110 / CM-32P' }, brandPosition: 'tabs', locale, menus: buildU220NavMenus(), rightSlot: hud.el, enableGlobalShortcuts: true,
      activeValues: { setThemeFamily: activeFamily, switchLocale: locale },
      aboutDialog: { appName: t('navbar.aboutTitle'), subtitle: t('navbar.aboutSubtitle'), version: '0.1.0', repo: 'ajabadia/ABDRU220', imageSrc: './assets/models/roland-u220.webp' },
      onAction: handleAction,
    },
    onThemeChange: (id, pol) => { document.body?.setAttribute('data-theme', id); hud.setPolarity(pol); },
  });
  applyTheme(activeFamily, polarity);
  shell.bodyEl.classList.add('u220-body', 'abd-theme-bg');
  topLcd = mountTopLcdBar(shell.topStripEl, bridge, { onAction: handleAction, displayBus });
  createNoticeService({ host: shell.topStripEl, t });
  panel = createU220EnginePanel(shell.bodyEl, bridge, { engineTypeId: 'u220_synth', locale, showHeaderBar: false, showTabBar: false });
  compareBtn = document.createElement('button'); compareBtn.type = 'button'; compareBtn.className = 'abd-engine-btn';
  compareBtn.setAttribute('aria-pressed', 'false'); compareBtn.textContent = t('navbar.compare');
  compareBtn.addEventListener('click', () => compareCtrl.toggle(compareBtn));
  topLcd?.mountTelemetry({ compareBtn });
  const fxHost = document.createElement('div'); fxHost.id = 'u220-fx-rack-host';
  shell.keyboardEl?.parentElement?.insertBefore(fxHost, shell.keyboardEl);
  fxRack.mount(fxHost);
  kbd = mountStandaloneKeyboard(shell.keyboardEl, bridge, { locale, onNoteInput: (n, down, v) => toolsModals.handleKeyboardNote(n, down, v) });

  const unsubs = [
    bridge.onStateChange?.(() => { topLcd?.sync(); fxRack.sync(); }),
    bridge.onAudioStatus?.((st, d) => hud.setAudioStatus(st, d)),
    bridge.onMidiActivity?.((m) => hud.midiLed?.pulse(m)),
    bridge.onTelemetry?.((tel) => {
      hud.voicesPill.setValue(`${tel.activeVoices ?? 0}/16`);
      pendingPeaks = [tel.peakL ?? 0, tel.peakR ?? 0];
      if (!rafId && typeof requestAnimationFrame === 'function') rafId = requestAnimationFrame(() => { rafId = 0; if (pendingPeaks) hud.vuMeter.setLevels(pendingPeaks[0], pendingPeaks[1]); });
    }),
  ];
  shell.registerCleanup(() => {
    if (rafId && typeof cancelAnimationFrame === 'function') cancelAnimationFrame(rafId);
    unsubs.forEach((u) => u?.()); fxRack.destroy(); toolsModals.destroy(); patchHistory.destroy(); topLcd?.destroy?.(); panel?.destroy?.(); kbd?.destroy?.(); hud.destroy(); themeMgr.destroy(); displayBus.destroy();
    if (!options.bridge) bridge.destroy?.();
  });
  toolsModals.startMidiLearn?.(); document.body?.classList.add('is-ready');
  return { shell, panel, bridge, kbd, destroy: () => shell.destroy() };
}

if (typeof document !== 'undefined' && document.getElementById('app')) void mountStandaloneU220(document.getElementById('app'));
