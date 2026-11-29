"""Build the KY-038 sound-classification dataset (data/sound/sound_features.csv).

Classes (src/sound_classifier.h):
  0 NORMAL ELEVATOR  normal machine sound (drive hum, fan, door operator) and the quiet background
  1 MECHANICAL       abnormal mechanical sound: bearing defect, grinding, squeal/friction,
                     gear damage, rubbing, loose-part rattle
  2 MUSIC            songs / instrumental music
  3 SPEECH           speech, conversation, other human voice
  4 ENVIRONMENT      environmental noise (rain, traffic, animals, appliances, tools ...)
  5 IMPACT           clapping, knocking, footsteps, typing, taps on the microphone

Sources
  * ESC-50 (K. J. Piczak, CC BY-NC 3.0) - 2000 real 5 s recordings, mirrored on Hugging Face
    (ashraq/esc50). Official fold 5 is the test fold.
  * Windows speech synthesizer (tools/make_tts_speech.ps1) - 60 sentences x 2 voices.
    Sentences 48-59 are held out for testing.
  * Windows ringtones/alarms (C:\\Windows\\Media\\Alarm*.wav, Ring*.wav) - real recorded music.
    Alarm09/10 and Ring09/10 are held out.
  * Procedural generators (this file): music, normal elevator sound, six mechanical fault
    mechanisms, microphone taps. Physics-based, therefore SYNTHETIC - stated in the report.

Every source is passed through a KY-038 capture simulation (8 kHz sampling without an
anti-alias filter, 12-bit counts around the measured bias, ADC noise, the display/Wi-Fi
interference bursts measured on the bench, random machine background) and then through
tools/sound_dsp.py, the Python mirror of the firmware feature extractor.

Usage: python tools/build_sound_dataset.py --esc50 DIR --tts DIR [--quick]
"""
import argparse, csv, glob, io, pathlib, sys, time
import numpy as np
from scipy.io import wavfile
from scipy.signal import resample_poly

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import sound_dsp

ROOT = pathlib.Path(__file__).resolve().parents[1]
FS = 8000
CLASSES = ["NORMAL ELEVATOR", "MECHANICAL", "MUSIC", "SPEECH", "ENVIRONMENT", "IMPACT"]
ESC_IMPACT = {"clapping", "door_wood_knock", "footsteps", "mouse_click", "keyboard_typing", "glass_breaking", "can_opening", "clock_tick"}
ESC_SPEECH = {"laughing", "crying_baby"}


