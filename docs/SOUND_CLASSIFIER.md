# KY-038 sound classifier (firmware v3.3)

**Goal.** Playing music, talking, clapping, tapping the microphone or other environmental noise must not raise elevator fault alerts. Only a validated abnormal *mechanical* sound may feed predictive maintenance.

## 1. Why v3.2 gave false alerts

The v3.2 sound chain only asked one question: "does the spectrum differ from the learned normal spectrum?" Any loud non-machine sound answered "yes". Music produced false alerts in four places:

| Path in v3.2 | Effect of music near the mic |
|---|---|
| `snd.anomalous` → health index | health dropped to WATCH |
| sound-only BEARING/GRINDING "?" rule | WATCH alert `BEARING WEAR / GRINDING ?` |
| AI class `EXTERNAL NOISE` | INFO alert |
| baseline learning | music could be learned as "normal machine sound" |

Tap rejection (8 ms onsets, crest, clipping) already removed single taps. Continuous sounds such as music and speech passed through it.

## 2. What v3.3 does

The existing FFT pipeline is unchanged: DMA 8 kHz, 256-point frames, despiking, impact rejection, Hann FFT, Welch spectrum, per-context baselines and 3-of-5 persistence. A classifier stage runs on top of it.

```
KY-038 → frames → impact rejection → FFT ─┬─ existing band/baseline analysis (unchanged)
                                          └─ 22 classifier features per second
                                                │
          activity gate: > 4 dB above the adaptive background, ≥ 2 onsets, or old rule flagged
                                                │
                              MLP 22-32-6 (on the ESP32, ~0.29 ms)
                                                │
                         p < 0.55 → UNCERTAIN (never a fault)
                                                │
               stable category = must win 4 of the last 6 seconds with p ≥ 0.60
                                                │
      MECHANICAL CONFIRMED: enter at 4/6, leave at ≤ 1/6 (hysteresis)
                                                │
       fault alert only with vibration (MPU6050) or motor-current (ACS712) evidence,
       60 s cooldown after an alert clears. Never CRITICAL from the microphone alone.
```

### Classes
| id | Class | Treated as |
|---|---|---|
| 0 | NORMAL ELEVATOR | normal (drive hum, fan, door operator, quiet) |
| 1 | MECHANICAL | possible fault: bearing defect, grinding, squeal/friction, gear damage, rubbing, loose-part rattle |
| 2 | MUSIC | ignored |
| 3 | SPEECH | ignored |
| 4 | ENVIRONMENT | ignored (rain, traffic, appliances, tools, animals …) |
| 5 | IMPACT | ignored (clapping, knocking, footsteps, taps on the mic) |
| – | UNCERTAIN | ignored, shown with its confidence |

### Features (one 1-second window, `src/sound_analyzer.cpp` = `tools/sound_dsp.py`)
- **Activity:** level above the adaptive background (fast down, slow up).
- **Spectral energy distribution:** 8 bands relative to the total (62–125 Hz … 3–4 kHz).
- **Spectral shape:** centroid, 85 % roll-off and flatness.
- **Dominant frequency and harmonics:** tonality (peak over median) and harmonic ratio (energy at multiples of the dominant frequency).
- **Change over time:**
  - spectral flux
  - level standard deviation
  - centroid and dominant-frequency movement
- **Impacts:**
  - onset rate
  - onset-interval regularity (a rattling part is periodic, clapping is not)
  - crest factor
  - share of clean frames

The features use only frames that survived impact rejection, so the existing noise filtering also protects the classifier.

### What else changed in the firmware
- These now require `MECHANICAL CONFIRMED`:
  - sound-based health WATCH
  - the sound threshold alert (`AK_TH_SOUND`)
  - the sound inputs of the main fault AI. Other sounds give it neutral inputs, so music cannot push it towards bearing wear.
