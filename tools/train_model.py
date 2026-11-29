"""Train the AeroShaft on-device fault classifier and export src/ai_model.h.

Model: standardised 16 features -> Dense(24, ReLU) -> Dense(8, softmax).
~620 weights (2.5 KB of flash), inference < 50 us on the ESP32-S3.

Data sources (combine freely):
  --synthetic N     physics-informed synthetic samples per class (bootstrap model)
  --csv FILE ...    real feature logs captured from the device:
                      * tools/collect_data.py  (serial, adds the label you choose), or
                      * http://192.168.4.1/features.csv  (last 5 min, label set with 'label <n>')
                    rows with label -1 (unlabelled) are ignored.

Examples:
  python tools/train_model.py --synthetic 1500
  python tools/train_model.py --synthetic 400 --csv data/*.csv     # real data dominates
  python tools/train_model.py --csv data/*.csv --real-weight 3

Requires only numpy.
"""
import argparse, csv, datetime, glob, pathlib, sys
import numpy as np

# ---- Must match fault_ai.h / assembleFeatures() in main.cpp (same order) ----
FEATURES = [
    "vib_z", "vib_phys_z", "vib_crest",
    "snd_z_level", "snd_z_hf", "snd_z_lf", "snd_flat_delta", "snd_tonal_delta", "snd_impulse",
    "cur_z", "cur_load", "cur_ripple",
    "therm_rise", "therm_resid", "temp_slope", "running",
]
CLASSES = [
    "NORMAL", "IMBALANCE / MISALIGNMENT", "BEARING WEAR / GRINDING", "FRICTION / BRAKE DRAG",
    "ELECTRICAL OVERLOAD", "OVERHEATING / COOLING", "LOOSE PART / RATTLE", "EXTERNAL NOISE",
]
F = {n: i for i, n in enumerate(FEATURES)}
GROUPS = {   # features that disappear together when a sensor is not fitted / untrusted
    "vib": ["vib_z", "vib_phys_z", "vib_crest"],
    "snd": ["snd_z_level", "snd_z_hf", "snd_z_lf", "snd_flat_delta", "snd_tonal_delta", "snd_impulse"],
    "cur": ["cur_z", "cur_load", "cur_ripple", "running"],
    "therm": ["therm_rise", "therm_resid"],
}
MISSING_VALUE = {"vib_crest": 2.7}           # neutral value the firmware imputes; others 0
PRIMARY = {1: {"vib"}, 2: {"snd", "vib"}, 3: {"cur", "therm"}, 4: {"cur"},
           5: {"therm"}, 6: {"snd", "vib"}, 7: {"snd"}}


