"""
Build Roland_SN_U110_01_PipeOrgan_Harpsichord.abdbank from the U-220 SL-01 .7z archive.
Extracts C3 (MIDI 60) for each of the 20 expansion tones, resamples to 32 kHz 16-bit mono PCM,
and packages a compact Zero-Leakage .abdbank for ABDRU220 and ABDMCX0X (u220_synth).
"""
import base64
import json
import math
import os
import re
import shutil
import struct
import tempfile
import wave
import zipfile
import py7zr

ARCHIVE_PATH = r"D:\desarrollos\ABDSynths\_RESOURCES\roland\u110\Roland U-220 (SL-01 Pipe Organ and Harpsicord).7z"
COVER_WEBP = r"D:\desarrollos\ABDSynths\ABDShared\Assets\banks\roland-u220-card.webp"
OUT_BANK_NAME = "Roland_SN_U110_01_PipeOrgan_Harpsichord.abdbank"
TARGET_SR = 32000
MAX_SEC = 4.5


def read_wav_mono_float(path: str) -> tuple[list[float], int]:
    with wave.open(path, "rb") as w:
        ch = w.getnchannels()
        sw = w.getsampwidth()
        sr = w.getframerate()
        n = w.getnframes()
        raw = w.readframes(n)
    out = []
    stride = ch * sw
    limit = (len(raw) // stride) * stride
    for i in range(0, limit, stride):
        acc = 0.0
        for c in range(ch):
            off = i + c * sw
            if sw == 2:
                v = struct.unpack_from("<h", raw, off)[0] / 32768.0
            elif sw == 3:
                b0, b1, b2 = raw[off], raw[off + 1], raw[off + 2]
                iv = b0 | (b1 << 8) | (b2 << 16)
                if iv & 0x800000:
                    iv -= 0x1000000
                v = iv / 8388608.0
            elif sw == 4:
                v = struct.unpack_from("<i", raw, off)[0] / 2147483648.0
            else:
                v = (raw[off] - 128) / 128.0
            acc += v
        out.append(acc / ch)
    return out, sr


def resample_linear(samples: list[float], src_sr: int, dst_sr: int) -> list[float]:
    if src_sr == dst_sr or not samples:
        return samples
    ratio = src_sr / float(dst_sr)
    n_out = max(1, int(len(samples) / ratio))
    last = len(samples) - 1
    out = [0.0] * n_out
    for i in range(n_out):
        pos = i * ratio
        idx = int(pos)
        frac = pos - idx
        s0 = samples[idx]
        s1 = samples[idx + 1] if idx < last else s0
        out[i] = s0 + (s1 - s0) * frac
    return out


def trim_and_normalize(samples: list[float], sr: int) -> list[float]:
    if not samples:
        return samples
    # Remove DC offset
    mean = sum(samples) / len(samples)
    samples = [s - mean for s in samples]
    # Trim leading silence (< -55 dB)
    thresh = 0.0018
    start = 0
    while start < len(samples) - 1 and abs(samples[start]) < thresh:
        start += 1
    samples = samples[start:]
    max_frames = int(sr * MAX_SEC)
    if len(samples) > max_frames:
        samples = samples[:max_frames]
    # Trim trailing silence
    end = len(samples)
    while end > int(sr * 0.25) and abs(samples[end - 1]) < thresh:
        end -= 1
    samples = samples[:end]
    # Normalize peak to -1.5 dBFS (~0.84)
    peak = max((abs(s) for s in samples), default=0.0)
    if peak > 1e-6:
        gain = 0.84 / peak
        samples = [max(-0.999, min(0.999, s * gain)) for s in samples]
    return samples


def find_zero_crossing(samples: list[float], target: int, radius: int = 512) -> int:
    lo = max(1, target - radius)
    hi = min(len(samples) - 2, target + radius)
    best = target
    best_dist = 1e9
    for i in range(lo, hi):
        if samples[i - 1] <= 0.0 < samples[i]:
            d = abs(i - target)
            if d < best_dist:
                best_dist = d
                best = i
    return best


def encode_wav_16bit(samples: list[float], sr: int) -> bytes:
    buf = tempfile.SpooledTemporaryFile()
    with wave.open(buf, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(sr)
        pcm = bytearray(len(samples) * 2)
        for i, s in enumerate(samples):
            iv = max(-32768, min(32767, int(round(s * 32767.0))))
            struct.pack_into("<h", pcm, i * 2, iv)
        w.writeframes(bytes(pcm))
    buf.seek(0)
    return buf.read()


def main() -> None:
    with py7zr.SevenZipFile(ARCHIVE_PATH, "r") as z:
        all_names = z.getnames()
        targets = sorted(n for n in all_names if n.endswith("-060 C3.wav"))

    def sort_key(name: str) -> int:
        m = re.search(r"-o(\d+)-", name)
        return int(m.group(1)) if m else 999

    targets.sort(key=sort_key)
    print(f"Found {len(targets)} C3 tone samples in archive")

    cover_b64 = ""
    if os.path.exists(COVER_WEBP):
        with open(COVER_WEBP, "rb") as f:
            cover_b64 = "data:image/webp;base64," + base64.b64encode(f.read()).decode("ascii")

    wave_pool = []
    tones = []
    wav_blobs: dict[str, bytes] = {}

    with tempfile.TemporaryDirectory() as tmp:
        with py7zr.SevenZipFile(ARCHIVE_PATH, "r") as z:
            z.extract(path=tmp, targets=targets)

        for idx, rel in enumerate(targets):
            full = os.path.join(tmp, rel)
            m = re.search(r"-o(\d+)-([^_]+)_", rel)
            raw_name = m.group(2) if m else f"Tone{idx+1}"
            display_name = re.sub(r"([a-zA-Z])(\d)", r"\1 \2", raw_name).upper()
            is_harpsi = "HARPSI" in display_name

            samples, sr = read_wav_mono_float(full)
            samples = resample_linear(samples, sr, TARGET_SR)
            samples = trim_and_normalize(samples, TARGET_SR)

            wave_id = f"w_sn01_{idx:02d}"
            uri = f"samples/{wave_id}.wav"
            wav_blobs[uri] = encode_wav_16bit(samples, TARGET_SR)

            n_frames = len(samples)
            if is_harpsi:
                loop_s, loop_e, play_mode = 0, max(1, n_frames - 1), "oneshot"
            else:
                loop_s = find_zero_crossing(samples, int(n_frames * 0.35))
                loop_e = find_zero_crossing(samples, int(n_frames * 0.85))
                if loop_e <= loop_s + 256:
                    loop_s, loop_e = int(n_frames * 0.35), max(int(n_frames * 0.85), int(n_frames * 0.35) + 512)
                play_mode = "forward"

            wave_pool.append({
                "id": wave_id,
                "name": f"{display_name} C3",
                "sourceKind": "pcm_zone",
                "rootKey": 60,
                "fineTuneCents": 0.0,
                "loopStartFrame": loop_s,
                "loopEndFrame": loop_e,
                "playMode": play_mode,
                "assetUriLeft": uri,
            })
            tones.append({
                "id": f"tone_sn01_{idx:02d}",
                "name": display_name,
                "subBank": "SN-U110-01 Pipe Organ & Harpsichord",
                "categoryId": 5,
                "category": "Piano etc. / Keys, Pianos & Organs",
                "structureMode": "parallel",
                "outputCharacter": "rompler_16bit_32k",
                "partials": [{
                    "slot": 1,
                    "enabled": True,
                    "sourceKind": "pcm_zone",
                    "waveId": wave_id,
                    "coarseSemitones": 0,
                    "fineCents": 0.0,
                    "oneShotMode": is_harpsi,
                    "pingPongLoop": False,
                }],
            })
            print(f"  [{idx+1:02d}/{len(targets)}] {display_name:14s} -> {n_frames/TARGET_SR:.2f}s ({play_mode})")

    manifest = {
        "schemaVersion": "1.0.0",
        "formatId": "abd_structured_rompler",
        "bankId": "roland_sn_u110_01",
        "bankName": "Roland SN-U110-01 Pipe Organ & Harpsichord",
        "author": "Roland / ABDSynths",
        "targetHardwareFamily": "Roland U-110 / U-220 (SN-U110-01)",
        "description": "Tarjeta de expansión Roland SN-U110-01 (20 tonos: 6 Harpsichord, 6 Positive Organ, 8 Church Organ a 32 kHz 16-bit).",
        "bankProfile": "pcm_multisample",
        "compatibleEngines": ["u220_synth"],
        "coverWebpDataUrl": cover_b64,
        "wavePool": wave_pool,
        "tones": tones,
        "drumKits": [],
    }

    destinations = [
        os.path.join(r"D:\desarrollos\ABDSynths\WORKING FOLDER\ABDSynths\ABDRU220\Banks\Factory", OUT_BANK_NAME),
        os.path.join(r"D:\desarrollos\ABDSynths\ABDMCX0X\WebUI\public\banks", OUT_BANK_NAME),
        os.path.join(r"D:\desarrollos\ABDSynths\ABDMCX0X\WebUI\dist\banks", OUT_BANK_NAME),
    ]
    first_dst = destinations[0]
    os.makedirs(os.path.dirname(first_dst), exist_ok=True)
    with zipfile.ZipFile(first_dst, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=6) as zout:
        zout.writestr("manifest.json", json.dumps(manifest, indent=2, ensure_ascii=False))
        for uri, blob in wav_blobs.items():
            zout.writestr(uri, blob)

    size_mb = os.path.getsize(first_dst) / (1024 * 1024)
    print(f"Created {first_dst} ({size_mb:.2f} MB)")

    for dst in destinations[1:]:
        if os.path.isdir(os.path.dirname(dst)):
            shutil.copy2(first_dst, dst)

    entry = {
        "id": "roland_sn_u110_01",
        "name": "Roland SN-U110-01 Pipe Organ & Harpsichord",
        "filename": OUT_BANK_NAME,
        "author": "Roland / ABDSynths",
        "description": "Tarjeta de expansión SN-U110-01: 20 tonos (6 Harpsichord, 6 Positive Organ, 8 Church Organ) a 32 kHz 16-bit",
        "bankProfile": "pcm_multisample",
        "compatibleEngines": ["u220_synth"],
        "coverUrl": "/banks/_covers/roland-u220-card.webp",
    }
    for idx_path in [
        r"D:\desarrollos\ABDSynths\ABDMCX0X\WebUI\public\banks\index.json",
        r"D:\desarrollos\ABDSynths\ABDMCX0X\WebUI\dist\banks\index.json",
    ]:
        if not os.path.exists(idx_path):
            continue
        with open(idx_path, "r", encoding="utf-8") as f:
            arr = json.load(f)
        arr = [e for e in arr if e.get("id") != entry["id"]]
        pos = next((i + 1 for i, e in enumerate(arr) if e.get("id") == "roland_u110_u220"), len(arr))
        arr.insert(pos, entry)
        with open(idx_path, "w", encoding="utf-8") as f:
            json.dump(arr, f, indent=2, ensure_ascii=False)
            f.write("\n")
    print("Registered roland_sn_u110_01 in ABDMCX0X index.json")


if __name__ == "__main__":
    main()