- `EXTERNAL NOISE` from the main AI no longer raises an alert.
- A new alert `ABNORMAL MECHANICAL SOUND` (`AK_ACOUSTIC`):
  - **WARNING** when the confirmed mechanical sound is corroborated by vibration or motor current
  - **WATCH "(UNVERIFIED)"** only when neither of those sensors is fitted and confidence is at least 80 %
  - a 60 s cooldown after it clears
- Baselines and LifeTrace learn only while the sound is quiet or NORMAL ELEVATOR, so music is never learned as normal.

## 3. Dataset

`tools/build_sound_dataset.py` → `data/sound/sound_features.csv` (20 273 windows).

| Source | Classes | Real/synthetic | Held-out test split |
|---|---|---|---|
| ESC-50 (K. J. Piczak, **CC BY-NC 3.0**, via Hugging Face `ashraq/esc50`) | environment, impact (clapping, knocking, footsteps, typing …), human non-speech | real recordings | official fold 5 |
| Windows speech synthesis (`tools/make_tts_speech.ps1`, 60 sentences × 2 voices) | speech | synthesized speech | sentences 48–59 |
| Windows ringtones/alarms (`C:\Windows\Media`) | music | real recorded music | Alarm09/10, Ring09/10 |
| Procedural generators | music, normal elevator, 6 mechanical faults, mic taps | **synthetic** | every 5th scenario |

Every sample passes through a model of the KY-038 + ESP32 capture before the features are computed, so the training data looks like what the board measures. The model covers:
- 8 kHz sampling with aliasing
- ADC bias and noise
- TFT EMI bursts
- glitches and clipping
- a randomized loudness from 5 to 250 ADC counts

The features themselves come from a Python copy of the exact firmware feature code.

ESC-50 is licensed for **non-commercial** use only. A commercial product needs its own recordings.

## 4. Evaluation (`reports/sound_model_evaluation.md`, `reports/sound_metrics.json`)

Held-out test windows (sources never seen in training):

| Model | Fits ESP32 | Accuracy | Macro F1 | MECH precision | MECH recall | Non-mech recordings that confirm MECH |
|---|---|---|---|---|---|---|
| Logistic regression | yes | 74.1 % | 74.1 % | 80.7 % | 77.8 % | 3 / 552 |
| Decision tree (d=10) | yes | 77.1 % | 76.7 % | 89.8 % | 82.0 % | 2 / 552 |
| Random forest 40×d10 | no | 84.5 % | 83.7 % | 93.0 % | 92.5 % | 0 / 552 |
| k-NN (k=9) | no | 84.6 % | 82.6 % | 88.5 % | 92.6 % | 2 / 552 |
| **MLP 22-32-6 (deployed)** | **yes, 3.7 KB** | **85.3 %** | **84.3 %** | **92.8 %** | **92.0 %** | **1 / 552** |

Per-class F1 of the deployed model:

| Class | F1 |
|---|---|
| Normal | 97.0 % |
| Mechanical | 92.4 % |
| Music | 92.4 % |
| Speech | 88.0 % |
| Environment | 79.5 % |
| Impact | 56.2 % |

Impact is often confused with environment. Both are ignored, so this costs nothing for alerts.

Single windows wrongly predicted MECHANICAL, by source:

| Source | Wrong MECHANICAL |
|---|---|
| Music | 0–0.8 % |
| Speech | 0 % |
| Taps | 0 % |
| Normal elevator | 0 % |
| ESC-50 environment | 4.1 % |

After the 4-of-6 vote the firmware logic was replayed on the 552 held-out non-mechanical recordings (3150 s). One recording, an ESC-50 fireworks clip, reached "confirmed" for 1 second. On the device that would still need vibration or current evidence before any alert. 110 of the 124 mechanical test recordings were confirmed.

## 5. On-device test (ESP32-S3, COM8, 2026-11-03)

The `sndtest` console command, and the dashboard self-test buttons, add synthetic sounds to the live microphone signal:

