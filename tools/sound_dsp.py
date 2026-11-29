"""Python mirror of the firmware's KY-038 sound pipeline (src/sound_analyzer.cpp).

Training data must be processed exactly like the ESP32 processes its microphone,
otherwise the model learns features the device never produces. This module
reproduces, frame by frame (256 samples at 8 kHz):
  * single-sample glitch removal, frame mean removal, Hann window, FFT power
  * 8 ms sub-block impact (onset) detection, clipping, crest-factor rejection,
    one-frame ring-down hold, adaptive noise floor (fast down / slow up)
  * per-second aggregation (median levels, Welch spectrum)
  * the 22 sound-classifier features (classifierFeatures / finishClassifierFeatures)
  * the activity gate used by src/sound_classifier.cpp
Keep both sides in sync when either changes.
"""
import numpy as np

N = 256
FS = 8000
SUB_N = 64
TR_ENERGY_JUMP, TR_CREST, TR_MIN_ENERGY = 8.0, 4.0, 400.0
SPIKE_COUNTS, TR_TAIL = 40, 1
HANN = 0.5 - 0.5 * np.cos(2 * np.pi * np.arange(N) / (N - 1))
NORM = 2.0 / (N * float((HANN ** 2).sum()))
BAND8 = [(2, 3), (4, 7), (8, 15), (16, 31), (32, 47), (48, 63), (64, 95), (96, 127)]
FEATURES = ["act_db", "b62_125", "b125_250", "b250_500", "b500_1k", "b1k_1k5", "b1k5_2k", "b2k_3k", "b3k_4k",
            "centroid_khz", "rolloff_khz", "flatness", "tonal_db", "harmonic_ratio", "flux", "level_std_db",
            "centroid_std_khz", "peak_std_khz", "impulse_rate", "onset_cv", "crest", "clean_frac"]
GATE_ACT_DB, GATE_ONSETS = 4.0, 2


def dbOf(p):
    return 10.0 * np.log10(p + 1e-3)


def median(v):
    return float(np.median(v)) if len(v) else float("nan")


