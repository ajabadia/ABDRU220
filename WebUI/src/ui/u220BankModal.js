import '@abdsynths/shared/components/BankManager/unifiedBank.css';
import {
  UnifiedBankModal, createWorkspacePropertiesSaver, decodeAbdbankForRegistry, ensureWorkspaceGate,
} from '@abdsynths/shared/components/BankManager/index.js';
import { createWorkspaceStorageDriver } from '@abdsynths/shared/utils/BanksStorage/index.js';
import { encodeCoverToWebpDataUrl, scanWorkspace, storeCoverDataUrl } from '@abdsynths/bank-manager-workspace';
import { t } from '../i18n/index.js';

export const U220_SCOPE_MODELS = ['abdru220', 'abd-ru220', 'roland-u220', 'roland-u110', 'roland_u110_u220', 'abd-mcx0x'];
export const U220_CATALOG = [
  { modelId: 'abdru220', modelName: 'ABDRU220', brand: 'ABDSynths' },
  { modelId: 'roland-u220', modelName: 'Roland U-220 / U-110 / CM-32P', brand: 'Roland' },
  { modelId: 'abd-mcx0x', modelName: 'ABDMCX0X', brand: 'ABDSynths' },
];

const u220Registry = {
  async decodeFile(bytes, hints) {
    return decodeAbdbankForRegistry(bytes, hints, 'abdru220', 'U-220');
  },
};

export function openU220UnifiedBankModal({ bridge, locale = 'es', onClose } = {}) {
  const storageDriver = createWorkspaceStorageDriver({});
  let modal = null;
  let workspaceRoot = '';
  let mountedBankRel = '';
  const buildBuiltIns = () => [{
    relPath: 'builtin:u220_factory', id: 'u220-factory', name: 'Roland U-220 / U-110 Factory (64 Tones)',
    bankName: 'Roland U-220 / U-110 Factory (64 Tones)', brand: 'Roland / ABDSynths', modelId: 'abdru220', modelName: 'ABDRU220',
    kind: 'Banks', origin: 'factory', author: 'Roland U-220', presetCount: 64,
    presets: (bridge?.getFactoryPresetMeta?.() || []).map((p, idx) => ({ index: idx, programIndex: p.index ?? idx, name: p.name || `Tone ${idx + 1}`, category: 'U-220' })),
  }];

  const refreshWorkspace = async () => {
    let cfg = await storageDriver.getConfig?.().catch(() => null);
    if (!cfg?.configured || !cfg?.banksRootDir || cfg?.exists === false) {
      cfg = await ensureWorkspaceGate({ storageDriver, locale, synthName: 'ABDRU220', onProvision: () => bridge?.rpc?.('bootstrapWorkspace', {}) });
      if (cfg?.configured !== true) return;
    }
    workspaceRoot = String(cfg?.banksRootDir || '').replace(/\\/g, '/').replace(/\/+$/, '');
    const result = await scanWorkspace({ driver: storageDriver, registry: u220Registry, scopeModels: U220_SCOPE_MODELS, modelCatalog: U220_CATALOG }).catch(() => ({ banks: [] }));
    const wsBanks = Array.isArray(result?.banks) ? result.banks : [];
    modal?.setWorkspaceData({ banks: wsBanks, builtInBanks: buildBuiltIns() });
  };

  modal = new UnifiedBankModal({
    modelId: 'abdru220', locale, badge: 'U-220', title: t('modals.bankTitle'),
    size: 'xl', mode: 'modal', closedby: 'any', closeLabel: t('modals.close'),
    scopeModels: U220_SCOPE_MODELS, modelCatalog: U220_CATALOG, builtInBanks: buildBuiltIns(), banks: [],
    onRefresh: async () => refreshWorkspace(),
    ...createWorkspacePropertiesSaver({ storageDriver, defaultModelId: 'abdru220', encodeCover: encodeCoverToWebpDataUrl, storeCoverDataUrl, onSaved: refreshWorkspace }),
    getBankPresets: async (bank) => {
      if (Array.isArray(bank?.presets) && bank.presets.length) return bank.presets;
      if (Array.isArray(bank?.presetNames) && bank.presetNames.length) {
        return bank.presetNames.map((name, idx) => ({ index: idx, programIndex: idx, name: String(name || `Tone ${idx + 1}`), category: 'U-220' }));
      }
      return bank?.isBuiltIn ? buildBuiltIns()[0].presets : [];
    },
    onLoadSlot: async (slot, slotIdx, bank) => {
      if (!slot) return false;
      const rel = String(bank?.relPath || '');
      if (bank && !bank.isBuiltIn && rel && !rel.startsWith('builtin:') && mountedBankRel !== rel && workspaceRoot) {
        await bridge?.rpc?.('mountBankFromFile', { filePath: `${workspaceRoot}/${rel.replace(/\\/g, '/').replace(/^\/+/, '')}` }).catch(() => {});
        mountedBankRel = rel;
        await bridge?.refreshNativePresets?.().catch(() => {});
      }
      const idx = Number.isFinite(Number(slot?.programIndex)) ? Number(slot.programIndex) : Number(slot?.index ?? slotIdx);
      if (Number.isFinite(idx)) { await bridge?.loadFactoryPreset?.(idx); return true; }
      return false;
    },
    onClose,
  });
  modal.open();
  void refreshWorkspace();
  return modal;
}
