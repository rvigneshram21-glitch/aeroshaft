# AeroShaft: Elevator Predictive-Maintenance Monitor

![ESP32-S3](https://img.shields.io/badge/ESP32--S3-E7352C?style=flat-square&logo=espressif&logoColor=white)
![PlatformIO](https://img.shields.io/badge/PlatformIO-F5822A?style=flat-square&logo=platformio&logoColor=white)
![C++](https://img.shields.io/badge/C++-00599C?style=flat-square&logo=cplusplus&logoColor=white)
![Python](https://img.shields.io/badge/Python-3776AB?style=flat-square&logo=python&logoColor=white)
![scikit-learn](https://img.shields.io/badge/scikit--learn-F7931E?style=flat-square&logo=scikitlearn&logoColor=white)
![MATLAB](https://img.shields.io/badge/MATLAB-0076A8?style=flat-square)
![Firmware](https://img.shields.io/badge/firmware-v3.3-2E7D32?style=flat-square)
![License: MIT](https://img.shields.io/badge/license-MIT-blue?style=flat-square)

An ESP32-S3 condition-monitoring node that listens to, feels and measures an elevator drive, and warns about wear and faults **before** they cause a breakdown. All signal processing and machine-learning inference run on the microcontroller itself, so it works with no cloud and no internet.

It is an **independent monitoring and advisory device**: it never drives brakes, door locks, motor drives or safety circuits (the relay on GPIO4 stays locked LOW).

> Student prototype by **R. Vignesh**. Not affiliated with or endorsed by KONE Corporation.

## Highlights

- **Multi-sensor fusion:** vibration (MPU6050), sound (KY-038 sampled by DMA at 8 kHz), motor current (ACS712), motor temperature (DS18B20), ambient temperature/humidity (DHT22) and pressure/altitude (BMP280).
- **On-device signal processing:** radix-2 FFT, Welch spectra, 8-band acoustic fingerprints, impact/tap rejection, and a physics-based I²R thermal model.
- **Two tiny neural networks running on the ESP32:**
  - a fault classifier (MLP 16-24-8, 2.4 KB) with multi-sensor confirmation and voting;
  - a sound classifier (MLP 22-32-6, 3.7 KB) that separates mechanical noise from music, speech, claps and background sound, so they don't cause false alarms.
- **Predictive maintenance:** per-speed baselines, time-to-limit forecasts, run fingerprinting (LifeTrace) and a fault history stored in flash.
- **Built-in web dashboard** (8 tabs, live charts, FFT spectrogram) served by the device over its own Wi-Fi, plus a TFT touch display, BLE terminal and an offline AI assistant.
- **Reproducible ML pipeline:** Python scripts compare 5–7 models (logistic regression, decision tree, random forest, k-NN, SVM, MLP), write evaluation reports and export the chosen model as a C header.

## System architecture

```mermaid
flowchart LR
    subgraph Sensors
        MIC[KY-038 microphone]
        IMU[MPU6050 vibration]
        CUR[ACS712 motor current]
        TMP[DS18B20 / DHT22 / BMP280]
    end
    subgraph ESP32-S3 firmware
        ADC[ADC DMA 8 kHz]
        DSP[FFT, band energies, impact rejection]
        PHY[Physics models and LifeTrace]
        SND[Sound classifier MLP 22-32-6]
        FLT[Fault classifier MLP 16-24-8]
        ALR[Voting, corroboration, forecasts, alerts]
    end
    subgraph Outputs
        WEB[Web dashboard over Wi-Fi]
        TFT[TFT touch display]
        BLE[BLE terminal]
        LOG[Fault history in flash]
    end
    MIC --> ADC
    CUR --> ADC
    ADC --> DSP
    IMU --> DSP
    TMP --> PHY
    DSP --> SND
    DSP --> FLT
    PHY --> FLT
    SND --> ALR
    FLT --> ALR
    ALR --> WEB
    ALR --> TFT
    ALR --> BLE
    ALR --> LOG
```

## How it works

Each second, the firmware computes a 256-point FFT of the microphone signal and scores the energy in bands where known faults show up (drive hum, gear mesh, squeal, grinding, bearing resonance):

![FFT spectrum with fault frequency bands](matlab_sound_demo/figures/3_fft_spectra.png)

The sound classifier then decides what kind of sound it is. Music, speech, claps and background noise are recognised and ignored; only a mechanical sound that wins 4 of 6 seconds is passed on, and an alert also needs vibration or motor-current evidence:

![Sound classification timeline](matlab_sound_demo/figures/6_classification_timeline.png)

*Figures from the MATLAB model of the firmware pipeline in [`matlab_sound_demo/`](matlab_sound_demo).*

## Quick start

1. Install [PlatformIO](https://platformio.org/) (VS Code extension or CLI).
2. Wire the sensors as in [Hardware wiring](#1-hardware-wiring).
3. Build, flash and open the serial console:
   ```bash
   pio run -t upload
   pio device monitor      # 115200 baud, type 'help'
   ```
4. Join the device's Wi-Fi access point and open `http://192.168.4.1` for the dashboard.

For the first ~60 s the models learn what "normal" looks like, so keep the machine healthy during that time.

## Results so far

| Model | Deployed size | Held-out result |
|---|---|---|
| Sound classifier (MLP 22-32-6) | 3.7 KB | 85.3 % accuracy · mechanical precision 92.8 % / recall 92.0 % |
| Fault classifier (MLP 16-24-8) | 2.4 KB | 98.6 % macro-F1 on synthetic test data · 0 false fault alerts on real bench sessions |

Honest limits: the six mechanical-fault classes are trained on physics-based **synthetic** data, because no real elevator faults have been recorded yet. Real bench recordings cover normal operation and external noise. Full details are in [`reports/`](reports).

## Tech stack

`ESP32-S3` · `C++ / Arduino framework` · `PlatformIO` · `FreeRTOS` · `ADC DMA` · `FFT / DSP` · `TinyML (MLP)` · `Python` · `scikit-learn` · `NumPy` · `MATLAB` · `HTML / JavaScript` · `BLE` · `Wi-Fi SoftAP`

## Repository layout

| Folder | Contents |
|---|---|
| [`src/`](src) | Firmware: sensors, DSP, ML inference, alerts, web server, TFT UI |
| [`tools/`](tools) | Python data collection, dataset building, model training and evaluation |
| [`web/`](web) | Dashboard page and offline assistant (embedded into the firmware) |
| [`matlab_sound_demo/`](matlab_sound_demo) | MATLAB walkthrough of the acoustic pipeline, with test signals and figures |
| [`docs/`](docs) | Design notes: predictive maintenance, sound classifier, current sensor |
| [`reports/`](reports) | Model-comparison and evaluation reports |
| [`data/`](data) | Recorded bench features and synthetic training sets |

## Credits

- Sound-classifier training uses features computed from the **ESC-50** dataset by K. J. Piczak, licensed [CC BY-NC 3.0](https://creativecommons.org/licenses/by-nc/3.0/). `data/sound/sound_features.csv` is derived from it and stays under that license.
- Libraries: Adafruit GFX, ILI9341, DHT and Unified Sensor; XPT2046_Touchscreen by Paul Stoffregen.

---

# Technical guide

Release notes for every version are in [CHANGELOG.md](CHANGELOG.md).

---

## 1. Hardware wiring

| Sensor | Pin(s) | Bus / address | Notes |
|---|---|---|---|
| ILI9341 TFT | SCK 12, MOSI 11, MISO 13, CS 10, DC 14, RST 15, BL 6 | SPI | unchanged |
| XPT2046 touch | CS 16 (shared SPI) | SPI | unchanged |
| MPU6050 | SDA 8, SCL 9 | I²C **0x68** (AD0 → GND) | unchanged |
| **BMP280** (or BME280) | SDA 8, SCL 9 (same bus) | I²C **0x76** (SDO → GND) or 0x77 (SDO → 3.3 V) | CSB → 3.3 V. VCC 3.3 V. |
| DHT22 | 5 | 1-wire (own protocol) | 10 kΩ pull-up, unchanged |
| **DS18B20** | **17** | 1-Wire | **4.7 kΩ pull-up DQ → 3.3 V**. VDD wired to 3.3 V (parasite power is not supported). Clamp it to the motor housing with thermal paste. |
| KY-038 (AO) | 2 | ADC1_CH1 | unchanged; now sampled by DMA at 8 kHz |
| **Current sensor** (AO) | **1** | ADC1_CH0 | see the divider below |
| BOOT button | 0 | – | unchanged |
| Relay | 4 | – | locked LOW (disabled) |

**I²C addresses:** the MPU6050 can only be 0x68/0x69 and the BMP280 only 0x76/0x77, so both share GPIO8/9 without conflict. Keep MPU AD0 on GND (0x68) and BMP SDO on GND (0x76). The firmware probes both BMP addresses, checks the chip ID (0x58 = BMP280, 0x60 = BME280) and logs which address it found. Run the `i2c` command to see every device on the bus.

**Current sensor (ACS712-20A):**

```
ACS712 VCC ── 5 V (4.5-5.5 V; NOT 3.3 V)     ACS712 GND ── GND (common with ESP32)
ACS712 OUT ──[10 kΩ]──┬── GPIO1
                      ├──[20 kΩ]── GND      ┐ bottom = 20k || 100k = 16.7k
                      ├──[100 kΩ]─ GND      ┘ divider k = 0.625: 5 V -> 3.1 V max
                      └──[100 nF]─ GND      (recommended: anti-alias filter, fc ≈ 240 Hz)
L298N OUT1 ── IP+ ;  IP- ── motor   (in series with one motor lead)
```

- Zero current gives VCC/2 = 2.5 V at OUT and **1.56 V at GPIO1**.
- The ACS712 is ratiometric: its zero and its sensitivity both scale with VCC, and the divider scales both equally. The firmware therefore calculates the gain from the zero it measures: `S_pin = 100 mV/A × 2 × V_zero / 5 V`. The result is correct for a 4.7 V USB rail and for resistor tolerance.
- **Put the sensor in series with a motor lead** (between L298N OUT1 and the motor), not in the 6 V supply line. In the supply line the current is chopped at the 24 kHz PWM frequency.
- The **100 nF capacitor** on GPIO1 removes PWM ripple and motor interference before the ADC samples it. Without it, an open or high-impedance GPIO1 picks up hundreds of mV of noise while the motor runs.
- Power the motor from its own supply. The bench showed that the motor disturbs the analog inputs: the KY-038 bias moved by about 0.8 V while it ran.

The constants are at the top of `src/current_monitor.h`:
- `CUR_SENS_MV_PER_A`: 185 for the 5 A part, 100 for 20 A, 66 for 30 A.
- The divider resistors.
- `CUR_RATED_A`: set this to your motor's **nameplate** current. The default of 2.0 A puts the absolute WATCH limit at 1.8 A, about the stall current of a small 6 V motor. Until you change it, only the learned baseline (z-score) reacts to smaller overloads.

**Console:**
- `current`: full diagnosis.
- `czero`: zero calibration. It always waits until the motor has been off for 2 s.
- `cwire divider|direct`: tells the firmware whether OUT goes through the divider or straight to the pin.
- `cprobe`: GPIO1 pull-up test that shows whether anything drives the pin.
- `ctest 1-5`: synthetic signal self-test.

**Zero calibration:** the zero is measured a few seconds after boot while the L298N bridge is off, then stored in flash. It only counts as valid if it implies VCC 4.5–5.5 V. Otherwise the TFT, dashboard and console show the likely wiring cause:
- no output
- GPIO1 open
- OUT wired without the divider
- sensor powered from 3.3 V

See `docs/CURRENT_SENSOR.md`.

**KY-038 noise:** the KY-038 has no pre-amplifier, so its AO line picks up display SPI traffic. You can see this as "impulses rejected" on the TFT FFT page. The firmware rejects and learns these bursts, but the hardware fix is cleaner:

- twisted or short wires to GPIO2
- 100 nF + 10 µF on the module's VCC
- or swap it for a MAX9814/MAX4466 module (same 3 pins, same code).

---

## 2. Build and deploy

- **Board:** `esp32-s3-devkitc-1` with the `huge_app.csv` partition (3 MB app). The current firmware is ~1.7 MB.
- **Libraries** (`platformio.ini`):
  - Adafruit GFX, Adafruit ILI9341, XPT2046_Touchscreen (from GitHub; it has `begin(SPIClass&)`)
  - DHT sensor library, Adafruit Unified Sensor
  - **No new libraries**: DS18B20 (1-Wire), BMP280, FFT, ADC DMA and the neural network are implemented in `src/`.

```
pio run -t upload            # build + flash
pio device monitor           # 115200 baud, type 'help'
```

On first boot the models learn "normal" for ~60 s (sound baselines per idle/running state, vibration, current). Keep the machine in a healthy state while this happens. Learned baselines, physics models, LifeTrace and the current zero are saved to NVS every 10 min, so they survive reboots. The `baseline` command resets all learning.

---

## 3. Signal processing and analytics

### KY-038 acoustic FFT (`src/sound_analyzer.cpp`)

1. **ADC DMA**, 8 kHz per channel (`adc_stream.cpp`).
   - Uniform sampling with no CPU busy-waiting.
   - A watchdog restarts the stream if it stalls.
2. **256-sample frames** (32 ms).
   - Single-sample ADC glitches are removed with an adaptive threshold.
3. **Impact / tap rejection.** A frame is excluded from the spectrum when any of these hold:
   - It contains a sharp energy rise: an 8 ms sub-block ×4 over the previous one and ×8 over the noise floor.
   - It clips.
   - Its crest factor is above 4.

   The frame after it (the ring-down) is dropped too. Each rise is counted as an *impact*. **This is what stops taps on the mic from causing alerts.**
4. **Hann window + FFT** on clean frames → 5 bands (60-250, 250-500, 500-1k, 1-2k, 2-4k Hz).
   - Band levels are **medians** over the second's frames.
   - Shape comes from a **Welch-averaged** spectrum: centroid, flatness, dominant tone and its prominence.
5. **Baselines per operating state** (motor idle vs running): "normal running sound" is learned, so only deviations from it count.
6. **Persistence:** the spectral score must exceed 3σ in **3 of the last 5 seconds**.
7. **Rattle:** the impact rate must rise above its learned normal rate. Steady electrical bursts are part of "normal".
8. **Sound classes:**

   | Class | Signature |
   |---|---|
   | GRINDING | broadband 1-4 kHz |
   | SQUEAL/FRICTION | new tonal peak > 1 kHz |
   | LOW HUM | 60-500 Hz |
   | RATTLE/KNOCK | impact rate above normal |
   | AMBIENT NOISE | anything else that rises |
   | IMPULSE REJECTED | single taps |

Sound alone can only raise **WATCH**. WARNING/CRITICAL from sound needs vibration, current or a confirmed AI class.

9. **Sound classifier (v3.3, `src/sound_classifier.cpp`).** Every active second is classified as normal elevator, mechanical, music, speech, environment or impact. Steps 6-8 and the AI's sound inputs count only while the result is **MECHANICAL CONFIRMED**. See [docs/SOUND_CLASSIFIER.md](docs/SOUND_CLASSIFIER.md).

### CM-SSD / CrossSense (sensor self-diagnostics, `runCrossCheck`)

- **Per-sensor trust (0-100):** offline, frozen, railed, CRC errors, implausible steps, 85 °C power-on value, floating ADC pin.
- **Temperature voting:** DHT22 vs BMP280 (after their learned enclosure offset), with an idle DS18B20 as tie-breaker. The outvoted sensor is excluded.
- **PDF example rule:** IMU reports vibration + mic quiet + motor current idle → **IMU SUSPECT** (sensor/mounting fault, not a lift fault).
- **Current vs mechanics:** vibration and sound show running but current ≈ 0 A for 20 s → **CURRENT SUSPECT**.
- **LOAD-CONSISTENT:** vibration is high but explained by motor load (physics model) → lower severity.

### PAE-AD physics models (`src/physics_model.cpp`)

- **Load-normalised vibration:** `vib ≈ a + b·I`, fitted on-line by recursive least squares on healthy data. The anomaly is vibration *above what the load explains*.
- **First-order I²R thermal model:** `ΔT_motor ≈ c + k·F`, where F = I² low-passed with the motor's thermal time constant (600 s).
  - Heat the current does not explain → friction / bearing / cooling fault.
  - Expected heating that the probe never sees → **DS18B20 NOT ON MOTOR**.

### LifeTrace (`src/lifetrace.cpp`)

- Each motor run (segmented from the current sensor) becomes a fingerprint: duration, mean/peak current, vibration, sound level, motor rise.
- The first 20 healthy runs form a **frozen reference**. Later runs are scored against it (EWMA of z-scores), giving a degradation % and runs-to-limit trend.
- This is a trend projection, not RUL: real RUL needs failure history.

---

## 4. On-device AI model

| | |
|---|---|
| Inputs | 16 features, 1 Hz, all *relative to learned normal*, so the model transfers between rigs. Order is fixed in `tools/train_model.py` and `assembleFeatures()`: `vib_z, vib_phys_z, vib_crest, snd_z_level, snd_z_hf, snd_z_lf, snd_flat_delta, snd_tonal_delta, snd_impulse, cur_z, cur_load, cur_ripple, therm_rise, therm_resid, temp_slope, running` |
| Network | standardise → Dense 24 ReLU → Dense 8 softmax · 608 weights · ~0.27 ms per inference |
| Classes | 0 NORMAL · 1 IMBALANCE/MISALIGNMENT · 2 BEARING WEAR/GRINDING · 3 FRICTION/BRAKE DRAG · 4 ELECTRICAL OVERLOAD · 5 OVERHEATING/COOLING · 6 LOOSE PART/RATTLE · 7 EXTERNAL NOISE |
| Guards | (1) **temporal voting**: a class must win ≥ 5 of the last 8 s · (2) **corroboration**: each fault class needs evidence from ≥ 2 sensor types (e.g. bearing = acoustic + vibration, friction = current + thermal/acoustic), otherwise it is shown as UNCONFIRMED and capped at WATCH · (3) **trust**: confidence × mean CM-SSD trust × sensor coverage · (4) **novelty**: patterns far from healthy that match no class → UNCLASSIFIED ANOMALY |
| Missing sensors | features of an absent or untrusted sensor get the neutral value used in training (sensor dropout is part of the training data) |

### Dataset requirements

No public dataset matches this sensor set, so the model is built in two stages:

1. **Bootstrap (shipped):** `train_model.py --synthetic` generates physics-informed samples for each class.
   - Classes include early-stage (mild) faults and single-sensor glitches labelled NORMAL.
   - Plus **660 real samples recorded on this bench** (`data/`):
     - 490 NORMAL: idle, with display interference, and with taps on the microphone, which must stay NORMAL.
     - 200 EXTERNAL NOISE: grinding, squeal, hum and knocking injected into the live microphone while vibration and current stayed normal.
   - Validation accuracy 98.5% overall. On the held-out real samples it was 100%, but those are consecutive seconds of the same sessions, so the figure is optimistic.
   - None of the six fault classes has real data yet. Their accuracy on a real lift is unknown until you record faults. Treat the shipped model as a starting point.
2. **Real data (do this before relying on it):** record labelled features on your rig with `tools/collect_data.py`.
   - Aim for **≥ 10 min of NORMAL** (idle and running, several loads, different times of day).
   - Aim for **≥ 3 min per fault class**, recorded over 2-3 separate sessions.

How to create each class safely on a **test rig** (never on a lift in service):

| Label | How to create it on a test rig |
|---|---|
| 0 NORMAL | healthy rig: idle and running, light/heavy load, people talking nearby |
| 1 IMBALANCE | small bolt/mass taped to the flywheel/pulley; slightly misaligned coupling |
| 2 BEARING / GRINDING | worn or dry bearing; grit on a guide; abrasive pad lightly touching the shaft |
| 3 FRICTION / DRAG | felt/rubber pad pressing on the shaft or brake drum (raises current + heat) |
| 4 ELECTRICAL OVERLOAD | heavier mechanical load / higher supply within the motor rating, short runs |
| 5 OVERHEATING | block the motor vents or warm the housing with a hair dryer (current unchanged) |
| 6 LOOSE PART | loosen a cover/bracket screw so it rattles while running |
| 7 EXTERNAL NOISE | play loud music/speech near the rig while it is healthy |

### Training and deployment

```
python tools/collect_data.py --port COM8 --label 0 --seconds 600 --out data/normal_1.csv
python tools/collect_data.py --port COM8 --label 3 --seconds 180 --out data/drag_1.csv
...
python tools/train_model.py --synthetic 400 --csv "data/*.csv" --real-weight 3   # needs numpy
pio run -t upload
```

- `train_model.py` prints validation accuracy and a confusion matrix, then writes `src/ai_model.h` (weights, normalisation, class names, model info).
- Reflash to deploy. The `ai` command and the `/api` field `ai_model` show which model is running.
- You can also download the last 4 minutes of labelled features from `http://192.168.4.1/features.csv` after setting a label with the `label <n>` command.

---

## 5. Alerts

Each alert contains:

- the detected condition and severity (INFO/WATCH/WARNING/CRITICAL)
- the AI prediction with model probability, votes and runner-up class
- the final confidence
- the cross-check evidence (CONFIRMED / UNCONFIRMED + which sensor types)
- a parameter table of **measured value vs normal range** with abnormal rows marked `>>`
- the probable cause and the recommended inspection

Alerts are deduplicated per condition, re-printed only when severity rises, and auto-resolved after 10 s clear. They appear on the serial/BLE console, TFT page 11, the dashboard *Active alert* panel and `/alerts` (JSON).

Alert sources:

- AI classes
- absolute safety limits (vibration, air/motor temperature, overcurrent, noise, condensation)
- sensor faults (CM-SSD)
- LifeTrace degradation

Demo scenarios (`scenario 1-5`) never create real alerts.

---

## 6. Interfaces

**TFT pages:** 1-8 as before, plus:

- 9 Extended sensors
- 10 Acoustic FFT spectrum
- 11 AI diagnosis + active alert

**Web** (AP `KONE-AeroShaft-AP` / `12345678`, http://192.168.4.1):

| Endpoint | Content |
|---|---|
| `/` | dashboard + assistant (source in `web/`, regenerate with `python web/embed_dashboard.py`) |
| `/api` | all live values. v2.1 fields unchanged; `current_sim_a` carries the measured current when the sensor is online |
| `/alerts` | alert history JSON |
| `/info` | static configuration: pins, limits, AI classes/features and their healthy ranges |
| `/cmd?c=...` | safe commands only: `page`, `scenario`, `sndtest`, `label`, `save`, `bzero`, `czero`, `baseline`, `motor`. No reboot, no relay |
| `/motor?on=&speed=&dir=` · `/motor?stop=1` | test-rig motor control; replies with the motor state |
| `/csv` | v2.1 sensor log |
| `/features.csv` | labelled AI features for training |

**Console** (USB or BLE, type `help`):

| Command | Does |
|---|---|
| `status` `sensors` `xcheck` `errors` | v2.1 diagnostics (extended with the new sensors) |
| `ai` `alerts` `sound` `lifetrace` | AI probabilities/features, alert history + latest alert, FFT details, physics/LifeTrace |
| `label <0-7|-1>` `feat on|off` | training-data capture |
| `sndtest <0-5>` | acoustic self-test: adds a synthetic tap / grinding / squeal / hum / rattle to the live mic signal to verify FFT → classifier → AI → alerts |
| `czero` `bzero` `save` `baseline` | current zero (motor off), barometric zero, save models, reset all learning |
| `api` `alertsjson` `infojson` | print the `/api`, `/alerts` or `/info` JSON on USB |

### Web dashboard

Join the Wi-Fi `KONE-AeroShaft-AP` (password `12345678`) and open http://192.168.4.1. The page is self-contained, with no internet or CDN needed. It polls `/api` every second and `/alerts` every 3 s.

| Tab | Shows |
|---|---|
| Overview | health gauge, AI diagnosis, active alert, 7 sensor tiles with sparklines, health/confidence chart, live spectrum |
| Sensors | a card per sensor (value, wiring, status, trust); charts for vibration, the three temperatures, current, sound level, humidity and pressure; CM-SSD verdict and trust bars |
| Acoustics · FFT | spectrum with abnormal bands in red, a 2-minute spectrogram, band z-scores, acoustic features, self-test buttons |
| AI & Alerts | class probabilities, evidence by sensor type, diagnosis timeline, the 16 model inputs against their healthy range, alert table with measured vs normal, alert history |
| Physics & Wear | I²R thermal model chart, vibration-vs-load residual, LifeTrace degradation |
| Lift | animated lift simulation, position and load chart, barometric height |
| Data & Control | downloads (`/csv`, `/features.csv`, browser log), training label, TFT page, demo scenario, safe commands, device status, live log |
| Assistant | the chatbot (also available on every tab from the 💬 button) |

`#tab=acoustic` in the URL opens a tab directly. `#ask=status|why?` asks questions automatically, which is handy for demos.

### AI assistant (`web/chat_engine.js`)

The assistant runs offline in the browser on the live data; there is no cloud AI.

- **Answers:** status and full reports, any sensor with its normal range, trust and wiring, trends over the last minutes, limits, the AI diagnosis and its confidence, every alert, and causes and recommended actions.
- **Explains:** the 7 fault types and the methods (FFT, tap rejection, z-scores, CM-SSD, physics models, LifeTrace, the neural network, training).
- **Understands:**
  - typos;
  - follow-ups such as "why?" or "what should I do?", using the topic of the previous question;
  - yes/no questions such as "is the motor overheating?". If a reading is abnormal but the AI blames a different cause, it says so.
- **Runs safe device commands**, for example "run sound test grinding", "show page 11 on the TFT", "label 3", "zero current", "demo scenario 2". Commands that change learning or calibration ask for confirmation first.
- **Announces new alerts** in the chat, and can read answers aloud.
- **Tests:** `node tools/test_chat.js` runs about 60 questions against JSON captured from the device.

---

## 6b. Test-rig vibration motor (L298N + 6 V DC motor)

The motor's only job is to shake the rig so that the monitoring can be tested. `src/motor_control.*` is an independent module: it drives three pins and never touches sensors, FFT, AI, alerts or logging. The monitoring reacts only to the physical vibration, sound and current the motor produces.

### Connections

| L298N | Connect to | Notes |
|---|---|---|
| ENA | ESP32-S3 **GPIO21** | PWM speed (LEDC, 24 kHz, 10-bit). **Remove the ENA jumper.** Add a 10 kΩ ENA → GND so the motor stays off while the ESP32 boots |
| IN1 | ESP32-S3 **GPIO18** | Forward: IN1 = 1, IN2 = 0 |
| IN2 | ESP32-S3 **GPIO7** | Reverse: IN1 = 0, IN2 = 1. Both 0 = coast |
| GND | motor supply (−) **and** ESP32 GND | Common ground is mandatory |
| +12V (VS) | motor supply (+), **7.4-9 V** (2S Li-ion or 6×AA) | The L298N drops ~2 V, so this gives ~6 V at the motor. Never power the motor from the ESP32 |
| +5V | leave unconnected | Keep the 5V-EN jumper when VS ≥ 7 V (the onboard regulator then feeds the L298N logic). Do not power the ESP32 from it |
| OUT1 / OUT2 | 6 V DC motor | 100 nF ceramic across the motor terminals |
| ENB, IN3, IN4, OUT3, OUT4 | not used | |

The ESP32's 3.3 V logic drives the L298N inputs directly (logic-high threshold ≈ 2.3 V). The ESP32 stays powered from USB.

### Noise precautions
- **PWM frequency 24 kHz** is exactly 3 × the 8 kHz ADC sample rate. Any PWM ripple that couples into the KY-038 or current-sensor lines folds down to ~0 Hz, below the lowest FFT band (62.5 Hz), so it cannot appear as a false tone. It is also above hearing range.
- **Add these parts:** 470 µF across VS-GND at the L298N, and 100 nF across the motor.
- **Wiring:** twist the motor wires and route them away from the KY-038, I²C and current-sensor wires. Bring all grounds to one point.
- **Mounting:** fix the motor, with a small off-centre weight on its shaft, to the same plate as the MPU6050.

### Safety behaviour
- **Off after reboot.** The pins are driven LOW as the very first line of `setup()`, and the motor always starts OFF.
- **Soft start and stop** at 80% duty per second. Speeds 1-100% map to 25-100% duty, so the motor never sits stalled.
- **Safe reversal.** It ramps to 0, flips direction, then ramps back up.
- **Emergency STOP** sets the duty to 0 immediately and lets the motor coast.
- **Auto-stop after 30 min** of running (`MOTOR_MAX_RUN_MS`).
- **Non-blocking.** Hardware PWM (LEDC) generates the signal, and the ramp updates at 100 Hz inside `loop()` without waits.

### Control
- **Web:** the dashboard's **Motor** tab has ON/OFF, STOP, a 0-100% slider (sent while you drag, one request at a time, newest value wins), presets, direction, live duty/status, and charts of duty vs measured vibration. It uses `GET /motor?on=1&speed=60&dir=fwd` and `GET /motor?stop=1` on the existing web server; the state is also in `/api` (`motor_*` fields).
- **Assistant:** "start motor at 60%" (asks for confirmation), "motor speed 30", "reverse motor", "stop motor", "motor status".
- **Console:** `motor`, `motor on|off|stop|fwd|rev|<0-100>`. It also prints the LEDC duty register and the IN1/IN2 levels.
- **TFT page 12 "MOTOR STATUS":** motor ON/OFF, speed %, PWM duty %, current (when the current sensor is fitted), direction, run time, and the vibration the MPU6050 measures.

---

## 7. Verified on the bench (2026-11-03)

On this unit only the MPU6050, DS18B20 and KY-038 were connected; the DHT22, BMP280 and current sensor were not detected.

- **ADC DMA stream:** 0 overflows and 0 restarts at ~31 FFT frames/s.
- **Self-test:**
  - taps rejected
  - grinding → GRINDING (HF +18σ)
  - 2.2 kHz squeal → SQUEAL/FRICTION
  - 120 Hz hum → LOW HUM
  - 5 knocks/s → RATTLE/KNOCK
- **Sound-only events never produced a mechanical fault alert.** They were reported as EXTERNAL NOISE (INFO) because vibration and current did not corroborate them.
- `/api` and `/alerts` JSON validated; all 11 TFT pages and every console command ran with no resets.
- **v3.1:**
  - `/api`, `/info` and `/alerts` JSON validated on the device.
  - The retrained model reports NORMAL at 88-92 % confidence on the idle bench (77-85 % before).
  - Every dashboard tab was rendered in headless Chrome at desktop and phone widths: with a simulated fault scenario, and with JSON captured from this board.
  - Assistant conversations were tested in the rendered page and with `tools/test_chat.js`.

- **Motor control (firmware):**
  - LEDC measured 23,981 Hz.
  - At speed 60% the duty register reads 716/1023 (70%), reached by a soft ramp.
  - IN1/IN2 were correct for forward, reverse and coast; reversal ramps through zero.
  - The motor is OFF after a reboot.
  - While it ran at 80% the FFT kept working, with no DMA overflows or restarts.

**Not yet verified on hardware:**

- The physical motor. During the test the MPU6050 vibration did not change (0.003 g), so no motor was connected, or none was mounted on the sensor plate.

- BMP280 and current sensor readings (not connected on this bench).
- The physics models and LifeTrace (they need the current sensor).
- AI fault classes on real faults (needs the data collection above).
- The dashboard opened from a phone on the device's own Wi-Fi.
- The `/cmd` endpoint over Wi-Fi. Its whitelist was compiled, and the same commands were verified over serial.

## 8. File map

```
src/main.cpp            app: pins, TFT, web, BLE, console, health, cross-check, alerts glue
src/adc_stream.*        ADC1 DMA for KY-038 + current, calibration, watchdog, polled fallback
src/sound_analyzer.*    framing, impact rejection, FFT, Welch, bands, baselines, sound classes, classifier features
src/sound_classifier.*  music/speech/environment/impact vs mechanical: MLP, voting, hysteresis, statistics
src/sound_model.h       generated sound-classifier weights (tools/train_sound_model.py)
src/dsp.*               radix-2 FFT, Hann window, median
src/current_monitor.*   true-RMS current, auto-zero, running state, sensor checks
src/ds18b20_sensor.*    1-Wire driver + DS18B20 (non-blocking, CRC, plausibility)
src/bmp280_sensor.*     BMP280/BME280 driver, altitude + vertical speed
src/physics_model.*     PAE-AD: load-normalised vibration, I²R thermal model (RLS)
src/lifetrace.*         run fingerprints, frozen reference, degradation trend
src/fault_ai.*          MLP inference, voting, corroboration, novelty
src/ai_model.h          generated weights (tools/train_model.py)
src/alerts.*            alert records, knowledge base (cause/action), JSON
src/motor_control.*     L298N test-rig motor: LEDC PWM, soft ramp, direction, safety stop
src/analytics_common.h  baselines, EMA, 2-parameter RLS
tools/train_model.py    synthetic + real data training, exports ai_model.h
tools/collect_data.py   labelled feature recording over USB
tools/sound_dsp.py      Python copy of the firmware sound features (must stay identical)
tools/build_sound_dataset.py  ESC-50 + speech + music + synthetic faults -> data/sound/sound_features.csv
tools/train_sound_model.py    compares 5 models, exports src/sound_model.h, writes reports/sound_model_evaluation.md
tools/make_tts_speech.ps1     generates the speech recordings
tools/test_chat.js      assistant tests (node) on captured device JSON
web/aeroshaft_dashboard.html  dashboard page (8 tabs, charts, chat UI)
web/chat_engine.js      offline assistant engine (inlined into the page by the embed script)
web/embed_dashboard.py  builds include/dashboard_html.h from the two files above
data/                   recorded feature CSVs
```

## Author

**R. Vignesh** · B.E. Electronics & Communication Engineering, KPR Institute of Engineering and Technology

[![LinkedIn](https://img.shields.io/badge/LinkedIn-Vignesh_R-0A66C2?style=flat-square&logo=linkedin&logoColor=white)](https://www.linkedin.com/in/vignesh-r-a13139327)
[![GitHub](https://img.shields.io/badge/GitHub-rvigneshram21--glitch-181717?style=flat-square&logo=github&logoColor=white)](https://github.com/rvigneshram21-glitch)
