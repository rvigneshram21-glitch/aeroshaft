# AeroShaft sound filtering & classification: MATLAB demonstration

A stand-alone, offline MATLAB demo of how the elevator monitor processes the KY-038 microphone.

**It does not touch the project:**
- It does not modify, flash or call the ESP32-S3 firmware, its FFT, the AI/ML models, the sensor configuration or the web dashboard.
- It only reads a **copy** of the deployed sound model (`model/sound_model.h`).

## Run it

```matlab
cd matlab_sound_demo
aeroshaft_sound_demo          % ~30 s; figures -> figures/, results -> results/
```

Requirements: MATLAB R2021a or newer with the **Signal Processing Toolbox** (`butter`, `filtfilt`, `fir1`, `stft`, `pwelch`, `hilbert`, `findpeaks`). The `light` figure theme is applied on R2025a and newer.

Choose the input at the top of `aeroshaft_sound_demo.m`:

| `cfg.source` | Input |
|---|---|
| `'scenario'` (default) | 66 s synthetic timeline with every sound type |
| `'mech_bearing'`, `'music'`, … | One library signal (names below) |
| `'file'` + `cfg.file` | Any audio file. It is resampled to 16 kHz and scaled to `cfg.fgCounts` ADC counts |
| `'mic'` | Records `cfg.micSeconds` from the default microphone |

Other options:
- `cfg.deviceEffects`: adds the KY-038/ESP32 imperfections: ADC noise, display-EMI bursts, glitches.
- `cfg.focus`: the time range used for the spectra and the envelope analysis.
- `cfg.play`: listens to the original and the filtered signal.

## Files

| File | Purpose |
|---|---|
| `aeroshaft_sound_demo.m` | Main script: filtering chain, analysis, 8 figures, printed explanation |
| `afe_process.m` | **Port of the firmware front end** (`src/sound_analyzer.cpp` / `tools/sound_dsp.py`): despike, DC removal, impact rejection, Hann FFT, Welch, background tracking, 22 features |
| `aeroshaft_sound_classifier.m` | Port of `src/sound_classifier.cpp`: activity gate, MLP, UNCERTAIN, 4-of-6 vote, hysteresis |
| `load_sound_model.m` | Reads the MLP weights from the C header |
| `ky038_capture.m` | KY-038 + 12-bit ADC model (bias, noise, EMI, glitches, clipping). The same model produced the training data |
| `make_test_signals.m` | Generates the test library and writes the WAVs |
| `model/sound_model.h` | Copy of the deployed model (22-32-6 MLP, trained 2026-11-03) |
| `test_signals/*.wav` | Test library, 16 kHz (regenerated on every run, seed 7) |
| `test_signals/heldout_speech_*.wav` | Real speech: Windows TTS sentences from the classifier's **held-out** test split |

**Port accuracy.** `afe_process.m` was checked against the Python mirror of the firmware (`tools/sound_dsp.py`). Both processed the same 20 s of ADC data, containing hum, a tone, claps, glitches and clipping. All 22 features agree to within **5 × 10⁻⁷**, and all 20 activity-gate decisions are identical.

## Two separate jobs

```
 microphone ─► A. NOISE FILTERING ───────────► cleaner signal / spectrum   (decides nothing)
             │   A1 [HW]  anti-alias low-pass
             │   A2 [FW]  glitch despike
             │   A3 [FW]  DC / < 62.5 Hz removal
             │   A4 [FW]  impact rejection
             │   A5 [OFF] spectral subtraction  ── shown only, NOT used for classification
             │   A6 [FW]  Hann window + Welch averaging
             │
             └─► B. CLASSIFICATION (uses A2-A4 + A6, exactly as on the ESP32)
                  22 features/s ─► MLP 22-32-6 ─► p < 0.55 → UNCERTAIN
                  ─► 4-of-6 vote ─► MECHANICAL CONFIRMED (enter 4/6, leave ≤ 1/6)
                  ─► on the device: alert only with vibration (MPU6050) or current (ACS712) evidence
```

`[FW]` = in the firmware, `[OFF]` = offline extra, `[HW]` = recommended hardware addition.

### A. Filtering stages: purpose and effect

