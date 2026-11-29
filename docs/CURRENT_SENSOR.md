# ACS712-20A current sensing (firmware v3.3, revised 2026-11-04)

## 1. What was wrong

### On the bench
Nothing reaches GPIO1. Measured on the ESP32-S3 (COM8, 2026-11-04):

| Condition | GPIO1 reading | Pin probe |
|---|---|---|
| Motor off | 216–228 mV, sd 4–7 mV. The same as earlier runs with no sensor connected. | Internal pull-up drives the pin to 3174 mV: source impedance is infinite, so the pin is **open** |
| Motor on (L298N) | 750–830 mV, **sd 300–360 mV** | Source ≈ 630 kΩ: an open pin picking up motor interference |

The ACS712 output, the 10k/20k divider and the 100k pull-down are not connected to GPIO1. The ADC is working: the same DMA stream reads the KY-038 on GPIO2 correctly.

Check the wiring in this order:
1. ACS712 **VCC to 5 V** (not 3.3 V).
2. ACS712 **GND to ESP32 GND**.
3. **OUT through 10k to GPIO1**, with 20k from GPIO1 to GND.

### In the code
These defects would have given wrong readings even with correct wiring:

| # | Defect | Effect |
|---|---|---|
| 1 | Gain fixed at 100 mV/A × 0.667, but the README divider (10k / 20k ‖ 100k) is **0.625** | Every current read **6.3 % low** |
| 2 | ACS712 output is ratiometric (zero = VCC/2, sensitivity ∝ VCC), but the code assumed exactly 5.00 V. A USB rail is often 4.7–4.9 V | A further **3–6 % gain error** |
| 3 | No plausibility check once fitted: an unplugged or unpowered sensor reads 0.2 V, i.e. (220 − 1563) / 66.7 ≈ **−20 A** | False MOTOR OVERCURRENT / CRITICAL alert, wrong AI inputs |
| 4 | Zero calibration did not know whether the motor was running. A boot zero up to 120 mV (≈ 1.8 A) away from the stored zero was accepted | Running current could be calibrated away (`czero` during a run) |
| 5 | "Running" threshold 0.25 A, but a small 6 V motor draws ~0.14 A unloaded | Motor never seen as running: no LifeTrace runs, `running` AI feature 0 |
| 6 | Zero window 1100–2300 mV fixed, and no diagnosis given | Wiring the sensor without a divider (2.5 V), or powering it from 3.3 V, showed only "NOT FITTED" |
| 7 | "Peak" was the largest 250 ms RMS window | Starting (inrush) current was diluted and not recorded |

## 2. How it works now (`src/current_monitor.cpp`)

**Signal chain:** I → ACS712 → divider k → GPIO1 → ADC1 12 dB DMA 8 kHz → eFuse curve-fitting calibration → mV.

**Ratiometric gain.** The ACS712 output is

  V_OUT = VCC/2 + I · S₅ · VCC/5 V, where S₅ = 100 mV/A.

At the pin, both terms are multiplied by k:
- V_zero = k · VCC/2
- S_pin = k · S₅ · VCC/5 V

Eliminating k · VCC gives:

  **S_pin = S₅ · 2 · V_zero / 5 V**

The gain therefore comes from the measured zero. Divider tolerance, the actual supply voltage and the ADC gain error all cancel. k is only used to check that VCC = 2 · V_zero / k lies in the 4.5–5.5 V specification.

*Example* (self-test, VCC 4.85 V): V_zero = 0.625 × 2.425 V = 1515.6 mV, so S_pin = 100 × 2 × 1.5156 / 5 = 60.6 mV/A. The old fixed gain was 66.7 mV/A, 10 % too high.

**Per 250 ms window (2000 samples):**
- I_dc = (V̄ − V_zero) / S_pin
- I_ac = σ_V / S_pin
- I_rms = √(I_dc² + I_ac² − I_noise²), where I_noise is the per-sample noise measured during zero calibration.

**Zero calibration** is accepted only when all of these hold:
- the L298N bridge has been off for 2 s
- 8 windows (2 s) are quiet: sd < 150 mV
- the window means agree within 10 mV
- the implied VCC is 4.5–5.5 V

The zero is recalibrated after every boot and on `czero`. It is never taken while the motor runs.

**Plausibility:** a window implying |I| > 20 A, or a railed ADC, is reported as OUT OF RANGE with trust 0, so it is not counted as a current. After 2 s the state becomes **signal lost**: the sensor is not fitted, and recalibration and probing restart.

**Starting and running current:**
- **20 ms block means** catch the inrush.
- **Starting current** = the largest block in the first 1.5 s after the L298N enables, or for the whole soft-start ramp if that is longer.
- **Running current** = the RMS average once the ramp has finished plus 1 s.
- **Ratio** = starting current / running current.

