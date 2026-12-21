#!/usr/bin/env python3
"""Generate 64 curated Roland U-220 / U-110 factory tone specs from Roland_U110_U220.abdbank."""
import json, zipfile

BANK = r"D:\desarrollos\ABDSynths\ABDMCX0X\WebUI\public\banks\Roland_U110_U220.abdbank"
OUT = r"D:\desarrollos\ABDSynths\ABDShared\Code\SynthEngines\StructuredRompler\U220FactoryPresets.gen.h"

with zipfile.ZipFile(BANK, "r") as z:
    m = json.loads(z.read("manifest.json").decode("utf-8"))

# Pick 64 distinct main tones (skipping raw single-zone ' Z1'/' B1' duplicates)
tones = [t for t in m["tones"] if not any(s in t["name"] for s in (" Z", " B"))]
if len(tones) < 64:
    tones = m["tones"][:64]
# Spread evenly across all main tones to cover Piano, EP, Vibes, Bass, Guitar, Organ, Strings, Brass, Winds, Choir, Synth
step = max(1, len(tones) // 64)
picked = []
seen = set()
for i in range(0, len(tones), step):
    t = tones[i]
    if t["name"] not in seen:
        seen.add(t["name"])
        picked.append(t)
    if len(picked) == 64:
        break
for t in tones:
    if len(picked) == 64:
        break
    if t["name"] not in seen:
        seen.add(t["name"])
        picked.append(t)

lines = [
    "// AUTO-GENERATED FILE — DO NOT EDIT MANUALLY.",
    "// Source: Roland_U110_U220.abdbank (64 curated U-220 / U-110 RS-PCM factory tones)",
    "#pragma once",
    "#include <array>",
    "#include <cstdint>",
    "",
    "namespace abd::rompler::u220 {",
    "",
    "struct U220ToneSpec {",
    "    const char* name;",
    "    const char* waveId;",
    "    int category;",
    "    std::int8_t coarse;",
    "    std::uint16_t cutoffHz;",
    "    std::uint16_t relMs;",
    "};",
    "",
    "inline constexpr int kNumFactoryTones = 64;",
    "",
    "inline constexpr std::array<U220ToneSpec, kNumFactoryTones> kFactoryTones {{",
]
for t in picked:
    name = t["name"].replace("\\", "\\\\").replace('"', '\\"')
    p0 = (t.get("partials") or [{}])[0]
    wid = p0.get("waveId", "w_0_000")
    cat = int(t.get("categoryId", 0))
    if cat < 0 or cat > 9: cat = 0
    coarse = int(p0.get("coarseSemitones", 0))
    cut = 16000
    rel = 260
    nl = name.lower()
    if any(k in nl for k in ("str", "pad", "choir", "vox", "fant", "atmo")): rel = 650; cut = 11000
    elif any(k in nl for k in ("bass", "slap", "fret")): rel = 180; cut = 12000
    elif any(k in nl for k in ("org",)): rel = 120; cut = 14000
    lines.append(f'    {{ "{name}", "{wid}", {cat}, {coarse}, {cut}u, {rel}u }},')
lines += ["}};", "", "} // namespace abd::rompler::u220", ""]

open(OUT, "w", encoding="utf-8", newline="\n").write("\n".join(lines))
print(f"OK: {len(picked)} U-220 presets -> {OUT} ({len(lines)} lines)")
print("First 8:", [t["name"] for t in picked[:8]])
print("Last 8:", [t["name"] for t in picked[-8:]])
