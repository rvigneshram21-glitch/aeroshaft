# AeroShaft predictive maintenance (firmware v3.3)

Everything below runs on the ESP32-S3. No cloud AI is involved.

## 1. How a prediction is made

```
 KY-038 ──ADC DMA 8 kHz──► FFT (256 pt, Hann, Welch) ─┐
 MPU6050 ─I2C 50 Hz──────► RMS, peak, crest factor ───┤
 ACS712-20A ─ADC DMA─────► true-RMS current, ripple ──┤   per operating context:
 DS18B20 ─1-Wire 1 Hz────► motor temperature, slope ──┼─► learned baselines ─► 16 relative features ─► MLP 16-24-8 ─┐
 DHT22 / BMP280 ─────────► ambient, humidity, pressure┘   (z-scores, deltas,      (every second)                │
                                                          physics residuals)                                  ▼
 CM-SSD sensor trust ───────────────────────────────────────────────────────────────► 5-of-8 vote + 2-sensor-type evidence
 Time-to-limit forecasts (5 min trend) ─────────────────────────────────────────────► + trust ─► alert (Normal/Warning/Critical)
 LifeTrace run fingerprints (wear trend) ───────────────────────────────────────────►            ─► fault history (flash) ─► web
```

| Sensor | What is analysed |
|---|---|
| KY-038 | FFT band energies (60-250 Hz … 2-4 kHz) vs learned normal, dominant tone and tonality, spectral flatness, impact rate. Taps are rejected |
| MPU6050 | Vibration RMS, peak acceleration, crest factor (peak/RMS), vibration above what the motor load explains |
| ACS712-20A | True-RMS current, load vs rating, z-score vs normal, ripple, overcurrent |
| DS18B20 | Motor temperature, its slope, rise over ambient, heat not explained by the I²R model |
| DHT22 / BMP280 | Ambient temperature and humidity, enclosure temperature, pressure and its rate of change. Used for sensor voting and the thermal reference, not as a fault feature (pressure does not change with motor faults) |

**Fault classes:**
- normal
- imbalance / misalignment
- bearing wear / grinding
- friction / brake drag
- electrical overload
- overheating / cooling
- loose part / rattle
- external noise

On top of these:
- **Sensor faults** come from the CM-SSD self-check.
- **Unclassified anomaly:** a pattern far from healthy that matches no trained class.
- **Predicted limit crossings** come from the forecasts.
- **Gradual degradation** comes from LifeTrace.

**Severity on the dashboard:**
- **Normal** (INFO)
- **Warning · early** (WATCH: unconfirmed, single sensor type, or a limit predicted more than 5 min away)
- **Warning**
- **Critical** (confirmed, with an absolute limit exceeded)

## 2. Keeping motor tests apart from real faults

The firmware keeps an **operating context**: `IDLE`, or `MOTOR TEST` in four speed bands (1-25, 26-50, 51-75, 76-100 %).

- **Separate baselines.** Vibration, sound and current have their own learned normal for every context. A healthy motor at 60 % therefore reads as normal.
- **Absolute limits during a test.** Vibration limits apply only to vibration *above* the healthy level at that speed. Sound-index limits are ignored while the motor excites the rig.
- **Settling.** For 8 s after any start, stop or speed change, nothing is learned, and only sensor faults and critical safety limits can raise alerts.
- **Tagging.** Anything raised during a test is tagged `[TEST]` / 🧪 and stored with `"test":true`. The dashboard history can filter real faults from test events.
- **Still detected.** Deviations from the healthy *test* signature are still reported as test findings, e.g. friction added while the motor runs. That is how the rig demonstrates predictive maintenance.

Verified on the bench:
- Motor at 60 % switched the context to `MOTOR TEST 51-75%`, which settled and then learned the test baseline.
- A sound anomaly injected during the test produced `[TEST] EXTERNAL NOISE`.
- Turning the motor off restored the IDLE baselines.

## 3. Predictive part: time-to-limit forecasts

Every second, each of these is fitted with a least-squares line over the last 5 minutes:
- motor temperature
- motor current
- vibration
- air temperature

When the trend is rising and fits well (R² ≥ 0.5), the firmware extrapolates to the warning limit and reports an ETA. A **PREDICTED … LIMIT** alert is raised when the limit is expected within 30 min (Warning if within 5 min). It includes:
- the trend
- the time to the limit
- the fit quality

LifeTrace adds the slow, run-to-run wear trend once the current sensor is fitted. This is trend extrapolation, **not** remaining-useful-life: true RUL needs run-to-failure history.

## 4. Data, training and validation

### Public datasets considered
| Dataset | Content | Why not used directly |
|---|---|---|
| CWRU Bearing Data Center | accelerometer, 12/48 kHz, seeded bearing faults | vibration only, no sound/current/temperature, much higher sample rate than the 50 Hz MPU6050 path |
| MAFAULDA (Machinery Fault Database) | accelerometers + microphone, imbalance/misalignment/bearing faults on a rotor rig | 50 kHz raw signals from different sensors; our features are relative to *this* device's learned baselines |
| NASA IMS / FEMTO-PRONOSTIA bearings | run-to-failure vibration | vibration only, different hardware |

None of them contains this sensor combination (KY-038 + MPU6050 + ACS712 + DS18B20) or this device's relative features. They are good candidates for a future vibration-only sub-model. The model here is therefore built from:

1. **Physics-informed synthetic data** for all 8 classes (`tools/train_model.py`):
   - 1500 samples per class;
   - faults at 35-100 % severity;
   - normal samples that include single-sensor glitches (so one sensor alone cannot trigger a fault);
   - random sensor dropout.
