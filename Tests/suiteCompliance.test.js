import { describe, it, expect } from 'vitest';
import fs from 'node:fs';
import path from 'node:path';

const ROOT = path.resolve(__dirname, '..');

describe('ABDRU220 Suite Compliance', () => {
  it('has all 4 mandatory docs', () => {
    for (const f of ['README.md', 'CHANGELOG.md', 'ROADMAP.md', 'HANDOFF.md']) {
      expect(fs.existsSync(path.join(ROOT, f))).toBe(true);
    }
  });

  it('has boot splash with roland-u220.webp in WebUI/index.html', () => {
    const html = fs.readFileSync(path.join(ROOT, 'WebUI/index.html'), 'utf8');
    expect(html).toContain('abd-boot-splash');
    expect(html).toContain('roland-u220.webp');
  });

  it('keeps main.js under 150 lines and standalone CSS with 0 color literals', () => {
    const mainLines = fs.readFileSync(path.join(ROOT, 'WebUI/src/main.js'), 'utf8').split(/\r?\n/).length;
    expect(mainLines).toBeLessThan(150);
    const css = fs.readFileSync(path.join(ROOT, 'WebUI/src/styles/u220-standalone.css'), 'utf8');
    expect(css).not.toMatch(/#[0-9a-fA-F]{3,8}\b|rgba?\(|hsla?\(/);
  });

  it('keeps all C++ plugin files under 300 lines', () => {
    const dir = path.join(ROOT, 'Source/Plugin');
    for (const f of fs.readdirSync(dir)) {
      const n = fs.readFileSync(path.join(dir, f), 'utf8').split(/\r?\n/).length;
      expect(n, f).toBeLessThan(300);
    }
  });
});
