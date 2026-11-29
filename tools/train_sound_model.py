"""Train, compare and validate the KY-038 sound classifier; export src/sound_model.h.

Input : data/sound/sound_features.csv  (tools/build_sound_dataset.py)
Output: src/sound_model.h, reports/sound_model_evaluation.md, reports/sound_metrics.json

Validation is on held-out SOURCES (ESC-50 fold 5, unseen sentences, unseen ringtones,
unseen generator scenarios) - no window of a test recording is ever used for training.
Besides per-window metrics, every test recording is replayed through the firmware's
decision logic (4-of-6 vote, confidence >= 0.60, uncertainty threshold) to count how
often music / speech / environment / impacts would CONFIRM a mechanical sound.
Needs numpy + scikit-learn.
"""
import argparse, csv, datetime, json, pathlib, sys, time
import numpy as np
from sklearn.linear_model import LogisticRegression
from sklearn.tree import DecisionTreeClassifier
from sklearn.ensemble import RandomForestClassifier
from sklearn.neighbors import KNeighborsClassifier
from sklearn.metrics import precision_recall_fscore_support, confusion_matrix, accuracy_score

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import sound_dsp

ROOT = pathlib.Path(__file__).resolve().parents[1]
CLASSES = ["NORMAL ELEVATOR", "MECHANICAL", "MUSIC", "SPEECH", "ENVIRONMENT", "IMPACT"]
SHORT = ["NORM", "MECH", "MUSIC", "SPEECH", "ENV", "IMPACT"]
NC = len(CLASSES); MECH = 1
VOTE_N, VOTE_K, CONF_MIN, UNCERTAIN_P = 6, 4, 0.60, 0.55     # must match src/sound_classifier.cpp


# ------------------------------------------------------------------ MLP (same form as the firmware)
def train_mlp(Z, y, w, hidden=32, epochs=80, lr=3e-3, l2=1e-4, seed=3):
    rng = np.random.default_rng(seed); nf = Z.shape[1]
    W1 = rng.normal(0, np.sqrt(2 / nf), (hidden, nf)); b1 = np.zeros(hidden)
    W2 = rng.normal(0, np.sqrt(1 / hidden), (NC, hidden)); b2 = np.zeros(NC)
    P = [W1, b1, W2, b2]; m = [np.zeros_like(p) for p in P]; v = [np.zeros_like(p) for p in P]; t = 0
    Y = np.eye(NC)[y]
    for ep in range(epochs):
        idx = rng.permutation(len(y))
        for s in range(0, len(y), 128):
            bi = idx[s:s + 128]; xb, yb, wb = Z[bi], Y[bi], w[bi][:, None]
            h = np.maximum(0, xb @ W1.T + b1); z = h @ W2.T + b2; z -= z.max(1, keepdims=True)
            p = np.exp(z); p /= p.sum(1, keepdims=True)
            dz = (p - yb) * wb / wb.sum()
            g = [None, None, None, None]
            g[2] = dz.T @ h + l2 * W2; g[3] = dz.sum(0)
            dh = (dz @ W2) * (h > 0); g[0] = dh.T @ xb + l2 * W1; g[1] = dh.sum(0)
            t += 1
            for i in range(4):
                m[i] = 0.9 * m[i] + 0.1 * g[i]; v[i] = 0.999 * v[i] + 0.001 * g[i] ** 2
                P[i] -= lr * (m[i] / (1 - 0.9 ** t)) / (np.sqrt(v[i] / (1 - 0.999 ** t)) + 1e-8)
    return P


def mlp_proba(P, Z):
    W1, b1, W2, b2 = P
    z = np.maximum(0, Z @ W1.T + b1) @ W2.T + b2; z -= z.max(1, keepdims=True)
    p = np.exp(z); return p / p.sum(1, keepdims=True)


class MLP:
    def fit(self, Z, y, w): self.P = train_mlp(Z, y, w); return self
    def predict_proba(self, Z): return mlp_proba(self.P, Z)
    def predict(self, Z): return self.predict_proba(Z).argmax(1)


# ------------------------------------------------------------------ evaluation helpers
def metrics(y, p):
    pr, rc, f1, sup = precision_recall_fscore_support(y, p, labels=range(NC), zero_division=0)
    return {"accuracy": float(accuracy_score(y, p)), "macro_f1": float(f1.mean()),
            "per_class": {CLASSES[c]: {"precision": float(pr[c]), "recall": float(rc[c]), "f1": float(f1[c]), "support": int(sup[c])} for c in range(NC)},
            "confusion": confusion_matrix(y, p, labels=range(NC)).tolist()}