2. **Real recordings** from this board (`data/*.csv`, recorded with `tools/collect_data.py`):
   - 7 NORMAL/EXTERNAL-NOISE sessions;
   - idle operation, display interference, taps on the microphone;
   - sounds injected into the live microphone.

### Validation (`tools/evaluate_models.py` → `reports/model_evaluation.md`, `reports/metrics.json`)
- **Pre-processing:** standardised with training-set statistics only, using the same clipping as the firmware.
- **Unseen synthetic test:** a different random seed.
- **Stress test:** early faults (20-50 % severity) plus 15 % extra measurement noise.
- **Real held-out sessions:** whole recordings never seen in training (a group split, so consecutive seconds of one recording never land in both train and test).
- **False alarms:** real sessions are replayed through the device's 5-of-8 vote.

Results (2026-11-03):

| Model | Fits ESP32 | Macro-F1 unseen | Macro-F1 stress |
|---|---|---|---|
| Logistic regression | yes | 97.9 % | 82.3 % |
| Gaussian NB | yes | 89.6 % | 71.4 % |
| Decision tree | yes | 95.5 % | 75.7 % |
| Random forest | yes (large) | 97.6 % | 81.4 % |
| k-NN / RBF-SVM | no | 98.0 / 98.5 % | 85.4 / 84.9 % |
| **MLP 16-24-8 (deployed)** | **yes, 2.4 KB, 0.27 ms** | **98.6 %** | **84.8 %** |

**Real held-out sessions:**
- 101/101 normal seconds were classified NORMAL, and **0 false fault alerts** occurred after voting (taps included).
- The held-out "rattle sound only" session was predicted NORMAL. Its impact rate overlaps with the display interference seen in normal recordings.

int8 quantisation would change accuracy by only 0.02 %, but float32 is kept because the ESP32-S3 has an FPU.

### Limits (important)
- **The six fault classes have no real recordings yet.** Their scores are on synthetic data and show that the signatures are separable, **not** that real faults will be recognised.
- **Early-stage faults are the weak spot:** in the stress test most misses are faults called NORMAL.
- **Missing sensors on this bench:** the current sensor and BMP280 were not connected, and the MPU6050 dropped off the I²C bus once.

## 5. Retraining with new data

1. Wire all sensors. For the current sensor, run `czero` with the motor off.
2. Record healthy data in every operating context. Let each context learn for 60 s first:
   ```
   python tools/collect_data.py --port COM8 --label 0 --seconds 600 --out data/normal_idle.csv
   python tools/collect_data.py --port COM8 --label 0 --motor 40 --seconds 300 --out data/normal_m40.csv
   python tools/collect_data.py --port COM8 --label 0 --motor 80 --seconds 300 --out data/normal_m80.csv
   ```
3. Create faults safely on the test rig while the motor runs, and record each for ≥ 3 min, in 2-3 separate sessions:
   - label 1: small off-centre weight
   - label 2: grit or a dry bearing
   - label 3: felt pad pressing on the shaft
   - label 4: heavy load
   - label 5: blocked vents or a hair dryer on the housing
   - label 6: a loosened cover screw
   - label 7: music played near the rig
4. Evaluate, compare and export: `python tools/evaluate_models.py`. Read `reports/model_evaluation.md`, especially the real held-out section.
5. Deploy: `pio run -t upload`. Then check the model string with `status` / `ai`, or under **AI & Alerts → Model** on the dashboard.

Requirements: Python with `numpy`, `scikit-learn`, `pyserial` (the PlatformIO Python already has pyserial).

## 6. Dashboard

Join Wi-Fi **KONE-AeroShaft-AP** (password `12345678`) and open **http://192.168.4.1/#tab=maint**. The page is served by the ESP32 itself, so it works only on that network.

The **Maintenance** tab has five sections:

1. **Live sensor monitoring:** every parameter with measured value, expected range and state.
2. **Predictive maintenance:**
   - AI monitoring status (ACTIVE, LEARNING, SETTLING or TEST MODE);
   - operating condition;
   - diagnosis and confidence;
   - LifeTrace;
   - the time-to-limit forecast table.
3. **Active alerts:** every open alert with severity colour, AI confidence, the responsible readings highlighted, cause, action and detection time.
4. **Fault history:** stored on the ESP32's flash, so it survives reboots. Filter by real, motor-test or maintenance; CSV export.
5. **Maintenance recommendations:**
   - prioritised list: Immediate, High, Medium, Sensor, Plan;
   - **log maintenance performed** (note, technician, linked alert), saved to the history.

Notifications update automatically without a page refresh:
- pop-up toasts on every tab;
- the alert count in the browser title;
- a beep for Warning/Critical;
- the assistant announcing new alerts.

The browser sends its clock once, so stored events get real date/time; before that they show boot number + uptime.

**Endpoints:**

| Endpoint | Purpose |
|---|---|
| `/api` | live data, now including `op_ctx_name`, `test_mode`, `ctx_settling`, `forecasts[]`, `time_synced`, `history_records` |
| `/alerts` | active alerts and recent alert records |
| `/history?n=&filter=all\|real\|test\|maint` | stored history (JSON) |
| `/history.csv` | stored history as CSV |
| `/maint?note=&by=&alert=` | log a maintenance action |
| `/time?epoch=` | set the device clock (the dashboard does this automatically) |

**Console** (USB/BLE):

| Command | Does |
|---|---|
| `forecast` | show the time-to-limit forecasts |
| `history [clear]` | show or clear the stored history |
| `maint <note>` | log a maintenance action |
| `time <epoch>` | set the clock |