def synth(rng, n_per_class, sev_lo=0.35, sev_hi=1.0, noise=0.0):
    """sev_lo/sev_hi: fault severity range (1 = fully developed); noise: extra
    measurement noise as a fraction of each feature's spread (robustness tests)."""
    U = lambda a, b, n: rng.uniform(a, b, n)
    N = lambda m, s, n: rng.normal(m, s, n)
    X, y = [], []

    def base(n, running_p):
        """Healthy operation (idle or running) - every class starts from this."""
        x = np.zeros((n, len(FEATURES)))
        run = (rng.random(n) < running_p).astype(float)
        x[:, F["running"]] = run
        x[:, F["vib_z"]] = N(0, 1, n)
        x[:, F["vib_phys_z"]] = N(0, 1, n)
        x[:, F["vib_crest"]] = U(2.0, 3.3, n)
        for k in ["snd_z_level", "snd_z_hf", "snd_z_lf"]:
            x[:, F[k]] = N(0, 1, n)
        x[:, F["snd_flat_delta"]] = N(0, 0.05, n)
        x[:, F["snd_tonal_delta"]] = N(0, 2, n)
        x[:, F["snd_impulse"]] = np.abs(N(0, 0.4, n))       # impulses/s above the learned normal rate
        x[:, F["cur_z"]] = np.where(run > 0, N(0, 1, n), N(0, 0.5, n))
        x[:, F["cur_load"]] = np.where(run > 0, U(0.2, 0.95, n), U(0, 0.05, n))
        x[:, F["cur_ripple"]] = U(0.01, 0.12, n)
        x[:, F["therm_rise"]] = np.where(run > 0, U(2, 20, n), U(-1, 8, n))
        x[:, F["therm_resid"]] = N(0, 2, n)
        x[:, F["temp_slope"]] = np.where(run > 0, N(0.2, 0.5, n), N(-0.1, 0.3, n))
        return x

    def put(x, name, vals):
        x[:, F[name]] = vals

    def severity(x):
        """Blend toward healthy data: early-stage faults overlap with normal glitches,
        which keeps the softmax confidence calibrated instead of always ~100 %."""
        b = base(len(x), 0.6)
        s = U(sev_lo, sev_hi, len(x))[:, None]
        out = b + s * (x - b)
        out[:, F["running"]] = x[:, F["running"]]
        return out

    n = n_per_class
    # 0 NORMAL, incl. single-sensor glitches that must NOT become faults
    x = base(n, 0.6)
    g = rng.random(n) < 0.3
    which = rng.integers(0, 5, n)
    for i in np.where(g)[0]:
        k = ["vib_z", "snd_z_level", "snd_z_hf", "cur_z", "snd_impulse"][which[i]]
        x[i, F[k]] = rng.uniform(1.0, 3.0) if k == "snd_impulse" else rng.uniform(2.5, 5.0)
    X.append(x); y += [0] * n

    # 1 IMBALANCE / MISALIGNMENT: smooth periodic vibration rising with load
    x = base(n, 0.92)
    put(x, "vib_z", U(4, 12, n)); put(x, "vib_phys_z", U(3, 10, n)); put(x, "vib_crest", U(1.3, 2.1, n))
    put(x, "snd_z_lf", U(1.5, 5, n)); put(x, "snd_z_level", U(1, 4, n)); put(x, "snd_z_hf", N(0.5, 1, n))
    put(x, "snd_flat_delta", N(-0.05, 0.05, n)); put(x, "snd_tonal_delta", U(0, 6, n))
    put(x, "cur_z", U(0, 2.5, n)); put(x, "cur_ripple", U(0.08, 0.25, n))
    X.append(severity(x)); y += [1] * n

    # 2 BEARING WEAR / GRINDING: broadband high-frequency noise, impulsive vibration
    x = base(n, 0.92)
    put(x, "vib_z", U(2, 7, n)); put(x, "vib_phys_z", U(2, 6, n)); put(x, "vib_crest", U(3.3, 6, n))
    put(x, "snd_z_level", U(2, 6, n)); put(x, "snd_z_hf", U(3.5, 10, n)); put(x, "snd_z_lf", N(0.5, 1, n))
    put(x, "snd_flat_delta", U(0.05, 0.25, n)); put(x, "snd_tonal_delta", N(0, 2, n))
    put(x, "cur_z", U(0.3, 2.5, n)); put(x, "therm_resid", U(1, 8, n)); put(x, "temp_slope", U(0.2, 1.5, n))
    X.append(severity(x)); y += [2] * n

    # 3 FRICTION / BRAKE DRAG: extra current + unexplained heat + tonal squeal, stick-slip
    x = base(n, 1.0)
    put(x, "vib_z", U(0.5, 4, n)); put(x, "vib_phys_z", U(0.5, 4, n)); put(x, "vib_crest", U(2.2, 3.6, n))
    put(x, "snd_z_level", U(1.5, 5, n)); put(x, "snd_z_hf", U(2.5, 8, n)); put(x, "snd_z_lf", N(0.5, 1, n))
    put(x, "snd_flat_delta", U(-0.25, -0.05, n)); put(x, "snd_tonal_delta", U(6, 20, n))
    put(x, "cur_z", U(3, 9, n)); put(x, "cur_load", U(0.8, 1.5, n)); put(x, "cur_ripple", U(0.08, 0.35, n))
    put(x, "therm_rise", U(15, 45, n)); put(x, "therm_resid", U(5, 20, n)); put(x, "temp_slope", U(0.8, 4, n))
    X.append(severity(x)); y += [3] * n

    # 4 ELECTRICAL OVERLOAD: high current, heating EXPLAINED by I^2, mechanics quiet
    x = base(n, 1.0)
    put(x, "vib_z", N(0.5, 1, n)); put(x, "vib_phys_z", U(-1, 1.5, n))
    put(x, "snd_z_level", N(0.8, 1, n)); put(x, "snd_z_lf", U(0.5, 3, n)); put(x, "snd_tonal_delta", U(0, 8, n))
    put(x, "cur_z", U(4, 12, n)); put(x, "cur_load", U(1.1, 2.2, n)); put(x, "cur_ripple", U(0.02, 0.12, n))
    put(x, "therm_rise", U(20, 55, n)); put(x, "therm_resid", N(0, 3, n)); put(x, "temp_slope", U(0.8, 4, n))
    X.append(severity(x)); y += [4] * n

    # 5 OVERHEATING / COOLING FAULT: heat the current does not explain, normal load
    x = base(n, 0.8)
    put(x, "therm_rise", U(25, 60, n)); put(x, "therm_resid", U(10, 40, n)); put(x, "temp_slope", U(0.5, 5, n))
    X.append(severity(x)); y += [5] * n

    # 6 LOOSE PART / RATTLE: repeated impacts (rejected as single taps, counted as a rate)
    x = base(n, 0.85)
    put(x, "vib_z", U(1.5, 6, n)); put(x, "vib_phys_z", U(1, 5, n)); put(x, "vib_crest", U(4.5, 10, n))
    put(x, "snd_z_level", U(0.5, 4, n)); put(x, "snd_z_hf", U(0, 3, n)); put(x, "snd_z_lf", U(1, 4, n))
    put(x, "snd_flat_delta", N(0.05, 0.08, n)); put(x, "snd_impulse", U(1.5, 10, n))
    X.append(severity(x)); y += [6] * n

    # 7 EXTERNAL NOISE: loud sound, machine signals unchanged
    x = base(n, 0.5)
    put(x, "snd_z_level", U(3, 12, n)); put(x, "snd_z_hf", U(0, 6, n)); put(x, "snd_z_lf", U(0, 6, n))
    put(x, "snd_flat_delta", N(0, 0.1, n)); put(x, "snd_tonal_delta", U(-2, 10, n)); put(x, "snd_impulse", U(0, 3, n))
    X.append(severity(x)); y += [7] * n

    X = np.vstack(X); y = np.array(y)
    if noise > 0:
        X = X + rng.normal(0, 1, X.shape) * X.std(0) * noise
        X[:, F["running"]] = np.clip(np.round(X[:, F["running"]]), 0, 1)
    # Sensor dropout: train for missing / untrusted sensors (firmware imputes neutral values)
    for i in range(len(y)):
        for gname, cols in GROUPS.items():
            if gname in PRIMARY.get(int(y[i]), set()):
                continue
            if rng.random() < 0.18:
                for c in cols:
                    X[i, F[c]] = MISSING_VALUE.get(c, 0.0)
    return X, y


