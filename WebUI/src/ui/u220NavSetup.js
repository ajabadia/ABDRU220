import {
  buildStandardHardwareSubmenu, buildStandardHelpMenu, buildStandardViewMenu,
} from '@abdsynths/shared/components';

export function buildU220NavMenus({ bulkEnabled = false } = {}) {
  return [
    {
      name: 'File', nameEs: 'Archivo',
      items: [
        { label: 'Init Patch', labelEs: 'Inicializar Patch', action: 'initPatch', shortcut: 'Ctrl+N' },
        { label: 'Workspace Backup...', labelEs: 'Copia de Seguridad Workspace...', action: 'openWorkspaceBackup' },
      ],
    },
    {
      name: 'Edit', nameEs: 'Editar',
      items: [
        { label: 'Panic (All Notes Off)', labelEs: 'Panic (All Notes Off)', action: 'panic', shortcut: 'Ctrl+Q' },
      ],
    },
    {
      name: 'Tools', nameEs: 'Herramientas',
      items: [
        buildStandardHardwareSubmenu({ deviceLabel: 'Roland U-220 / U-110 / CM-32P', bulkEnabled }),
        { separator: true },
        { label: 'MultiBus FX Rack...', labelEs: 'Rack de Efectos MultiBus...', action: 'openFxRack' },
        { label: 'MIDI Monitor...', labelEs: 'Monitor MIDI...', action: 'openMidiMonitor', shortcut: 'Ctrl+Shift+L' },
      ],
    },
    buildStandardViewMenu({ toggleKeyboard: true }),
    buildStandardHelpMenu({ aboutLabel: 'About ABDRU220...', aboutLabelEs: 'Acerca de ABDRU220...' }),
  ];
}
