# Changelog

All notable changes to the AeroShaft firmware.

## v3.3: fewer false sound alarms

The details are in **[docs/SOUND_CLASSIFIER.md](docs/SOUND_CLASSIFIER.md)**:

- **On-device sound classifier** (22 features, MLP 22-32-6): normal elevator, mechanical, music, speech, environment, impact, plus UNCERTAIN below 55 % confidence.
- **Only a confirmed mechanical sound can feed fault detection.** It must win 4 of 6 seconds, with hysteresis. A fault alert also needs vibration or motor-current evidence and has a 60 s cooldown. Music, speech, claps and taps are shown and ignored.
- **Trained on real recordings** (ESC-50, recorded music, synthesized speech) plus synthetic mechanical faults. Results are in `reports/sound_model_evaluation.md`: mechanical precision 92.8 % and recall 92.0 % on held-out data; 1 of 552 non-mechanical recordings briefly confirmed.
- **Dashboard Acoustics tab:** category, confidence, dominant frequency, intensity and false-positive statistics. New self-tests for music, speech, clapping, environment and bearing.

## v3.2: predictive maintenance

The details are in **[docs/PREDICTIVE_MAINTENANCE.md](docs/PREDICTIVE_MAINTENANCE.md)**:

- **Model selection:** 7 algorithms compared, with precision/recall/F1, confusion matrices and session-level held-out real data. Results are in `reports/model_evaluation.md`.
- **Time-to-limit forecasts:** a "PREDICTED … LIMIT" alert is raised before a limit is crossed.
- **Motor tests kept apart from real faults:** an operating context with per-speed baselines, a settling period, and `[TEST]` tagging.
- **Persistent fault and maintenance history** in flash, with real timestamps.
- **Dashboard Maintenance tab:** live monitoring, predictive status, active alerts, history and recommendations, with automatic pop-up notifications.
- **ACS712-20A** current-sensor calibration (100 mV/A).

## v3.1: new web dashboard

- A new web dashboard with 8 tabs, live charts, an FFT spectrogram, an AI timeline and an alert history.
- An offline AI assistant (chatbot) in the page that answers from live data and can run safe device commands.
- The AI model retrained with 660 samples recorded on the bench.
- New endpoints `/info` and `/cmd`.

## v3.0: acoustic FFT and on-device AI

- FFT acoustic analysis on the KY-038, with tap and impact rejection.
- DS18B20, current sensor and BMP280 support.
- Physics models (PAE-AD) and run fingerprinting (LifeTrace).
- An on-device neural-network fault classifier with multi-sensor confirmation.
- Detailed text alerts.

All v2.1 features are kept: the TFT pages 1-8, touch, BOOT button, Wi-Fi dashboard, `/api`, `/csv`, BLE terminal, demo scenarios and the CM-SSD cross-check.