def load_csv(paths):
    X, y = [], []
    for pat in paths:
        for p in glob.glob(pat):
            with open(p, newline="") as fh:
                for row in csv.DictReader(fh):
                    try:
                        lab = int(row.get("label", -1))
                    except ValueError:
                        continue
                    if lab < 0 or lab >= len(CLASSES):
                        continue
                    X.append([float(row[f]) for f in FEATURES]); y.append(lab)
            print(f"  loaded {p}")
    return np.array(X, dtype=float).reshape(-1, len(FEATURES)), np.array(y, dtype=int)


def train(X, y, w, hidden=24, epochs=60, lr=3e-3, l2=1e-4, seed=1):
    rng = np.random.default_rng(seed)
    nf, nc = X.shape[1], len(CLASSES)
    W1 = rng.normal(0, np.sqrt(2 / nf), (hidden, nf)); b1 = np.zeros(hidden)
    W2 = rng.normal(0, np.sqrt(1 / hidden), (nc, hidden)); b2 = np.zeros(nc)
    params = [W1, b1, W2, b2]
    m = [np.zeros_like(p) for p in params]; v = [np.zeros_like(p) for p in params]
    t = 0
    Y = np.eye(nc)[y]
    for ep in range(epochs):
        idx = rng.permutation(len(y))
        for s in range(0, len(y), 64):
            bi = idx[s:s + 64]
            xb, yb, wb = X[bi], Y[bi], w[bi][:, None]
            h = np.maximum(0, xb @ W1.T + b1)
            z = h @ W2.T + b2
            z -= z.max(1, keepdims=True)
            p = np.exp(z); p /= p.sum(1, keepdims=True)
            dz = (p - yb) * wb / wb.sum()
            gW2 = dz.T @ h + l2 * W2; gb2 = dz.sum(0)
            dh = (dz @ W2) * (h > 0)
            gW1 = dh.T @ xb + l2 * W1; gb1 = dh.sum(0)
            t += 1
            for i, g in enumerate([gW1, gb1, gW2, gb2]):
                m[i] = 0.9 * m[i] + 0.1 * g
                v[i] = 0.999 * v[i] + 0.001 * g * g
                params[i] -= lr * (m[i] / (1 - 0.9 ** t)) / (np.sqrt(v[i] / (1 - 0.999 ** t)) + 1e-8)
    return params