def replay(proba, y, groups):
    """Firmware decision logic per test recording: a mechanical sound is CONFIRMED when
    MECHANICAL wins >= 4 of the last 6 windows with p >= 0.60 each."""
    out = {"recordings": {}, "false_confirm_recordings": 0, "nonmech_recordings": 0,
           "false_confirm_seconds": 0, "nonmech_seconds": 0, "mech_recordings": 0, "mech_detected": 0, "uncertain_windows": 0}
    order = {}
    for i, g in enumerate(groups):
        order.setdefault(g, []).append(i)
    for g, idx in order.items():
        lab = int(np.bincount(y[idx]).argmax()); hist = []; confirmed = False; fc = 0; state = False
        for i in idx:
            p = proba[i]; c = int(p.argmax())
            if p.max() < UNCERTAIN_P:
                out["uncertain_windows"] += 1
            hist.append(c == MECH and p[MECH] >= CONF_MIN); hist = hist[-VOTE_N:]
            votes = sum(hist)
            if not state and votes >= VOTE_K:
                state = True
            elif state and votes <= 1:                         # hysteresis exit (firmware MECH_EXIT)
                state = False
            if state:
                confirmed = True
                if lab != MECH:
                    fc += 1
        if lab == MECH:
            out["mech_recordings"] += 1; out["mech_detected"] += int(confirmed)
        else:
            out["nonmech_recordings"] += 1; out["nonmech_seconds"] += len(idx)
            out["false_confirm_seconds"] += fc; out["false_confirm_recordings"] += int(fc > 0)
            if fc:
                out["recordings"][g] = fc
    return out


def table(rows, head):
    s = "| " + " | ".join(head) + " |\n|" + "|".join(["---"] * len(head)) + "|\n"
    return s + "".join("| " + " | ".join(str(c) for c in r) + " |\n" for r in rows)


def cm_md(cm):
    return table([[SHORT[i]] + cm[i] for i in range(NC)], ["true \\ pred"] + SHORT)


def carr(a):
    return "{" + ",".join(f"{float(v):.6g}f" for v in np.ravel(a)) + "}"