| Stage | What it does | Why | Equation / rule |
|---|---|---|---|
| **A1 [HW] anti-alias low-pass** | Removes content above about 3.6 kHz *before* sampling | The ESP32 samples at 8 kHz with no analog filter, so 4–8 kHz sound (hiss, cymbals, claps) folds into 0–4 kHz as false energy (Figure 5d) | FIR, 160 taps, Kaiser β = 8, f_c = 3.6 kHz (demo at 16 kHz). On the board this would be an RC or op-amp filter |
| **A2 [FW] glitch removal** | A lone sample far from both neighbours, where the neighbours agree with each other, is replaced by their mean | ADC/EMI glitches are single samples; left in, they spread energy over the whole spectrum | Spike if \|x_m − x_{m−1}\| > T, \|x_m − x_{m+1}\| > T, \|x_{m−1} − x_{m+1}\| < T/2 and both differences have the same sign. T = max(40, 6·mean\|Δx\|) |
| **A3 [FW] DC / low-frequency removal** | Subtracts each frame's mean and ignores FFT bins 0–1 (< 62.5 Hz) | The KY-038 output sits on a 1.3 V bias that drifts. Frequencies below 62.5 Hz carry no machine information at this resolution | Demo equivalent: 4th-order Butterworth high-pass at 62.5 Hz, zero-phase (`filtfilt`). The 100 Hz drive hum is kept on purpose: it is part of the *normal* signature |
| **A4 [FW] impact rejection** | A 32 ms frame is dropped from all spectra if it has an onset, clips, or shows an energy-and-crest jump. The next frame (ring-down) is dropped too | Taps, claps, knocks and display EMI are short and loud. They must not look like a fault spectrum | Onset: 8 ms block energy E > 400, E > 8·E_bg and E > 4·E_prev. Jump: σ² > 8·E_bg and crest > 4. Clip: ≤ 8 or ≥ 4087 counts |
| **A5 [OFF] spectral subtraction** | Reduces the stationary background (fan, ADC noise) | Gives cleaner waveforms, spectrograms and audio for inspection | Noise PSD P_n = mean of the 20 % quietest STFT frames. G = √max(1 − α·P_n/P_y, β²), α = 2, β = 0.1 (−20 dB floor), 3-frame smoothing |
| **A6 [FW] Hann window + Welch average** | Window each frame; average the clean frames of each second | Hann: leakage sidelobes −31 dB instead of −13 dB, so a strong hum does not hide a weak fault tone. Welch: the variance of the spectral estimate drops by about the number of frames averaged (~31 per second) | w[n] = 0.5 − 0.5·cos(2πn/(N−1)), N = 256. P[k] = 2\|X[k]\|² / (N·Σw²). Δf = 8000/256 = **31.25 Hz** |

**Background tracking (firmware).** E_bg and the 1 s level background follow the signal down quickly (α = 0.2 / 0.3) and up slowly (α = 0.01 / 0.002). Quiet periods define the background, and a long sound is not learned as "background" within seconds.

### B. Classification: how the sound types are told apart

The MLP sees 22 features per second, all computed by A2–A4 + A6:
- activity above background
- 8 band-energy ratios (62 Hz – 4 kHz)
- centroid, 85 % roll-off, flatness
- tonality, harmonic ratio
- spectral flux, level / centroid / peak variation
- onset rate, onset-interval irregularity, crest factor, share of clean frames

| Class | Typical evidence (Figure 7) |
|---|---|
| **MECHANICAL** | Steady or rotation-locked for many seconds; energy in 1–4 kHz resonances; regular onset intervals (bearing, rattle) or modulated tones (gear, squeal) |
| **MUSIC** | Strong harmonic series that changes every beat: high harmonic ratio, high spectral flux, moving dominant frequency |
| **SPEECH** | Syllable rhythm (3–6 Hz level changes), pitch 100–250 Hz with formants, large level variation, pauses |
| **ENVIRONMENT** | Noise-like: high flatness, low tonality, slow swells |
| **IMPACT** | Claps, knocks, taps: irregular onsets, high crest factor; most frames rejected by A4 |
| **UNCERTAIN** | Top probability < 0.55. Never treated as a fault |

**Frequency ranges highlighted in Figure 3.** These are the ranges of the classifier's *training generators* (`tools/build_sound_dataset.py`), not universal limits:

| Sound | Range |
|---|---|
| healthy drive hum | 90–420 Hz |
| gear mesh / rubbing | 300–1200 Hz |
| squeal / friction | 900–3500 Hz, tonal |
| grinding / rub | 1.2–3.95 kHz, broadband |
| bearing-defect resonance | 1.8–3.8 kHz |

Real machines differ with speed, size and mounting.

**Envelope analysis (Figure 8, offline only).** This is a classic bearing-diagnosis technique and is not in the firmware:
1. Band-pass 2–3.9 kHz around the resonance.
2. Take the Hilbert envelope |x + jH{x}|.
3. FFT the envelope.

The impact repetition rate appears as a line with harmonics. The firmware's 31.25 Hz bins cannot resolve this rate directly; the classifier sees the same fault as regular onsets and 1–4 kHz energy.

## Results (`aeroshaft_sound_demo`, default settings, MATLAB R2026a)

**Test library**, each signal after a 6 s quiet lead-in. "Stable class" is the majority after the vote.

| Signal | Truth | Stable class | MECH confirmed |
|---|---|---|---|
| normal_elevator | NORMAL | NORMAL (100 %) | 0 s |
| music | MUSIC | MUSIC (100 %) | 0 s |
| speech (held-out TTS) | SPEECH | SPEECH (50 %; pauses read as quiet/normal) | 0 s |
| environment | ENVIRONMENT | ENVIRONMENT (100 %) | 0 s |
| clapping | IMPACT | IMPACT (50 %) | 0 s |
| mech_bearing | MECHANICAL | MECHANICAL (100 %) | 7 s |
| mech_grinding | MECHANICAL | MECHANICAL (100 %) | 9 s |
| mech_rattle | MECHANICAL | MECHANICAL (100 %) | 9 s |
| mech_gear | MECHANICAL | MECHANICAL (100 %) | 8 s |
| mech_squeal | MECHANICAL | MECHANICAL (100 %) | 8 s |

**No music, speech, environment or clapping window confirmed MECHANICAL. All five mechanical sounds were confirmed.**

**Mixed scenario (66 s):**
- Every segment's majority class matches the truth, except the clapping segment, which is UNCERTAIN/IMPACT. Both of those are ignored by the alert logic.
- The developing bearing fault is confirmed at 52–53 s, and the confirmation is held about 4 s after it stops (hysteresis).
- Envelope analysis of 52–62 s finds **118.0 Hz**, the generator's defect rate.
- Figure 3 shows the 94 Hz hum and the 3.06 kHz bearing resonance as the dominant components.

## Observations and limits (read before quoting numbers)

1. **The mechanical test sounds are synthetic** (physics-motivated generators, the same family as the training data). So are the music, environment and clapping. They show how the algorithm works; they are not a field accuracy. The held-out evaluation of the deployed model on real/held-out sources is in `reports/sound_model_evaluation.md` (macro-F1 84.3 %, MECH precision 93 %, recall 92 %).
2. **A loud impulsive fault that starts abruptly can be gated out by A4.** In a first version of the scenario, the bearing fault switched on at full level at 48 s:
   - Its impacts exceed 8× the background energy with a crest factor above 4, so A4 rejected almost every frame (windows 52–54 had 0 clean frames).
   - The background only adapts on clean frames, so the rejection persisted and the segment was classified NORMAL.
   - With a fault that grows over 8 s, as real wear does, detection works.

   This is behaviour of the firmware's impact rejection, reproduced exactly by the port. It is reported here, not changed.
3. **The despiker also flattens occasional genuine sample peaks in loud broadband sound.** In the scenario it changed 981 samples (0.19 %), while the capture model injected only about 33 glitches. The effect on the spectrum is negligible, but the count is not a glitch count.
4. **Speech and clapping score about 50 %** because pauses between words or claps close the activity gate (quiet → NORMAL), and the 4-of-6 vote needs time. The classifier's important property here is that they never reach MECHANICAL.
5. **Not ported:** the firmware also opens the activity gate when its older per-context spectral-anomaly rule fires. A confirmed mechanical sound becomes an alert only with vibration or motor-current evidence. Both need the rest of the system.
6. **ESC-50** environment recordings were used to train the model (CC BY-NC) but are not shipped here. The environment signal in this demo is synthetic.