def predict(params, X):
    W1, b1, W2, b2 = params
    z = np.maximum(0, X @ W1.T + b1) @ W2.T + b2
    z -= z.max(1, keepdims=True)
    p = np.exp(z)
    return p / p.sum(1, keepdims=True)


def carr(a, fmt="{:.6g}f"):
    return "{" + ",".join(fmt.format(float(v)) for v in np.ravel(a)) + "}"


def export(path, params, mu, sd, nmu, nsd, info, acc):
    W1, b1, W2, b2 = params
    H = W1.shape[0]
    rows1 = ",\n  ".join(carr(r) for r in W1)
    rows2 = ",\n  ".join(carr(r) for r in W2)
    txt = f"""// Auto-generated by tools/train_model.py - do not edit by hand.
// {info}
#pragma once

#define AI_N_FEATURES {len(FEATURES)}
#define AI_N_HIDDEN   {H}
#define AI_N_CLASSES  {len(CLASSES)}

static const char* const AI_FEATURE_NAMES[AI_N_FEATURES] = {{{",".join('"%s"' % f for f in FEATURES)}}};
static const char* const AI_CLASS_NAMES[AI_N_CLASSES] = {{{",".join('"%s"' % c for c in CLASSES)}}};
static const char AI_MODEL_INFO[] = "{info}";
static const float AI_VAL_ACCURACY = {acc:.4f}f;

// Input standardisation
static const float AI_FEAT_MEAN[AI_N_FEATURES] = {carr(mu)};
static const float AI_FEAT_STD[AI_N_FEATURES]  = {carr(sd)};
// Healthy-class statistics (raw units) for the novelty / unknown-anomaly score
static const float AI_NORMAL_MEAN[AI_N_FEATURES] = {carr(nmu)};
static const float AI_NORMAL_STD[AI_N_FEATURES]  = {carr(nsd)};

static const float AI_W1[AI_N_HIDDEN][AI_N_FEATURES] = {{
  {rows1}}};
static const float AI_B1[AI_N_HIDDEN] = {carr(b1)};
static const float AI_W2[AI_N_CLASSES][AI_N_HIDDEN] = {{
  {rows2}}};
static const float AI_B2[AI_N_CLASSES] = {carr(b2)};
"""
    pathlib.Path(path).write_text(txt, encoding="utf-8", newline="\n")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--synthetic", type=int, default=0, help="synthetic samples per class")
    ap.add_argument("--csv", nargs="*", default=[], help="real labelled feature CSV files (globs ok)")
    ap.add_argument("--real-weight", type=float, default=3.0, help="loss weight of real samples")
    ap.add_argument("--hidden", type=int, default=24)
    ap.add_argument("--epochs", type=int, default=60)
    ap.add_argument("--seed", type=int, default=7)
    ap.add_argument("--out", default=str(pathlib.Path(__file__).resolve().parents[1] / "src" / "ai_model.h"))
    a = ap.parse_args()
    rng = np.random.default_rng(a.seed)

    Xs, ys, ws, src = [], [], [], []
    if a.synthetic:
        X, y = synth(rng, a.synthetic); Xs.append(X); ys.append(y); ws.append(np.ones(len(y)))
        src.append(f"{len(y)} synthetic")
    if a.csv:
        X, y = load_csv(a.csv)
        if len(y):
            Xs.append(X); ys.append(y); ws.append(np.full(len(y), a.real_weight)); src.append(f"{len(y)} real")
    if not Xs:
        sys.exit("No data: pass --synthetic N and/or --csv files")
    X = np.vstack(Xs); y = np.concatenate(ys); w = np.concatenate(ws)
    real = np.concatenate([np.full(len(yy), not (a.synthetic and i == 0)) for i, yy in enumerate(ys)])
    print("Samples per class:", {CLASSES[c]: int((y == c).sum()) for c in range(len(CLASSES))})

    perm = rng.permutation(len(y)); cut = int(0.8 * len(y))
    tr, va = perm[:cut], perm[cut:]
    mu = X[tr].mean(0); sd = X[tr].std(0) + 1e-6
    Z = (X - mu) / sd
    params = train(Z[tr], y[tr], w[tr], hidden=a.hidden, epochs=a.epochs, seed=a.seed)
    pv = predict(params, Z[va]).argmax(1)
    acc = float((pv == y[va]).mean())
    print(f"\nValidation accuracy: {acc*100:.1f}%  ({len(va)} samples)")
    rv = real[va]
    if rv.any():
        racc = float((pv[rv] == y[va][rv]).mean())
        print(f"  on REAL recorded samples only: {racc*100:.1f}%  ({int(rv.sum())} samples)")
        for c in sorted(set(y[va][rv].tolist())):
            m = rv & (y[va] == c)
            print(f"    {CLASSES[c]:<26} {float((pv[m] == c).mean())*100:5.1f}%  ({int(m.sum())})")
    cm = np.zeros((len(CLASSES), len(CLASSES)), int)
    for t_, p_ in zip(y[va], pv):
        cm[t_, p_] += 1
    print("Confusion matrix (rows = true, cols = predicted):")
    print("      " + " ".join(f"{i:>5}" for i in range(len(CLASSES))))
    for i, r in enumerate(cm):
        print(f"{i:>2} {CLASSES[i][:3]} " + " ".join(f"{v:>5}" for v in r))

    nX = X[y == 0]
    nmu = nX.mean(0); nsd = nX.std(0) + 1e-3
    info = (f"trained {datetime.date.today()} on {' + '.join(src)} samples, "
            f"val acc {acc*100:.1f}%, {len(FEATURES)}-{a.hidden}-{len(CLASSES)} MLP")
    # Retrain on everything for the exported model
    params = train(Z, y, w, hidden=a.hidden, epochs=a.epochs, seed=a.seed)
    export(a.out, params, mu, sd, nmu, nsd, info, acc)
    print(f"\nWrote {a.out}\n{info}")


if __name__ == "__main__":
    main()