class SoundDSP:
    def __init__(self):
        self.ebg = -1.0
        self.prev_sub = 1e30
        self.tail = 0
        self.prevP = None
        self.sub_idx = 0
        self.bg = float("nan")
        self.carry = np.zeros(0, np.int32)
        self._reset_window()

    def _reset_window(self):
        self.tot, self.rms, self.crest, self.cent, self.peak, self.lvl = [], [], [], [], [], []
        self.welch = np.zeros(N // 2); self.wframes = 0
        self.n_all = 0; self.n_trans = 0; self.onsets = []
        self.flux_sum = 0.0; self.flux_n = 0

    def frame(self, buf):
        b = buf.astype(np.int32).copy()
        d = np.abs(np.diff(b))
        spike_t = max(SPIKE_COUNTS, int(6 * int(d.sum()) // (N - 1)))
        a, m, c = b[:-2], b[1:-1], b[2:]
        sp = (np.abs(m - a) > spike_t) & (np.abs(m - c) > spike_t) & (np.abs(a - c) < spike_t // 2) & ((m > a) == (m > c))
        if sp.any():
            idx = np.nonzero(sp)[0] + 1
            b[idx] = (b[idx - 1] + b[idx + 1]) // 2
        mn, mx = int(b.min()), int(b.max())
        mean = b.sum() / N
        x = b - mean
        var = float((x * x).mean()); rms = var ** 0.5
        pk = float(np.abs(x).max()); crest = pk / rms if rms > 0.5 else 0.0
        self.n_all += 1
        # 8 ms sub-block onsets
        onsets = 0; min_sub = 1e30
        es_all = (x.reshape(N // SUB_N, SUB_N) ** 2).mean(1)
        for es in es_all:
            es = float(es)
            min_sub = min(min_sub, es)
            if self.ebg > 0 and es > TR_MIN_ENERGY and es > TR_ENERGY_JUMP * self.ebg and es > 4.0 * self.prev_sub:
                onsets += 1; self.onsets.append(self.sub_idx)
            self.prev_sub = es; self.sub_idx += 1
        clipped = mn <= 8 or mx >= 4087
        self.n_trans += onsets
        impulsive = clipped or onsets or (self.ebg > 0 and var > TR_MIN_ENERGY and var > TR_ENERGY_JUMP * self.ebg and crest > TR_CREST)
        if impulsive:
            self.tail = TR_TAIL; self.prevP = None; return
        if self.tail:
            self.tail -= 1; self.prevP = None; return
        X = np.fft.fft(x * HANN)[:N // 2]
        P = (X.real ** 2 + X.imag ** 2) * NORM
        P[0] = 0.0
        self.welch += P; self.wframes += 1
        self.ebg = min_sub if self.ebg < 0 else self.ebg + (0.2 if min_sub < self.ebg else 0.01) * (min_sub - self.ebg)
        if self.ebg < 1.0:
            self.ebg = 1.0
        tot = float(P[2:].sum())
        k = np.arange(N // 2)
        self.tot.append(tot); self.rms.append(rms); self.crest.append(crest)
        self.cent.append(float((k[2:] * P[2:]).sum() / tot * 31.25) if tot > 0 else 0.0)
        self.peak.append(float((3 + int(np.argmax(P[3:]))) * 31.25))
        self.lvl.append(float(dbOf(tot)))
        if self.prevP is not None:
            den = float((P[2:] + self.prevP[2:]).sum())
            if den > 0:
                self.flux_sum += float(np.abs(P[2:] - self.prevP[2:]).sum()) / den; self.flux_n += 1
        self.prevP = P

    def window(self, samples):
        """Process one second (8000 samples) and return (features, info).
        Frames run continuously across window boundaries, as on the device."""
        s = np.concatenate([self.carry, samples]) if len(self.carry) else samples
        n = (len(s) // N) * N
        for i in range(0, n, N):
            self.frame(s[i:i + N])
        self.carry = s[n:]
        f = np.zeros(len(FEATURES)); n_clean = len(self.tot)
        valid = n_clean > 0 and self.wframes > 0
        level = float("nan")
        if valid:
            level = float(dbOf(median(self.tot)))
            P = self.welch / self.wframes
            tot = float(P[2:].sum()); tot_db = float(dbOf(tot))
            for j, (lo, hi) in enumerate(BAND8):
                f[1 + j] = float(dbOf(P[lo:hi + 1].sum())) - tot_db
            k = np.arange(N // 2)
            f[9] = (float((k[2:] * P[2:]).sum() / tot) * 31.25 / 1000.0) if tot > 0 else 0.0
            cum = np.cumsum(P[2:]); rk = 2 + int(np.searchsorted(cum, 0.85 * tot)) if tot > 0 else 2
            f[10] = min(rk, 127) * 31.25 / 1000.0
            am = tot / (N // 2 - 2)
            f[11] = float(np.clip(np.exp(np.mean(np.log(P[2:] + 1e-6))) / am, 0, 1)) if am > 0 else 0.0
            pk = 3 + int(np.argmax(P[3:]))
            med = median(P[3:N // 2:2][:62])
            f[12] = float(np.clip(dbOf(P[pk]) - dbOf(med), 0, 40))
            k0 = 3 + int(np.argmax(P[3:33]))
            h = 0.0
            for m in range(1, 7):
                cc = m * k0
                if cc + 1 >= N // 2:
                    break
                h += float(P[cc - 1] + P[cc] + P[cc + 1])
            f[13] = float(np.clip(h / tot, 0, 1)) if tot > 0 else 0.0
        cf_valid = n_clean >= 4 and self.wframes > 0
        if np.isfinite(level):
            self.bg = level if not np.isfinite(self.bg) else self.bg + (0.3 if level < self.bg else 0.002) * (level - self.bg)
        act = level - self.bg if (np.isfinite(level) and np.isfinite(self.bg)) else 0.0
        f[0] = float(np.clip(act, -5, 40))
        if not cf_valid:
            f[1:14] = 0.0
        f[14] = self.flux_sum / self.flux_n if self.flux_n else 0.0
        sd = lambda v: float(np.std(v, ddof=1)) if len(v) >= 2 else 0.0
        f[15] = sd(self.lvl); f[16] = sd(self.cent) / 1000.0; f[17] = sd(self.peak) / 1000.0
        f[18] = float(min(self.n_trans, 30))
        cv = 1.0
        if len(self.onsets) >= 4:
            iv = np.diff(np.array(self.onsets[:32], float))
            cv = float(np.clip(np.std(iv, ddof=1) / iv.mean(), 0, 3)) if iv.mean() > 0 else 1.0
        f[19] = cv
        f[20] = float(np.clip(median(self.crest), 0, 10)) if valid else 0.0
        f[21] = n_clean / self.n_all if self.n_all else 0.0
        info = {"valid": valid, "cf_valid": cf_valid, "level_db": level, "bg_db": self.bg, "act_db": act,
                "onsets": self.n_trans, "active": (act >= GATE_ACT_DB) or (self.n_trans >= GATE_ONSETS)}
        self._reset_window()
        return f, info
