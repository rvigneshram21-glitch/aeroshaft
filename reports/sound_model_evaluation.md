# KY-038 sound classifier - evaluation report

Generated 2026-11-03 21:05 by `tools/train_sound_model.py` (13 s).

## Read this first
* **Mechanical-fault sounds are synthetic** (physics-based generators: bearing defect, grinding, squeal,
  gear damage, rubbing, loose-part rattle). Music, speech, environment and impact sounds are **real
  recordings** (ESC-50, Windows speech synthesis, Windows ringtones) plus procedural music/taps. Every
  sample passes through a simulation of the KY-038 + ESP32 capture and the exact firmware feature code.
* Test results are on **held-out sources** (ESC-50 fold 5, unseen sentences, unseen ringtones, unseen
  generator scenarios). They show the model separates these sound types; they are not a measurement of
  real elevator faults, which have not been recorded yet.

## Data
Train windows per class: [1847, 3299, 1733, 3520, 4665, 1209] · test: [474, 850, 429, 760, 1192, 295] (NORMAL ELEVATOR, MECHANICAL, MUSIC, SPEECH, ENVIRONMENT, IMPACT).
Features (22, per 1 s window, `tools/sound_dsp.py` = `src/sound_analyzer.cpp`): activity above the adaptive
background, 8-band spectral shape, centroid, roll-off, flatness, tonality, harmonic ratio, spectral flux,
level variation, centroid and dominant-frequency movement, impact rate and regularity, crest factor,
share of clean frames.

## Model comparison (held-out test windows)
| Model | Size | Fits ESP32 | Acc % | Macro F1 % | MECH precision % | MECH recall % | Non-mech recordings that confirm MECH | Mech recordings detected |
|---|---|---|---|---|---|---|---|---|
| Logistic regression | 138 weights | yes | 74.1 | 74.1 | 80.7 | 77.8 | 3/552 | 78/124 |
| Decision tree (d=10) | <=2047 nodes | yes | 77.1 | 76.7 | 89.8 | 82.0 | 2/552 | 102/124 |
| Random forest (40x d10) | ~40k nodes | no | 84.5 | 83.7 | 93.0 | 92.5 | 0/552 | 94/124 |
| k-NN (k=9) | stores training set | no | 84.6 | 82.6 | 88.5 | 92.6 | 2/552 | 105/124 |
| MLP 22-32-6 (deployed) | 934 weights, 3.7 KB | yes | 85.3 | 84.3 | 92.8 | 92.0 | 1/552 | 110/124 |

Selected: **MLP 22-32-6 (deployed)** (runs in well under 1 ms on the ESP32-S3).

## Deployed model - per class (held-out windows)
| Class | Precision % | Recall % | F1 % | Windows |
|---|---|---|---|---|
| NORMAL ELEVATOR | 96.5 | 97.5 | 97.0 | 474 |
| MECHANICAL | 92.8 | 92.0 | 92.4 | 850 |
| MUSIC | 88.7 | 96.5 | 92.4 | 429 |
| SPEECH | 89.1 | 87.0 | 88.0 | 760 |
| ENVIRONMENT | 84.7 | 75.0 | 79.5 | 1192 |
| IMPACT | 48.2 | 67.5 | 56.2 | 295 |

| true \ pred | NORM | MECH | MUSIC | SPEECH | ENV | IMPACT |
|---|---|---|---|---|---|---|
| NORM | 462 | 0 | 1 | 0 | 1 | 10 |
| MECH | 12 | 782 | 5 | 0 | 25 | 26 |
| MUSIC | 0 | 1 | 414 | 0 | 14 | 0 |
| SPEECH | 0 | 0 | 14 | 661 | 49 | 36 |
| ENV | 3 | 55 | 33 | 65 | 894 | 142 |
| IMPACT | 2 | 5 | 0 | 16 | 73 | 199 |

## False "mechanical" predictions by source (held-out, single windows, before voting)
| Source | Class | Windows | Correct % | Predicted MECHANICAL % |
|---|---|---|---|---|
| esc | ENVIRONMENT | 1471 | 69.6 | 4.1 |
| mech | MECHANICAL | 850 | 92.0 | 92.0 |
| media | MUSIC | 118 | 90.7 | 0.8 |
| music | MUSIC | 311 | 98.7 | 0.0 |
| normal | NORMAL ELEVATOR | 474 | 97.5 | 0.0 |
| taps | IMPACT | 85 | 98.8 | 0.0 |
| tts | SPEECH | 691 | 93.5 | 0.0 |

## Mechanical detection by fault type (single windows)
| Fault type | Windows | Recall % |
|---|---|---|
| bearing | 147 | 100.0 |
| gear | 138 | 92.0 |
| grinding | 152 | 88.8 |
| rattle | 126 | 84.1 |
| rub | 145 | 95.9 |
| squeal | 142 | 90.1 |

## Firmware decision logic replayed on the held-out recordings
* Non-mechanical recordings (music, speech, environment, impacts, normal): **1 of 552**
  ever reached a confirmed mechanical sound (1 confirmed seconds in 3150 s).
* Mechanical recordings confirmed: 110 of 124.
* Windows below the 0.55 confidence threshold (reported as UNCERTAIN, never as a fault): 6.5 %.
* Recordings that falsely confirmed: esc:5-160614-D-48.wav (1 s)

On the device a confirmed mechanical sound alone is still **not** a fault alert: it also needs vibration or
motor-current evidence (or, when neither sensor is fitted, it is reported only as an unverified WATCH).

Exported: trained 2026-11-03 on 20273 windows (ESC-50 + TTS speech + ringtones + procedural), held-out macro-F1 84.3%, MECH P 93% R 92%, 22-32-6 MLP