# ------------------------------------------------------------------ audio helpers
def to8k(x, sr):
    """Resample to 16 kHz properly, then keep every 2nd sample WITHOUT filtering:
    the KY-038 + ESP32 ADC has no anti-alias filter, so 4-8 kHz content folds down."""
    x = x.astype(np.float64)
    if x.ndim > 1:
        x = x.mean(1)
    if sr != 16000:
        g = np.gcd(int(sr), 16000)
        x = resample_poly(x, 16000 // g, int(sr) // g)
    return x[::2]


def read_wav_bytes(b):
    sr, x = wavfile.read(io.BytesIO(b))
    if x.dtype.kind == "i":
        x = x / float(np.iinfo(x.dtype).max)
    return to8k(x, sr)


def read_wav(path):
    sr, x = wavfile.read(path)
    if x.dtype.kind == "i":
        x = x / float(np.iinfo(x.dtype).max)
    elif x.dtype.kind == "u":
        x = (x.astype(np.float64) - 128) / 128.0
    return to8k(x, sr)


def bandnoise(rng, n, lo, hi):
    X = np.fft.rfft(rng.normal(size=n)); f = np.fft.rfftfreq(n, 1 / FS)
    X[(f < lo) | (f > hi)] = 0
    y = np.fft.irfft(X, n); return y / (y.std() + 1e-12)


def env_adsr(n, a=0.01, r=0.2):
    t = np.arange(n) / FS; e = np.minimum(1, t / max(a, 1e-4)) * np.exp(-t / max(r, 1e-3)); return e


# ------------------------------------------------------------------ generators (8 kHz, unit-ish RMS)
def gen_normal(rng, secs):
    """Healthy elevator drive: line-frequency hum + harmonics, slow rotation modulation,
    fan / airflow noise, sometimes a door-operator whine glide or a relay click."""
    n = int(secs * FS); t = np.arange(n) / FS
    line = rng.choice([50.0, 60.0]); fr = rng.uniform(8, 30)
    y = sum(rng.uniform(0.2, 1.0) / k * np.sin(2 * np.pi * (2 * line * k) * t + rng.uniform(0, 6)) for k in range(1, 5))
    y *= 1 + rng.uniform(0, 0.15) * np.sin(2 * np.pi * fr * t)
    y += rng.uniform(0.2, 1.0) * np.cumsum(rng.normal(size=n)) / np.sqrt(n) * 3     # brown fan noise
    y += rng.uniform(0.05, 0.4) * bandnoise(rng, n, 100, 1500)
    if rng.random() < 0.4:                                                           # door operator glide
        f0 = rng.uniform(200, 500); f1 = f0 * rng.uniform(1.2, 2.0)
        ph = 2 * np.pi * np.cumsum(np.linspace(f0, f1, n)) / FS
        y += rng.uniform(0.1, 0.5) * np.sin(ph) * np.clip(np.sin(np.pi * t / secs), 0, 1)
    y -= np.convolve(y, np.ones(400) / 400, "same")                                  # remove drift
    return y / (y.std() + 1e-12)


def gen_mech(rng, secs, kind=None):
    """Abnormal mechanical sounds on top of a running drive (kept steady/periodic, as faults are)."""
    n = int(secs * FS); t = np.arange(n) / FS
    kind = kind or rng.choice(["bearing", "grinding", "squeal", "gear", "rub", "rattle"])
    fr = rng.uniform(5, 25)                                    # shaft rotation
    y = np.zeros(n)
    if kind == "bearing":                                      # periodic impacts exciting a resonance
        fd = rng.uniform(60, 220); fres = rng.uniform(1800, 3800); tau = rng.uniform(0.0005, 0.002)
        k = np.arange(int(0.006 * FS)); ring = np.exp(-k / FS / tau) * np.sin(2 * np.pi * fres * k / FS)
        tt = 0.0
        while tt < secs:
            i = int(tt * FS)
            if i + len(ring) < n:
                y[i:i + len(ring)] += ring * (1 + 0.5 * np.sin(2 * np.pi * fr * tt))
            tt += (1 / fd) * (1 + rng.normal(0, 0.02))
        y += 0.2 * bandnoise(rng, n, 1500, 3900)
    elif kind == "grinding":
        y = bandnoise(rng, n, rng.uniform(700, 1500), 3950) * (1 + rng.uniform(0.3, 0.8) * np.sin(2 * np.pi * fr * t))
    elif kind == "squeal":
        f0 = rng.uniform(900, 3500); wob = 1 + rng.uniform(0.003, 0.02) * np.sin(2 * np.pi * rng.uniform(2, 12) * t)
        ph = 2 * np.pi * np.cumsum(f0 * wob) / FS
        y = np.sin(ph) + 0.3 * np.sin(2 * ph) * (2 * f0 < 4000)
        if rng.random() < 0.5:                                 # stick-slip: on/off with rotation
            y *= (np.sin(2 * np.pi * fr * t) > rng.uniform(-0.5, 0.5))
    elif kind == "gear":
        fm = rng.uniform(300, 1200)
        y = (1 + 0.8 * np.sin(2 * np.pi * fr * t)) * np.sin(2 * np.pi * fm * t) + 0.4 * np.sin(2 * np.pi * 2 * fm * t)
        k = np.arange(int(0.004 * FS)); click = np.exp(-k / (0.0008 * FS)) * rng.normal(size=len(k))
        for tt in np.arange(rng.uniform(0, 1 / fr), secs, 1 / fr):
            i = int(tt * FS)
            if i + len(k) < n:
                y[i:i + len(k)] += 3 * click
    elif kind == "rub":
        for tt in np.arange(rng.uniform(0, 1 / fr), secs, 1 / fr):
            i = int(tt * FS); L = int(rng.uniform(0.002, 0.015) * FS)
            if i + L < n:
                y[i:i + L] += bandnoise(rng, L, 1200, 3950) * np.hanning(L)
        y += 0.1 * bandnoise(rng, n, 1200, 3950)
    else:                                                      # rattle: loose part, rotation-locked impacts
        rate = rng.uniform(3, 12); k = np.arange(int(0.01 * FS))
        for tt in np.arange(0, secs, 1 / rate):
            tj = tt * (1 + rng.normal(0, 0.05)); i = int(tj * FS)
            if 0 <= i and i + len(k) < n:
                y[i:i + len(k)] += np.exp(-k / (0.002 * FS)) * bandnoise(rng, len(k), 300, 3900)
    y = y / (y.std() + 1e-12)
    return y + rng.uniform(0.2, 0.8) * gen_normal(rng, secs), kind


NOTE = lambda m: 440.0 * 2 ** ((m - 69) / 12)


def gen_music(rng, secs):
    """Procedural music: chords + bass + melody with vibrato + drums, varied tempo/timbre."""
    n = int(secs * FS); y = np.zeros(n)
    bpm = rng.uniform(70, 160); beat = 60 / bpm
    key = rng.integers(48, 60); scale = [0, 2, 4, 5, 7, 9, 11] if rng.random() < 0.6 else [0, 2, 3, 5, 7, 8, 10]
    prog = rng.choice([[0, 3, 4, 0], [0, 5, 3, 4], [0, 4, 5, 3], [5, 3, 0, 4]])
    nh = rng.integers(3, 9); bright = rng.uniform(0.4, 0.9)

    def tone(f, dur, amp, vib=0.0):
        m = int(dur * FS); tt = np.arange(m) / FS
        ph = 2 * np.pi * np.cumsum(f * (1 + vib * np.sin(2 * np.pi * 5.5 * tt))) / FS
        s = sum(bright ** (h - 1) * np.sin(h * ph) for h in range(1, nh + 1) if f * h < 3900)
        return amp * s * env_adsr(m, 0.01, dur * rng.uniform(0.4, 1.2))

    def add(i, seg):
        if 0 <= i < n:
            e = min(n, i + len(seg)); y[i:e] += seg[:e - i]

    t = 0.0; bar = 0
    while t < secs:
        root = key + scale[prog[bar % 4]]
        for m in (root, root + 4 if 4 in scale else root + 3, root + 7):
            add(int(t * FS), tone(NOTE(m + 12), beat * 4, 0.25))
        for b in range(4):
            i = int((t + b * beat) * FS)
            add(i, tone(NOTE(root - 12), beat, 0.5))
            if rng.random() < 0.8:                              # melody
                mm = key + 24 + scale[rng.integers(0, 7)]
                add(i, tone(NOTE(mm), beat * rng.choice([0.5, 1]), 0.35, vib=0.006))
            if rng.random() < 0.85:                             # drums: kick / snare / hat
                L = int(0.15 * FS); k = np.arange(L) / FS
                drum = np.sin(2 * np.pi * np.cumsum(np.linspace(120, 45, L)) / FS) * np.exp(-k / 0.05) if b % 2 == 0 else \
                    (rng.normal(size=L) * 0.6 + np.sin(2 * np.pi * 190 * k)) * np.exp(-k / 0.04)
                add(i, 0.6 * drum)
                hat = bandnoise(rng, int(0.03 * FS), 3000, 3950) * np.exp(-np.arange(int(0.03 * FS)) / (0.008 * FS))
                add(int((t + (b + 0.5) * beat) * FS), 0.2 * hat)
        t += 4 * beat; bar += 1
    return y / (y.std() + 1e-12)


def gen_taps(rng, secs):
    """Fingers tapping the microphone / board: sharp attack, low ring, irregular timing."""
    n = int(secs * FS); y = np.zeros(n); tt = rng.uniform(0, 0.5)
    while tt < secs:
        L = int(rng.uniform(0.01, 0.04) * FS); k = np.arange(L)
        f = rng.uniform(150, 700)
        hit = np.exp(-k / (rng.uniform(0.002, 0.01) * FS)) * (np.sin(2 * np.pi * f * k / FS) + 0.5 * rng.normal(size=L))
        i = int(tt * FS)
        if i + L < n:
            y[i:i + L] += hit * rng.uniform(0.5, 3)
        tt += rng.uniform(0.15, 2.0)
    return y / (y.std() + 1e-12)


# ------------------------------------------------------------------ KY-038 capture simulation
def capture(rng, fg, bg, fg_rms, bg_rms):
    """Mix foreground/background, convert to ADC counts with noise, interference, bias, clipping."""
    n = len(fg)
    x = fg * fg_rms + bg[:n] * bg_rms
    x += rng.normal(0, rng.uniform(1.8, 3.5), n)                 # ADC noise
    rate = rng.uniform(1, 6)                                       # display/Wi-Fi bursts per second
    for _ in range(rng.poisson(rate * n / FS)):
        i = rng.integers(0, max(1, n - 60)); L = rng.integers(10, 50)
        x[i:i + L] += rng.normal(0, rng.uniform(20, 90), L) * np.exp(-np.arange(L) / (L / 3))
    for _ in range(rng.poisson(0.5 * n / FS)):                     # single-sample glitches
        x[rng.integers(0, n)] += rng.choice([-1, 1]) * rng.uniform(50, 200)
    return np.clip(np.round(rng.normal(1310, 40) + x), 0, 4095).astype(np.int32)


def scenario(rng, fg, label, group, split, warm=5, fg_db=None, keep_quiet=False):
    """Background warm-up (device learns the floor), then the foreground. Returns rows."""
    machine_on = rng.random() < 0.5
    secs = len(fg) / FS
    bg_rms = rng.uniform(2, 15) if machine_on else 0.0
    bg = gen_normal(rng, warm + secs + 1)
    fg_rms = 10 ** (fg_db / 20) if fg_db is not None else 10 ** rng.uniform(np.log10(5), np.log10(250))
    raw = capture(rng, np.concatenate([np.zeros(warm * FS), fg]), bg, fg_rms, bg_rms)
    dsp = sound_dsp.SoundDSP(); rows = []
    for w in range(int(len(raw) // FS)):
        f, info = dsp.window(raw[w * FS:(w + 1) * FS])
        if w < warm:
            continue
        seg = fg[(w - warm) * FS:(w - warm + 1) * FS]
        snr = 20 * np.log10((seg.std() * fg_rms + 1e-9) / (np.hypot(bg_rms, 2.6)))
        if not info["active"] and not keep_quiet:
            continue
        if snr < 0 and not keep_quiet:                                # foreground silent here
            continue
        rows.append({"label": label, "group": group, "split": split, "active": int(info["active"]),
                     "snr_db": round(float(snr), 1), **{k: round(float(v), 5) for k, v in zip(sound_dsp.FEATURES, f)}})
    return rows


# ------------------------------------------------------------------ main
def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--esc50", default=str(pathlib.Path.home() / "aeroshaft_datasets" / "esc50_hf"))
    ap.add_argument("--tts", default=str(pathlib.Path.home() / "aeroshaft_datasets" / "tts"))
    ap.add_argument("--media", default=r"C:\Windows\Media")
    ap.add_argument("--out", default=str(ROOT / "data" / "sound" / "sound_features.csv"))
    ap.add_argument("--quick", action="store_true")
    a = ap.parse_args()
    rng = np.random.default_rng(1234); rows = []; t0 = time.time()
    q = 0.25 if a.quick else 1.0

    # ---- ESC-50 (real recordings) ----
    import pyarrow.parquet as pq
    for p in sorted(glob.glob(str(pathlib.Path(a.esc50) / "*.parquet"))):
        tab = pq.read_table(p)
        for r in tab.to_pylist():
            if a.quick and rng.random() > q:
                continue
            cat = r["category"]
            lab = 5 if cat in ESC_IMPACT else 3 if cat in ESC_SPEECH else 4
            x = read_wav_bytes(r["audio"]["bytes"])
            if np.abs(x).max() < 1e-4:
                continue
            x = x / (x.std() + 1e-9)
            rows += scenario(rng, x, lab, f"esc:{r['filename']}", "test" if r["fold"] == 5 else "train")
        print(f"  ESC-50 {pathlib.Path(p).name}: {len(rows)} rows so far ({time.time()-t0:.0f}s)", flush=True)

    # ---- speech (Windows TTS): several mixes per file, conversations of 2-3 sentences ----
    tts = sorted(glob.glob(str(pathlib.Path(a.tts) / "*.wav")))
    speech = {pathlib.Path(f).stem: read_wav(f) for f in tts}
    names = list(speech)
    for rep in range(int(6 * q) or 1):
        for nm in names:
            idx = int(nm.split("_")[-1]); split = "test" if idx >= 48 else "train"
            pool = [m for m in names if (int(m.split("_")[-1]) >= 48) == (split == "test")]
            parts = [speech[nm]] + [speech[pool[rng.integers(len(pool))]] for _ in range(rng.integers(0, 3))]
            x = np.concatenate([np.concatenate([s, np.zeros(int(rng.uniform(0.1, 0.6) * FS))]) for s in parts])
            x = x / (x[np.abs(x) > 0.01 * np.abs(x).max()].std() + 1e-9)
            rows += scenario(rng, x, 3, f"tts:{nm}", split)
    print(f"  speech: {len(rows)} rows ({time.time()-t0:.0f}s)", flush=True)

    # ---- music: Windows ringtones/alarms (real) + procedural ----
    held = {"Alarm09", "Alarm10", "Ring09", "Ring10"}
    for f in sorted(glob.glob(str(pathlib.Path(a.media) / "Alarm*.wav")) + sorted(glob.glob(str(pathlib.Path(a.media) / "Ring*.wav")))):
        x = read_wav(f); x = x / (x.std() + 1e-9); st = pathlib.Path(f).stem
        for rep in range(int(8 * q) or 1):
            rows += scenario(rng, x, 2, f"media:{st}", "test" if st in held else "train")
    for i in range(int(260 * q)):
        rows += scenario(rng, gen_music(rng, rng.uniform(5, 9)), 2, f"music:{i}", "test" if i % 5 == 0 else "train")
    print(f"  music: {len(rows)} rows ({time.time()-t0:.0f}s)", flush=True)

    # ---- mechanical faults (synthetic physics) ----
    kinds = ["bearing", "grinding", "squeal", "gear", "rub", "rattle"]
    for i in range(int(110 * q)):
        for kd in kinds:
            y, _ = gen_mech(rng, rng.uniform(6, 9), kd)
            rows += scenario(rng, y, 1, f"mech:{kd}:{i}", "test" if i % 5 == 0 else "train", fg_db=rng.uniform(np.log10(4), np.log10(150)) * 20)
    print(f"  mechanical: {len(rows)} rows ({time.time()-t0:.0f}s)", flush=True)

    # ---- normal elevator sound + plain background (EMI only) ----
    for i in range(int(350 * q)):
        y = gen_normal(rng, rng.uniform(6, 9))
        rows += scenario(rng, y, 0, f"normal:{i}", "test" if i % 5 == 0 else "train", keep_quiet=(i % 3 == 0))
    print(f"  normal: {len(rows)} rows ({time.time()-t0:.0f}s)", flush=True)

    # ---- taps on the microphone (synthetic, real ones are ESC knock/clap) ----
    for i in range(int(150 * q)):
        rows += scenario(rng, gen_taps(rng, rng.uniform(5, 8)), 5, f"taps:{i}", "test" if i % 5 == 0 else "train")
    print(f"  taps: {len(rows)} rows ({time.time()-t0:.0f}s)", flush=True)

    out = pathlib.Path(a.out); out.parent.mkdir(parents=True, exist_ok=True)
    keys = ["label", "group", "split", "active", "snr_db"] + sound_dsp.FEATURES
    with open(out, "w", newline="") as fh:
        w = csv.DictWriter(fh, fieldnames=keys); w.writeheader(); w.writerows(rows)
    lab = np.array([r["label"] for r in rows]); sp = np.array([r["split"] for r in rows])
    for c, nm in enumerate(CLASSES):
        print(f"  {nm:<16} train {int(((lab == c) & (sp == 'train')).sum()):>6}  test {int(((lab == c) & (sp == 'test')).sum()):>5}")
    print(f"Wrote {out} ({len(rows)} windows, {time.time()-t0:.0f}s)")


if __name__ == "__main__":
    main()