| Test | Classified as | Mechanical confirmed | Fault alert |
|---|---|---|---|
| 6 music | UNCERTAIN (raw music/environment, ~55 %) | no | none |
| 7 speech (synthetic syllables) | UNCERTAIN → IMPACT 82–87 % | no | none |
| 8 clapping | IMPACT 89 %, then the bench background between claps | no | none |
| 9 environment | UNCERTAIN / IMPACT | no | none |
| 10 bearing defect | MECHANICAL 96–99 %, 6/6 votes | yes | none: vibration was quiet, so health shows WATCH and no fault alert is raised |
| 2 grinding (stationary HF hiss) | ENVIRONMENT | no | none (missed, see limits) |
| 3 squeal (pure 2.2 kHz sine) | ENVIRONMENT | no | none (missed, see limits) |

Other measurements:
- Inference takes 0.29 ms per second.
- The `/api` JSON is valid, with 190 keys including the new `sound_*` fields.
- Bench idle without injection shows as SPEECH or UNCERTAIN. The old spectral rule flagged 92 s of that run, and 68 s of those were suppressed as non-mechanical.

## 6. Limits (read before relying on it)

- **Mechanical training sounds are synthetic.** The fault generators are physics-based, but no real elevator fault has been recorded yet. Record real faults when you can and retrain (section 7).
- **Steady pure tones and steady hiss are treated as environment.** Alarm beeps and ventilation sound like this. A squeal or grinding that has no rotation-related modulation is therefore **not** detected by sound. Vibration and current still detect it.
- **The microphone could not be tested with real music played from this PC.** The PC speaker did not reach the KY-038 at a usable level. Test by playing songs and speaking near the mic: watch the Acoustics tab or type `soundai`.
- The KY-038 has an analog gain pot. Set it as described in the README (bias 1500–2500 ADC). Heavy clipping reduces classification quality.

## 7. Retraining

```
# 1. Speech data (once): 120 WAVs to %USERPROFILE%\aeroshaft_datasets\tts
powershell -ExecutionPolicy Bypass -File tools\make_tts_speech.ps1
# 2. ESC-50 parquet files to %USERPROFILE%\aeroshaft_datasets\esc50_hf (Hugging Face ashraq/esc50)
# 3. Build features (about 13 min; --quick = 25 %)
python -I tools\build_sound_dataset.py
# 4. Train, compare models, write reports\sound_model_evaluation.md and src\sound_model.h
python -I tools\train_sound_model.py
# 5. Flash
pio run -t upload
```

To add **real recordings**, put 8 kHz+ WAVs in a folder per class and add them as a source in `build_sound_dataset.py`. Use the same pattern as the ringtones, and hold some files out for the test split.

Keep `tools/sound_dsp.py` and `src/sound_analyzer.cpp` identical. If you change one, change the other.

## 8. Interfaces

- **Dashboard → Acoustics tab:**
  - **Sound classification:** category, confidence, mechanical status with votes, dominant frequency, intensity above background, and probabilities for all 6 classes.
  - **False-positive statistics:** seconds and episodes per category, how often the old rule would have flagged, how many of those were suppressed, and confirmed mechanical seconds (corroborated / not corroborated).
  - Self-test buttons for music, speech, clapping, environment and bearing defect.
- **TFT page 10:** category and confidence.
- **Console:**
  - `soundai`: category, probabilities, statistics
  - `sndtest 0-10`
- **API (`/api`):**
  - `sound_cat`, `sound_cat_id`, `sound_cat_conf`
  - `sound_raw_cat`, `sound_cat_probs`
  - `sound_active`, `sound_act_db`, `sound_bg_db`
  - `sound_mech_confirmed`, `sound_mech_votes`
  - `sound_stats`, `sound_model`, `sound_infer_us`
- **Assistant:**
  - "is the sound normal", "run sound test music", "run sound test speech", "run sound test bearing"
  - "why did tapping the mic not trigger an alarm"