def export(path, P, mu, sd, info):
    W1, b1, W2, b2 = P
    txt = f"""// Auto-generated by tools/train_sound_model.py - do not edit by hand.
// {info}
#pragma once

#define SND_N_FEATURES {len(sound_dsp.FEATURES)}
#define SND_N_HIDDEN   {W1.shape[0]}
#define SND_N_CLASSES  {NC}

static const char* const SND_FEATURE_NAMES[SND_N_FEATURES] = {{{",".join('"%s"' % f for f in sound_dsp.FEATURES)}}};
static const char* const SND_CLASS_NAMES[SND_N_CLASSES] = {{{",".join('"%s"' % c for c in CLASSES)}}};
static const char SND_MODEL_INFO[] = "{info}";

static const float SND_FEAT_MEAN[SND_N_FEATURES] = {carr(mu)};
static const float SND_FEAT_STD[SND_N_FEATURES]  = {carr(sd)};
static const float SND_W1[SND_N_HIDDEN][SND_N_FEATURES] = {{
  {(","+chr(10)+"  ").join(carr(r) for r in W1)}}};
static const float SND_B1[SND_N_HIDDEN] = {carr(b1)};
static const float SND_W2[SND_N_CLASSES][SND_N_HIDDEN] = {{
  {(","+chr(10)+"  ").join(carr(r) for r in W2)}}};
static const float SND_B2[SND_N_CLASSES] = {carr(b2)};
"""
    pathlib.Path(path).write_text(txt, encoding="utf-8", newline="\n")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--data", default=str(ROOT / "data" / "sound" / "sound_features.csv"))
    ap.add_argument("--no-export", action="store_true")
    a = ap.parse_args(); t0 = time.time()
    rows = list(csv.DictReader(open(a.data, newline="")))
    X = np.array([[float(r[f]) for f in sound_dsp.FEATURES] for r in rows])
    y = np.array([int(r["label"]) for r in rows]); g = np.array([r["group"] for r in rows])
    tr = np.array([r["split"] == "train" for r in rows]); te = ~tr
    mu = X[tr].mean(0); sd = X[tr].std(0) + 1e-6; Z = (X - mu) / sd
    cnt = np.bincount(y[tr], minlength=NC); w = (len(y[tr]) / (NC * cnt))[y]          # balanced classes
    print("train", cnt.tolist(), "test", np.bincount(y[te], minlength=NC).tolist())

    cands = {"Logistic regression": (LogisticRegression(max_iter=3000), "138 weights", True),
             "Decision tree (d=10)": (DecisionTreeClassifier(max_depth=10, random_state=0), "<=2047 nodes", True),
             "Random forest (40x d10)": (RandomForestClassifier(n_estimators=40, max_depth=10, random_state=0, n_jobs=-1), "~40k nodes", False),
             "k-NN (k=9)": (KNeighborsClassifier(n_neighbors=9), "stores training set", False),
             "MLP 22-32-6 (deployed)": (MLP(), "934 weights, 3.7 KB", True)}
    res = {}
    for name, (m, size, dep) in cands.items():
        try:
            m.fit(Z[tr], y[tr], w[tr]) if isinstance(m, MLP) else m.fit(Z[tr], y[tr], sample_weight=w[tr])
        except TypeError:
            m.fit(Z[tr], y[tr])
        proba = m.predict_proba(Z[te]); pred = proba.argmax(1)
        r = {"size": size, "deployable": dep, "test": metrics(y[te], pred), "replay": replay(proba, y[te], g[te])}
        res[name] = (m, r)
        pc = r["test"]["per_class"]["MECHANICAL"]; rp = r["replay"]
        print(f"  {name:<24} acc {r['test']['accuracy']:.3f} F1 {r['test']['macro_f1']:.3f} | MECH P {pc['precision']:.3f} R {pc['recall']:.3f}"
              f" | false-confirm recs {rp['false_confirm_recordings']}/{rp['nonmech_recordings']}  mech detected {rp['mech_detected']}/{rp['mech_recordings']}")

    chosen = "MLP 22-32-6 (deployed)"; mlp, mr = res[chosen]
    # per-source false "mechanical" rate (window level, before voting)
    proba = mlp.predict_proba(Z[te]); pred = proba.argmax(1)
    src = np.array([gg.split(":")[0] for gg in g[te]]); yt = y[te]
    src_rows = []
    for s_ in sorted(set(src)):
        m_ = src == s_
        lab = CLASSES[int(np.bincount(yt[m_]).argmax())]
        src_rows.append([s_, lab, int(m_.sum()), f"{(pred[m_] == yt[m_]).mean()*100:.1f}", f"{(pred[m_] == MECH).mean()*100:.1f}"])
    kinds = {}
    for i in np.nonzero(yt == MECH)[0]:
        kd = g[te][i].split(":")[1]; kinds.setdefault(kd, []).append(pred[i] == MECH)
    kind_rows = [[k, len(v), f"{np.mean(v)*100:.1f}"] for k, v in sorted(kinds.items())]
    unc = (proba.max(1) < UNCERTAIN_P).mean()

    info = ""
    if not a.no_export:
        mu2 = X.mean(0); sd2 = X.std(0) + 1e-6
        cnt2 = np.bincount(y, minlength=NC); w2 = (len(y) / (NC * cnt2))[y]
        final = train_mlp((X - mu2) / sd2, y, w2)
        pcm = mr["test"]["per_class"]["MECHANICAL"]
        info = (f"trained {datetime.date.today()} on {len(y)} windows (ESC-50 + TTS speech + ringtones + procedural), "
                f"held-out macro-F1 {mr['test']['macro_f1']*100:.1f}%, MECH P {pcm['precision']*100:.0f}% R {pcm['recall']*100:.0f}%, 22-32-6 MLP")
        export(ROOT / "src" / "sound_model.h", final, mu2, sd2, info)

    rep = ROOT / "reports"; rep.mkdir(exist_ok=True)
    json.dump({k: v[1] for k, v in res.items()} | {"_meta": {"chosen": chosen, "exported": info, "uncertain_rate": float(unc)}},
              open(rep / "sound_metrics.json", "w"), indent=1)
    comp = [[k, v[1]["size"], "yes" if v[1]["deployable"] else "no", f"{v[1]['test']['accuracy']*100:.1f}", f"{v[1]['test']['macro_f1']*100:.1f}",
             f"{v[1]['test']['per_class']['MECHANICAL']['precision']*100:.1f}", f"{v[1]['test']['per_class']['MECHANICAL']['recall']*100:.1f}",
             f"{v[1]['replay']['false_confirm_recordings']}/{v[1]['replay']['nonmech_recordings']}",
             f"{v[1]['replay']['mech_detected']}/{v[1]['replay']['mech_recordings']}"] for k, v in res.items()]
    pc = mr["test"]["per_class"]
    rp = mr["replay"]
    md = f"""# KY-038 sound classifier - evaluation report

Generated {datetime.datetime.now():%Y-%m-%d %H:%M} by `tools/train_sound_model.py` ({time.time()-t0:.0f} s).

## Read this first
* **Mechanical-fault sounds are synthetic** (physics-based generators: bearing defect, grinding, squeal,
  gear damage, rubbing, loose-part rattle). Music, speech, environment and impact sounds are **real
  recordings** (ESC-50, Windows speech synthesis, Windows ringtones) plus procedural music/taps. Every
  sample passes through a simulation of the KY-038 + ESP32 capture and the exact firmware feature code.
* Test results are on **held-out sources** (ESC-50 fold 5, unseen sentences, unseen ringtones, unseen
  generator scenarios). They show the model separates these sound types; they are not a measurement of
  real elevator faults, which have not been recorded yet.

## Data
Train windows per class: {np.bincount(y[tr], minlength=NC).tolist()} · test: {np.bincount(y[te], minlength=NC).tolist()} ({', '.join(CLASSES)}).
Features (22, per 1 s window, `tools/sound_dsp.py` = `src/sound_analyzer.cpp`): activity above the adaptive
background, 8-band spectral shape, centroid, roll-off, flatness, tonality, harmonic ratio, spectral flux,
level variation, centroid and dominant-frequency movement, impact rate and regularity, crest factor,
share of clean frames.

## Model comparison (held-out test windows)
{table(comp, ["Model", "Size", "Fits ESP32", "Acc %", "Macro F1 %", "MECH precision %", "MECH recall %", "Non-mech recordings that confirm MECH", "Mech recordings detected"])}
Selected: **{chosen}** (runs in well under 1 ms on the ESP32-S3).

## Deployed model - per class (held-out windows)
{table([[c, f"{pc[c]['precision']*100:.1f}", f"{pc[c]['recall']*100:.1f}", f"{pc[c]['f1']*100:.1f}", pc[c]['support']] for c in CLASSES], ["Class", "Precision %", "Recall %", "F1 %", "Windows"])}
{cm_md(mr["test"]["confusion"])}
## False "mechanical" predictions by source (held-out, single windows, before voting)
{table(src_rows, ["Source", "Class", "Windows", "Correct %", "Predicted MECHANICAL %"])}
## Mechanical detection by fault type (single windows)
{table(kind_rows, ["Fault type", "Windows", "Recall %"])}
## Firmware decision logic replayed on the held-out recordings
* Non-mechanical recordings (music, speech, environment, impacts, normal): **{rp['false_confirm_recordings']} of {rp['nonmech_recordings']}**
  ever reached a confirmed mechanical sound ({rp['false_confirm_seconds']} confirmed seconds in {rp['nonmech_seconds']} s).
* Mechanical recordings confirmed: {rp['mech_detected']} of {rp['mech_recordings']}.
* Windows below the {UNCERTAIN_P:.2f} confidence threshold (reported as UNCERTAIN, never as a fault): {unc*100:.1f} %.
{('* Recordings that falsely confirmed: ' + ', '.join(f'{k} ({v} s)' for k, v in list(rp['recordings'].items())[:15])) if rp['recordings'] else ''}

On the device a confirmed mechanical sound alone is still **not** a fault alert: it also needs vibration or
motor-current evidence (or, when neither sensor is fitted, it is reported only as an unverified WATCH).

Exported: {info or 'no (--no-export)'}
"""
    (rep / "sound_model_evaluation.md").write_text(md, encoding="utf-8")
    print(f"\nWrote reports/sound_model_evaluation.md" + ("" if a.no_export else " and src/sound_model.h"))


if __name__ == "__main__":
    main()