**Running state:** on above 0.10 A and off below 0.06 A, using the 2 s average. A 2000-sample mean resolves a few mA, so these thresholds are far above the noise. "MOTOR ON, NO CURRENT" (trust 40) is reported when the drive has finished its ramp but the sensor reads < 0.03 A for 3 s.

**Wiring diagnosis** while the sensor is not fitted is shown on the TFT, dashboard, `/api` and console:

| Pin level | Diagnosis |
|---|---|
| < 0.4 V | Pin probe: switches the internal pull-up (~45 kΩ) on for one window. R_src = R_pu · (V₁ − V₀) / (3.3 V − V₁). Above 300 kΩ the pin is open; 50–300 kΩ means only the pull-down is fitted; below 50 kΩ means the divider is fitted but the ACS712 has no supply |
| about 2.5 V with the divider configured | OUT wired without the divider: use `cwire direct` |
| about 1.0 V | ACS712 powered from 3.3 V |
| ADC full scale | OUT wired without the divider, or shorted to 3V3 |
| sd > 150 mV | floating input or broken GND |

## 3. Verification (ESP32-S3, 2026-11-04)

GPIO1 has no signal on the bench, so the chain was verified with `ctest`. This replaces the GPIO1 samples with a synthetic ACS712 signal:
- ACS712 on 4.85 V
- divider 0.625
- 6 mV noise
- a 6 V DC-motor model (R 4 Ω, L 1 mH, k 0.005 V·s/rad) driven by the **real** L298N duty, with 6 % commutator ripple

| Check | Truth | Measured |
|---|---|---|
| Zero / VCC / gain | 1515.6 mV / 4.85 V / 60.6 mV/A | 1514.3 mV / 4.85 V / 60.6 mV/A |
| Idle, motor off | 0 A | 0.000–0.007 A |
| Running at 100 %, unloaded | 0.142 A | 0.148 A |
| Running at 55 % duty | 0.131 A | 0.142 A |
| Starting current (20 ms) | 0.355–0.365 A | 0.36–0.39 A |
| Binding load (test 2, after 115 s) | 0.924 A | 0.942 A |
| Unplugged during a run (test 3) | – | OUT OF RANGE, then signal lost after 2 s; **no alert** (old code: about −24 A) |
| No divider (test 4) | 2.425 V zero | diagnosis "cwire direct"; after `cwire direct`: 2424 mV, 97.0 mV/A |
| ACS712 on 3.3 V (test 5) | 1.03 V zero | diagnosis "ACS712 on 3.3 V" |

The +0.006 to +0.011 A offset, and the +0.02–0.03 A on the starting peak, come from two sources:
- the test generator's linear inverse of the ADC curve
- the maximum over noisy 20 ms blocks

**Integration (test 2, binding load).** Run 1 learned a 0.06–0.24 A running baseline. As the load rose:
- the current z-score went high
- the cross-check went SINGLE CHANNEL → CORROBORATED ANOMALY
- the novelty detector raised `[TEST] UNCLASSIFIED ANOMALY` ("Motor current 0.34 A, ABNORMAL")
- health went to WARNING

In run 2 the baseline was not ready, and nothing was flagged. During the 60 s warm-up, the AI raised several unconfirmed RATTLE diagnoses from the real motor's vibration. Those paused baseline learning.

During `ctest`, baselines, the physics models and the current forecast are snapshotted and restored afterwards. LifeTrace and the stored zero are not updated, and alerts are tagged [TEST].

## 4. Hardware notes and limits

- **100 nF from GPIO1 to GND.** The divider's Thevenin resistance is 6.25 kΩ, which gives f_c = 1 / (2π · 6.25 kΩ · 100 nF) ≈ 255 Hz. This:
  - removes 24 kHz PWM ripple before sampling (the ADC per-channel rate is 8 kHz, so PWM ripple would alias)
  - gives the multiplexed ADC a low-impedance source
  - still passes 20 ms starting transients (τ = 0.6 ms)
- **Sensor in series with a motor lead**, not in the supply line. In the supply line the current is chopped at 24 kHz, and the sampled mean depends on the PWM phase.
- **Separate motor supply.** With the motor running, the KY-038 bias moved from 1320 to 340–580 counts. The same disturbance on the ACS712's 5 V would shift its zero: 50 mV of VCC sag = −0.5 A of apparent current.
- **`CUR_RATED_A` = 2.0 A is a placeholder.** Set it to the motor's nameplate current. With 2.0 A the absolute WATCH limit is 1.8 A, so only the learned baseline reacts to overloads smaller than a stall.
- The AI model (`ai_model.h`) and its features are unchanged. The current features are now correct values: load = I_avg / rated, ripple, running.
- A real ACS712 + motor measurement is still needed. The self-test checks the firmware, not the sensor.
