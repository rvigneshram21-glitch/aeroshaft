"""Train, compare and validate predictive-maintenance models, then export the
selected one to src/ai_model.h for the ESP32-S3.

Pipeline
  1. Data      synthetic physics-informed samples (all 8 classes) + real labelled
               recordings in data/*.csv (tools/collect_data.py)
  2. Prepare   standardisation (fit on training data only), clipping as on-device
  3. Features  the 16 relative features the firmware computes every second
               (FFT band z-scores, tonality, flatness, impacts, vibration RMS z,
               peak/RMS crest, load-normalised vibration, current z/load/ripple,
               motor rise, I^2R thermal residual, temperature slope, running)
  4. Models    logistic regression, Gaussian naive Bayes, decision tree, random
               forest, k-NN, RBF-SVM, and the 16-24-8 MLP that runs on the ESP32
  5. Validate  unseen synthetic test set (other seed), early-fault/noisy stress
               test, and real recording SESSIONS held out from training
               (group split, no leakage between consecutive seconds)
  6. Metrics   accuracy, macro precision/recall/F1, per-class report, confusion
               matrix, false alarms per hour after the device's 5-of-8 voting
  7. Deploy    int8-quantisation check, size/latency estimate, export MLP

Usage:  python tools/evaluate_models.py [--per-class 1500] [--no-export]
Writes: reports/model_evaluation.md, reports/metrics.json, data/synthetic/*.csv,
        src/ai_model.h (unless --no-export)
Needs:  numpy, scikit-learn
"""
import argparse, csv, datetime, glob, json, pathlib, sys, time
import numpy as np
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import train_model as tm
from sklearn.linear_model import LogisticRegression
from sklearn.naive_bayes import GaussianNB
from sklearn.tree import DecisionTreeClassifier
from sklearn.ensemble import RandomForestClassifier
from sklearn.neighbors import KNeighborsClassifier
from sklearn.svm import SVC
from sklearn.metrics import accuracy_score, precision_recall_fscore_support, confusion_matrix

ROOT = pathlib.Path(__file__).resolve().parents[1]
C = tm.CLASSES
NC = len(C)
SHORT = ["NORM", "IMBAL", "BEAR", "FRIC", "ELEC", "HEAT", "RATT", "EXT"]


# ------------------------------------------------------------------ data
def load_sessions(pattern):
    """Real recordings split into sessions: a new session starts at a new file
    or when the device timestamp jumps by more than 5 s (another condition)."""
    sess = []
    for p in sorted(glob.glob(pattern)):
        rows = list(csv.DictReader(open(p, newline="")))
        cur, last = [], None
        for r in rows:
            try:
                lab = int(r["label"]); t = float(r["t_s"])
            except (KeyError, ValueError):
                continue
            if lab < 0 or lab >= NC:
                continue
            if last is not None and (t - last > 5 or t < last):
                sess.append((pathlib.Path(p).name, cur)); cur = []
            cur.append(([float(r[f]) for f in tm.FEATURES], lab)); last = t
        if cur:
            sess.append((pathlib.Path(p).name, cur))
    out = []
    for i, (name, rows) in enumerate(sess):
        X = np.array([r[0] for r in rows]); y = np.array([r[1] for r in rows])
        out.append({"id": i, "file": name, "X": X, "y": y, "label": int(np.bincount(y).argmax()), "n": len(y)})
    return out


def split_sessions(sessions):
    """Hold out about one third of the sessions of every class (at least one),
    always the later ones, so training never sees the test sessions."""
    test_ids = set()
    for c in sorted({s["label"] for s in sessions}):
        ss = [s for s in sessions if s["label"] == c]
        k = max(1, round(len(ss) / 3)) if len(ss) > 1 else 0
        for s in ss[len(ss) - k:]:
            test_ids.add(s["id"])
    return [s for s in sessions if s["id"] not in test_ids], [s for s in sessions if s["id"] in test_ids]


def stack(sessions):
    if not sessions:
        return np.zeros((0, len(tm.FEATURES))), np.zeros(0, int)
    return np.vstack([s["X"] for s in sessions]), np.concatenate([s["y"] for s in sessions])


