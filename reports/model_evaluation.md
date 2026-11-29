# AeroShaft predictive-maintenance model - evaluation report

Generated 2026-11-03 20:24 by `tools/evaluate_models.py` (13 s).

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
| Synthetic train | 12000 | 1500 per class, fault severity 35-100 %, sensor dropout |
| Real train | 530 | 7 sessions from `data/*.csv` |
| Synthetic test | 4000 | unseen generator seed |
| Stress test | 4000 | **early faults only** (severity 20-50 %) + 15 % extra measurement noise |
| Real held-out | 151 | 3 sessions never used for training |

Pre-processing: standardisation with training-set mean/std (stored in `ai_model.h`), the same clipping limits as the
firmware, neutral values for missing sensors. Features: the 16 relative features listed in `tools/train_model.py`
(FFT band z-scores, tonality, spectral flatness, impact rate, vibration RMS z-score, peak/RMS crest factor,
load-normalised vibration, current z-score / load / ripple, motor rise, I^2R thermal residual, temperature slope, running).

## Model comparison

| Model | Size on device | Fits ESP32 | Acc % | Macro P % | Macro R % | Macro F1 % | Stress F1 % | Real held-out acc % | False-fault s/h (real, voted) |
|---|---|---|---|---|---|---|---|---|---|
| Logistic regression | 136 weights | yes | 97.9 | 97.9 | 97.9 | 97.9 | 82.3 | 68.9 | 0 |
| Gaussian naive Bayes | 256 params | yes | 89.9 | 91.4 | 89.9 | 89.6 | 71.4 | 66.2 | 0 |
| Decision tree (d=8) | <=511 nodes | yes | 95.5 | 95.6 | 95.5 | 95.5 | 75.7 | 66.9 | 0 |
| Random forest (30x d8) | ~10k nodes | yes | 97.6 | 97.6 | 97.6 | 97.6 | 81.4 | 66.9 | 0 |
| k-NN (k=7) | stores all training data | no | 98.0 | 98.0 | 98.0 | 98.0 | 85.4 | 66.9 | 0 |
| RBF SVM | stores support vectors | no | 98.5 | 98.5 | 98.5 | 98.5 | 84.9 | 66.9 | 0 |
| MLP 16-24-8 (deployed) | 608 weights, 2.4 KB | yes | 98.6 | 98.6 | 98.6 | 98.6 | 84.8 | 66.9 | 0 |

* **Selected for the ESP32: MLP 16-24-8 (deployed).** Best deployable model on the stress test: MLP 16-24-8 (deployed)
  (difference to the MLP +0.0 F1 points; the MLP is kept when within 2 points because it is the smallest
  accurate model and already integrated with confidence scoring).
* k-NN and SVM are shown as references only: they must store the training data or support vectors on the device.
* int8 weight quantisation of the MLP: accuracy 98.58 % vs 98.60 % float - the ESP32-S3 has an FPU, so
  float32 is kept (2.4 KB, ~0.27 ms per inference measured on the device).

## Deployed MLP - unseen synthetic test

| Class | Precision % | Recall % | F1 % | Support |
|---|---|---|---|---|
| NORMAL | 94.3 | 95.6 | 94.9 | 500 |
| IMBALANCE / MISALIGNMENT | 99.8 | 98.8 | 99.3 | 500 |
| BEARING WEAR / GRINDING | 99.6 | 99.4 | 99.5 | 500 |
| FRICTION / BRAKE DRAG | 99.2 | 99.8 | 99.5 | 500 |
| ELECTRICAL OVERLOAD | 99.4 | 99.2 | 99.3 | 500 |
| OVERHEATING / COOLING | 100.0 | 99.2 | 99.6 | 500 |
| LOOSE PART / RATTLE | 99.6 | 99.8 | 99.7 | 500 |
| EXTERNAL NOISE | 97.0 | 97.0 | 97.0 | 500 |

| true \ pred | NORM | IMBAL | BEAR | FRIC | ELEC | HEAT | RATT | EXT |
|---|---|---|---|---|---|---|---|---|
| NORM | 478 | 1 | 2 | 1 | 2 | 0 | 1 | 15 |
| IMBAL | 6 | 494 | 0 | 0 | 0 | 0 | 0 | 0 |
| BEAR | 2 | 0 | 497 | 0 | 0 | 0 | 1 | 0 |
| FRIC | 0 | 0 | 0 | 499 | 1 | 0 | 0 | 0 |
| ELEC | 3 | 0 | 0 | 1 | 496 | 0 | 0 | 0 |
| HEAT | 2 | 0 | 0 | 2 | 0 | 496 | 0 | 0 |
| RATT | 1 | 0 | 0 | 0 | 0 | 0 | 499 | 0 |
| EXT | 15 | 0 | 0 | 0 | 0 | 0 | 0 | 485 |

## Deployed MLP - early-fault / noisy stress test

| Class | Precision % | Recall % | F1 % |
|---|---|---|---|
| NORMAL | 44.4 | 94.4 | 60.4 |
| IMBALANCE / MISALIGNMENT | 98.3 | 81.2 | 88.9 |
| BEARING WEAR / GRINDING | 97.6 | 81.8 | 89.0 |
| FRICTION / BRAKE DRAG | 97.0 | 82.8 | 89.3 |
| ELECTRICAL OVERLOAD | 94.3 | 72.6 | 82.0 |
| OVERHEATING / COOLING | 98.4 | 88.6 | 93.3 |
| LOOSE PART / RATTLE | 99.5 | 86.6 | 92.6 |
| EXTERNAL NOISE | 91.9 | 75.0 | 82.6 |

| true \ pred | NORM | IMBAL | BEAR | FRIC | ELEC | HEAT | RATT | EXT |
|---|---|---|---|---|---|---|---|---|
| NORM | 472 | 2 | 2 | 0 | 4 | 1 | 0 | 19 |
| IMBAL | 89 | 406 | 2 | 3 | 0 | 0 | 0 | 0 |
| BEAR | 85 | 1 | 409 | 0 | 0 | 0 | 2 | 3 |
| FRIC | 52 | 2 | 5 | 414 | 17 | 6 | 0 | 4 |
| ELEC | 132 | 0 | 0 | 5 | 363 | 0 | 0 | 0 |
| HEAT | 50 | 0 | 0 | 5 | 1 | 443 | 0 | 1 |
| RATT | 59 | 1 | 1 | 0 | 0 | 0 | 433 | 6 |
| EXT | 124 | 1 | 0 | 0 | 0 | 0 | 0 | 375 |

### Real recordings, held-out sessions (151 samples, 3 sessions)

Only these classes have real recordings: NORMAL, EXTERNAL NOISE.

| true \ pred | NORM | EXT |
|---|---|---|
| NORM | 101 | 0 |
| EXT | 50 | 0 |

After the device's 5-of-8 voting: 0 false fault-seconds in 101 s of normal operation (0 per hour); detection latency for non-normal sessions: [None] s.

## On the device

The classifier runs every second. An alert additionally needs: the class to win 5 of the last 8 seconds, physical
evidence from at least two sensor types (otherwise UNCONFIRMED, max WATCH), and trusted sensors (confidence is scaled
by CM-SSD trust). Time-to-limit forecasts and LifeTrace degradation add the *predictive* part: they warn before a
limit is crossed.

Exported model: trained 2026-11-03 on 16000 synthetic + 681 real samples, test macro-F1 98.6% (synthetic), 16-24-8 MLP