def save_csv(path, X, y):
    path.parent.mkdir(parents=True, exist_ok=True)
    with open(path, "w", newline="") as fh:
        w = csv.writer(fh); w.writerow(["label"] + tm.FEATURES)
        for xi, yi in zip(X, y):
            w.writerow([int(yi)] + [f"{v:.4f}" for v in xi])


# ------------------------------------------------------------------ models
class NumpyMLP:
    """The architecture that runs on the ESP32 (trained with tools/train_model.py)."""
    def __init__(self, hidden=24, epochs=60, seed=7):
        self.hidden, self.epochs, self.seed = hidden, epochs, seed
    def fit(self, Z, y, w=None):
        self.p = tm.train(Z, y, np.ones(len(y)) if w is None else w, hidden=self.hidden, epochs=self.epochs, seed=self.seed)
        return self
    def predict_proba(self, Z):
        return tm.predict(self.p, Z)
    def predict(self, Z):
        return self.predict_proba(Z).argmax(1)


def candidates():
    return {
        "Logistic regression": (lambda: LogisticRegression(max_iter=2000, C=1.0), "136 weights", True),
        "Gaussian naive Bayes": (lambda: GaussianNB(), "256 params", True),
        "Decision tree (d=8)": (lambda: DecisionTreeClassifier(max_depth=8, random_state=0), "<=511 nodes", True),
        "Random forest (30x d8)": (lambda: RandomForestClassifier(n_estimators=30, max_depth=8, random_state=0, n_jobs=-1), "~10k nodes", True),
        "k-NN (k=7)": (lambda: KNeighborsClassifier(n_neighbors=7), "stores all training data", False),
        "RBF SVM": (lambda: SVC(C=3.0, gamma="scale"), "stores support vectors", False),
        "MLP 16-24-8 (deployed)": (lambda: NumpyMLP(), "608 weights, 2.4 KB", True),
    }


def metrics(y, p):
    labels = list(range(NC))
    pr, rc, f1, sup = precision_recall_fscore_support(y, p, labels=labels, zero_division=0)
    present = [c for c in labels if sup[c] > 0]
    return {
        "accuracy": float(accuracy_score(y, p)),
        "macro_precision": float(np.mean([pr[c] for c in present])),
        "macro_recall": float(np.mean([rc[c] for c in present])),
        "macro_f1": float(np.mean([f1[c] for c in present])),
        "per_class": {C[c]: {"precision": float(pr[c]), "recall": float(rc[c]), "f1": float(f1[c]), "support": int(sup[c])} for c in labels},
        "confusion": confusion_matrix(y, p, labels=labels).tolist(),
    }


def vote_false_alarms(model, mu, sd, sessions):
    """Replay real sessions second by second through the device's 5-of-8 vote.
    Returns stable-fault seconds per hour on NORMAL sessions and the detection
    latency on non-normal sessions."""
    fa_sec = norm_sec = 0; latencies = []
    for s in sessions:
        pred = model.predict((s["X"] - mu) / sd)
        hist, stable, first = [], 0, None
        for i, p in enumerate(pred):
            hist.append(int(p)); hist = hist[-8:]
            mode = max(set(hist), key=hist.count)
            if hist.count(mode) >= 5:
                stable = mode
            if s["label"] == 0:
                norm_sec += 1
                if stable not in (0, 7):
                    fa_sec += 1
            elif first is None and stable == s["label"]:
                first = i + 1
        if s["label"] != 0:
            latencies.append(first)
    return {"normal_seconds": norm_sec, "false_fault_seconds": fa_sec,
            "false_fault_seconds_per_hour": 3600.0 * fa_sec / norm_sec if norm_sec else None,
            "detection_latency_s": latencies}


def quantised_accuracy(mlp, Z, y):
    """int8 per-tensor weight quantisation: accuracy change vs float32."""
    W1, b1, W2, b2 = mlp.p
    q = lambda W: np.round(W / (np.abs(W).max() / 127)) * (np.abs(W).max() / 127)
    pq = [q(W1), b1, q(W2), b2]
    return float((tm.predict(pq, Z).argmax(1) == y).mean()), float((mlp.predict(Z) == y).mean())


# ------------------------------------------------------------------ report
def table(rows, head):
    out = "| " + " | ".join(head) + " |\n|" + "|".join(["---"] * len(head)) + "|\n"
    for r in rows:
        out += "| " + " | ".join(str(v) for v in r) + " |\n"
    return out


def cm_table(cm, present=None):
    idx = [i for i in range(NC) if present is None or i in present]
    head = ["true \\ pred"] + [SHORT[i] for i in idx]
    rows = [[SHORT[i]] + [cm[i][j] for j in idx] for i in idx]
    return table(rows, head)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--per-class", type=int, default=1500)
    ap.add_argument("--test-per-class", type=int, default=500)
    ap.add_argument("--real-weight", type=float, default=3.0)
    ap.add_argument("--no-export", action="store_true")
    a = ap.parse_args()
    t0 = time.time()

    # ---------- data ----------
    Xs, ys = tm.synth(np.random.default_rng(7), a.per_class)
    Xt, yt = tm.synth(np.random.default_rng(2026), a.test_per_class)                       # unseen seed
    Xh, yh = tm.synth(np.random.default_rng(99), a.test_per_class, 0.2, 0.5, noise=0.15)   # early + noisy
    sessions = load_sessions(str(ROOT / "data" / "*.csv"))
    tr_s, te_s = split_sessions(sessions)
    Xr, yr = stack(tr_s); Xrt, yrt = stack(te_s)
    save_csv(ROOT / "data" / "synthetic" / "synthetic_train.csv", Xs, ys)
    save_csv(ROOT / "data" / "synthetic" / "synthetic_test.csv", Xt, yt)
    save_csv(ROOT / "data" / "synthetic" / "synthetic_stress_test.csv", Xh, yh)

    Xtr = np.vstack([Xs, Xr]); ytr = np.concatenate([ys, yr])
    wtr = np.concatenate([np.ones(len(ys)), np.full(len(yr), a.real_weight)])
    mu = Xtr.mean(0); sd = Xtr.std(0) + 1e-6
    Z = lambda X: (X - mu) / sd

    print(f"Train: {len(ys)} synthetic + {len(yr)} real ({len(tr_s)} sessions)")
    print(f"Test:  {len(yt)} synthetic unseen, {len(yh)} early/noisy stress, {len(yrt)} real ({len(te_s)} held-out sessions)")

    # ---------- compare ----------
    results = {}
    for name, (mk, size, deployable) in candidates().items():
        m = mk()
        ts = time.time()
        try:
            m.fit(Z(Xtr), ytr, wtr) if isinstance(m, NumpyMLP) else m.fit(Z(Xtr), ytr, sample_weight=wtr)
        except TypeError:
            m.fit(Z(Xtr), ytr)
        fit_s = time.time() - ts
        r = {"size": size, "deployable": deployable, "fit_s": round(fit_s, 2),
             "synthetic_test": metrics(yt, m.predict(Z(Xt))),
             "stress_test": metrics(yh, m.predict(Z(Xh)))}
        if len(yrt):
            r["real_holdout"] = metrics(yrt, m.predict(Z(Xrt)))
            r["real_voting"] = vote_false_alarms(m, mu, sd, te_s)
        results[name] = {"model": m, **r}
        print(f"  {name:<24} synth F1 {r['synthetic_test']['macro_f1']:.3f}  stress F1 {r['stress_test']['macro_f1']:.3f}"
              + (f"  real acc {r['real_holdout']['accuracy']:.3f}" if len(yrt) else "") + f"  ({fit_s:.1f}s)")

    # ---------- select ----------
    deploy = {k: v for k, v in results.items() if v["deployable"]}
    best = max(deploy, key=lambda k: deploy[k]["stress_test"]["macro_f1"])
    mlp_name = "MLP 16-24-8 (deployed)"
    mlp = results[mlp_name]
    gap = deploy[best]["stress_test"]["macro_f1"] - mlp["stress_test"]["macro_f1"]
    chosen = mlp_name if gap <= 0.02 else best
    qacc, facc = quantised_accuracy(mlp["model"], Z(Xt), yt)

    # ---------- final model: all data, exported ----------
    info = ""
    if not a.no_export:
        Xall = np.vstack([Xs, Xt, Xr, Xrt]); yall = np.concatenate([ys, yt, yr, yrt])
        wall = np.concatenate([np.ones(len(ys) + len(yt)), np.full(len(yr) + len(yrt), a.real_weight)])
        mu2 = Xall.mean(0); sd2 = Xall.std(0) + 1e-6
        final = NumpyMLP().fit((Xall - mu2) / sd2, yall, wall)
        nX = Xall[yall == 0]
        info = (f"trained {datetime.date.today()} on {len(ys)+len(yt)} synthetic + {len(yr)+len(yrt)} real samples, "
                f"test macro-F1 {mlp['synthetic_test']['macro_f1']*100:.1f}% (synthetic), 16-24-8 MLP")
        tm.export(str(ROOT / "src" / "ai_model.h"), final.p, mu2, sd2, nX.mean(0), nX.std(0) + 1e-3, info,
                  mlp["synthetic_test"]["accuracy"])

    # ---------- write report ----------
    rep = ROOT / "reports"; rep.mkdir(exist_ok=True)
    js = {k: {kk: vv for kk, vv in v.items() if kk != "model"} for k, v in results.items()}
    js["_meta"] = {"date": str(datetime.datetime.now()), "chosen": chosen, "best_deployable_by_stress_f1": best,
                   "int8_accuracy": qacc, "float_accuracy": facc, "exported_model": info,
                   "train": {"synthetic": len(ys), "real": len(yr), "real_sessions": [s["file"] + f"#{s['id']}" for s in tr_s]},
                   "test": {"synthetic": len(yt), "stress": len(yh), "real": len(yrt), "real_sessions": [s["file"] + f"#{s['id']}" for s in te_s]}}
    (rep / "metrics.json").write_text(json.dumps(js, indent=1))

    rows = []
    for k, v in results.items():
        r = [k, v["size"], "yes" if v["deployable"] else "no",
             f"{v['synthetic_test']['accuracy']*100:.1f}", f"{v['synthetic_test']['macro_precision']*100:.1f}",
             f"{v['synthetic_test']['macro_recall']*100:.1f}", f"{v['synthetic_test']['macro_f1']*100:.1f}",
             f"{v['stress_test']['macro_f1']*100:.1f}"]
        if len(yrt):
            r += [f"{v['real_holdout']['accuracy']*100:.1f}", f"{v['real_voting']['false_fault_seconds_per_hour']:.0f}"
                  if v['real_voting']['false_fault_seconds_per_hour'] is not None else "-"]
        rows.append(r)
    head = ["Model", "Size on device", "Fits ESP32", "Acc %", "Macro P %", "Macro R %", "Macro F1 %", "Stress F1 %"]
    if len(yrt):
        head += ["Real held-out acc %", "False-fault s/h (real, voted)"]
    m = mlp
    pc = m["synthetic_test"]["per_class"]
    pc_rows = [[c, f"{pc[c]['precision']*100:.1f}", f"{pc[c]['recall']*100:.1f}", f"{pc[c]['f1']*100:.1f}", pc[c]["support"]] for c in C]
    spc = m["stress_test"]["per_class"]
    spc_rows = [[c, f"{spc[c]['precision']*100:.1f}", f"{spc[c]['recall']*100:.1f}", f"{spc[c]['f1']*100:.1f}"] for c in C]
    real_txt = ""
    if len(yrt):
        present = sorted(set(yrt.tolist()))
        rv = m["real_voting"]
        real_txt = (f"### Real recordings, held-out sessions ({len(yrt)} samples, {len(te_s)} sessions)\n\n"
                    f"Only these classes have real recordings: {', '.join(C[c] for c in present)}.\n\n"
                    + cm_table(m["real_holdout"]["confusion"], present) +
                    f"\nAfter the device's 5-of-8 voting: {rv['false_fault_seconds']} false fault-seconds in {rv['normal_seconds']} s of "
                    f"normal operation ({rv['false_fault_seconds_per_hour']:.0f} per hour); detection latency for non-normal sessions: "
                    f"{rv['detection_latency_s']} s.\n")
    md = f"""# AeroShaft predictive-maintenance model - evaluation report

Generated {datetime.datetime.now():%Y-%m-%d %H:%M} by `tools/evaluate_models.py` ({time.time()-t0:.0f} s).

## Read this first

* **Six of the eight classes (all real fault types) have no real recordings yet.** Their numbers below come from
  physics-informed *synthetic* data. They show the model separates the fault signatures as defined, **not** that it
  will recognise those faults on a real machine. Record faults on a test rig (`tools/collect_data.py`) and rerun this script.
* Real recordings exist for NORMAL (idle bench, display interference, taps on the microphone) and EXTERNAL NOISE
  (sounds injected into the live microphone with no vibration/current change). They are evaluated on **whole
  sessions held out** from training, so consecutive seconds of one recording never appear on both sides.

## Data

| Set | Samples | Purpose |
|---|---|---|
| Synthetic train | {len(ys)} | {a.per_class} per class, fault severity 35-100 %, sensor dropout |
| Real train | {len(yr)} | {len(tr_s)} sessions from `data/*.csv` |
| Synthetic test | {len(yt)} | unseen generator seed |
| Stress test | {len(yh)} | **early faults only** (severity 20-50 %) + 15 % extra measurement noise |
| Real held-out | {len(yrt)} | {len(te_s)} sessions never used for training |

Pre-processing: standardisation with training-set mean/std (stored in `ai_model.h`), the same clipping limits as the
firmware, neutral values for missing sensors. Features: the 16 relative features listed in `tools/train_model.py`
(FFT band z-scores, tonality, spectral flatness, impact rate, vibration RMS z-score, peak/RMS crest factor,
load-normalised vibration, current z-score / load / ripple, motor rise, I^2R thermal residual, temperature slope, running).

## Model comparison

{table(rows, head)}
* **Selected for the ESP32: {chosen}.** Best deployable model on the stress test: {best}
  (difference to the MLP {gap*100:+.1f} F1 points; the MLP is kept when within 2 points because it is the smallest
  accurate model and already integrated with confidence scoring).
* k-NN and SVM are shown as references only: they must store the training data or support vectors on the device.
* int8 weight quantisation of the MLP: accuracy {qacc*100:.2f} % vs {facc*100:.2f} % float - the ESP32-S3 has an FPU, so
  float32 is kept (2.4 KB, ~0.27 ms per inference measured on the device).

## Deployed MLP - unseen synthetic test

{table(pc_rows, ["Class", "Precision %", "Recall %", "F1 %", "Support"])}
{cm_table(m["synthetic_test"]["confusion"])}
## Deployed MLP - early-fault / noisy stress test

{table(spc_rows, ["Class", "Precision %", "Recall %", "F1 %"])}
{cm_table(m["stress_test"]["confusion"])}
{real_txt}
## On the device

The classifier runs every second. An alert additionally needs: the class to win 5 of the last 8 seconds, physical
evidence from at least two sensor types (otherwise UNCONFIRMED, max WATCH), and trusted sensors (confidence is scaled
by CM-SSD trust). Time-to-limit forecasts and LifeTrace degradation add the *predictive* part: they warn before a
limit is crossed.

Exported model: {info or 'not exported (--no-export)'}
"""
    (rep / "model_evaluation.md").write_text(md, encoding="utf-8")
    print(f"\nSelected: {chosen}; best deployable on stress: {best}; int8 acc {qacc:.4f} vs float {facc:.4f}")
    print(f"Wrote {rep/'model_evaluation.md'} and metrics.json" + ("" if a.no_export else "; exported src/ai_model.h"))


if __name__ == "__main__":
    main()
