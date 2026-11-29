/* AeroShaft Assistant - offline conversational engine.
 * Runs entirely in the browser on the live /api, /alerts and /info data, so it
 * works on the ESP32 access point without internet. Pure functions: the page
 * passes a context, the engine returns {text, chips, cmd, confirm}.
 * Tested in Node by tools/test_chat.js (module.exports at the bottom).
 */
(function (root) {
'use strict';

// ---------------------------------------------------------------- knowledge
const CLASS_KB = [
  { id: 0, name: 'NORMAL', keys: ['normal', 'healthy'],
    what: 'All monitored signals match the learned healthy behaviour of this machine.',
    sensors: 'all', cause: '-', action: 'No action. Keep the monitor running so the baselines stay current.' },
  { id: 1, name: 'IMBALANCE / MISALIGNMENT', keys: ['imbalance', 'unbalance', 'misalignment', 'misaligned', 'alignment', 'balance'],
    what: 'Smooth, periodic vibration that grows with motor load: a rotating mass is off-centre or the shaft/coupling is misaligned.',
    sensors: 'vibration (high, low crest factor) + low-frequency sound, current ripple',
    cause: 'Rotating-mass imbalance, coupling/shaft misalignment or a worn sheave.',
    action: 'Check motor-to-gear coupling alignment, sheave runout and mounting bolts; balance or realign.' },
  { id: 2, name: 'BEARING WEAR / GRINDING', keys: ['bearing', 'bearings', 'grinding', 'grind', 'wear', 'lubrication'],
    what: 'Broadband 1-4 kHz noise with impulsive vibration: rolling elements or races are damaged or dry.',
    sensors: 'sound 1-4 kHz band + vibration crest factor, mild extra heat',
    cause: 'Rolling-element bearing wear, poor lubrication or contamination.',
    action: 'Inspect and lubricate motor/sheave bearings, check for play and heat; plan bearing replacement.' },
  { id: 3, name: 'FRICTION / BRAKE DRAG', keys: ['friction', 'brake', 'drag', 'squeal', 'squeak', 'rubbing', 'rub'],
    what: 'The motor works against extra friction: more current, heat the current does not explain, often a squeal.',
    sensors: 'current (high, ripple) + thermal residual + tonal sound > 1 kHz',
    cause: 'Brake shoe not fully lifting, guide-shoe or rope friction.',
    action: 'Check brake air gap and release, guide shoes/rails lubrication and rope tension. Do not keep running hot.' },
  { id: 4, name: 'ELECTRICAL OVERLOAD', keys: ['overload', 'electrical', 'overcurrent', 'winding', 'supply'],
    what: 'The motor draws more than its rated current; the heating matches the current (I^2R), mechanics stay quiet.',
    sensors: 'current above rating + motor temperature rise',
    cause: 'Overload, supply problem or a winding/drive fault.',
    action: 'Verify load vs rating, supply voltage and drive settings; measure winding insulation if repeated.' },
  { id: 5, name: 'OVERHEATING / COOLING', keys: ['overheating', 'overheat', 'cooling', 'ventilation', 'fan', 'hot motor'],
    what: 'The motor is hotter than its current explains: heat is not being removed.',
    sensors: 'DS18B20 motor temperature vs the I^2 thermal model and ambient',
    cause: 'Blocked ventilation, failed fan or high machine-room temperature.',
    action: 'Clear vents, check the cooling fan and room temperature; reduce duty until cooled.' },
  { id: 6, name: 'LOOSE PART / RATTLE', keys: ['loose', 'rattle', 'rattling', 'knock', 'knocking', 'impact', 'bolt'],
    what: 'Repeated short impacts: something loose strikes the structure while running.',
    sensors: 'impact rate above normal + high vibration crest factor',
    cause: 'Loose panel, bracket, fastener or component striking the structure.',
    action: 'Inspect and tighten fasteners, covers and brackets around the motor and car/top frame.' },
  { id: 7, name: 'EXTERNAL NOISE', keys: ['external', 'ambient', 'background', 'people', 'talking', 'music'],
    what: 'Loud sound with no matching vibration, current or heat change: the source is outside the machine.',
    sensors: 'sound only (no corroboration)',
    cause: 'Noise in the surroundings, not the machine.',
    action: 'No maintenance action; check the surroundings if it coincides with operation.' },
];

const CONCEPTS = {
  fft: { keys: ['fft', 'fourier', 'spectrum', 'frequency', 'frequencies', 'spectrogram', 'band', 'bands'],
    text: '**FFT acoustic analysis**: the KY-038 is sampled by ADC DMA at 8 kHz. Every 32 ms frame (256 samples) gets a Hann window and a Fast Fourier Transform. The power is grouped into 5 bands (60-250, 250-500, 500-1k, 1-2k, 2-4k Hz) and compared with the learned spectrum of this machine, separately for motor idle and running. Grinding shows up in 1-4 kHz, hum in 60-500 Hz, squeal as a new narrow tone. On top of that a small neural network (22 features per second: spectral shape, dominant frequency movement, harmonics, flux, impact rhythm) sorts every active second into normal elevator, mechanical, music, speech, environment or impact. Only a mechanical pattern that wins 4 of 6 seconds counts, and a fault alert also needs vibration or motor-current evidence. Music, speech, claps and taps are shown but ignored.' },
  taps: { keys: ['tap', 'taps', 'tapping', 'touch mic', 'false alarm', 'false', 'sensitive', 'transient', 'impulse', 'impulses'],
    text: '**Tap and impact rejection**: each frame is split into 8 ms blocks. A sharp energy rise (x4 over the previous block and x8 over the noise floor), clipping or a crest factor > 4 marks the frame as an impact; it and its ring-down are removed from the spectrum. An abnormal sound must also persist 3 of 5 seconds, and sound alone can never raise more than WATCH. On top of that the sound classifier labels claps and taps as IMPACT (and music or speech as such), and those categories never feed fault detection. That is why tapping the microphone no longer triggers alerts.' },
  zscore: { keys: ['z', 'zscore', 'sigma', 'standard deviation', 'deviation', 'baseline', 'baselines', 'learned', 'normal behaviour'],
    text: '**Baselines and z-scores**: for the first ~60 s (and slowly afterwards) the device learns the mean and spread of each signal while everything is healthy. A z-score tells how many standard deviations the live value is from that learned normal; above +3 is treated as abnormal. Learning pauses whenever something is anomalous, so a developing fault is not absorbed. Baselines are saved to flash.' },
  cmssd: { keys: ['cross', 'crosscheck', 'cross-check', 'cmssd', 'cm-ssd', 'crosssense', 'self', 'diagnostics', 'trust', 'consistency', 'disagree'],
    text: '**CM-SSD / CrossSense**: before blaming the lift the device checks its own sensors. Every sensor gets a trust score (offline, frozen, railed, CRC errors, implausible jumps). Sensors are then compared: e.g. IMU vibration while the mic is quiet and motor current is idle means the IMU (or its mounting) is suspect, not the machine. Untrusted sensors are excluded from the health index and the AI.' },
  paead: { keys: ['physics', 'paead', 'pae-ad', 'model', 'thermal model', 'load model', 'i2r', 'newton', 'expected'],
    text: '**PAE-AD physics models**: (1) vibration is predicted from motor current (more load, more vibration); only vibration *above* what the load explains is anomalous. (2) A first-order I^2R thermal model predicts the motor temperature rise from the current; heat the current does not explain points to friction, bearings or cooling. Both are learned on-line with recursive least squares.' },
  lifetrace: { keys: ['lifetrace', 'degradation', 'wear trend', 'rul', 'remaining', 'life', 'predictive', 'fingerprint', 'runs'],
    text: '**LifeTrace**: every motor run (detected from the current sensor) becomes a fingerprint: duration, mean/peak current, vibration, sound level and motor heating. The first 20 healthy runs are frozen as the reference; later runs are compared with it to show a degradation % and a runs-to-limit trend. It shows slow wear; true remaining-useful-life needs failure history.' },
  ai: { keys: ['mlp', 'neural', 'network', 'machine learning', 'ml', 'how does the ai', 'how ai', 'works', 'algorithm', 'inference', 'local'],
    text: '**On-device AI**: a small neural network (16 inputs -> 24 hidden -> 8 classes, 608 weights) runs on the ESP32 every second in about 0.27 ms, with no cloud. Inputs are relative features (z-scores vs learned normal, load ratio, thermal residual...). Three guards stop single-sensor false alarms: a class must win 5 of the last 8 seconds, each fault needs evidence from 2 sensor types, and confidence is scaled by sensor trust.' },
  confidence: { keys: ['confidence', 'sure', 'certain', 'certainty', 'probability', 'percent', 'accurate', 'accuracy'],
    text: '**Confidence** = model probability x vote agreement (last 8 s) x mean sensor trust x sensor coverage, and x0.6 if the fault is not confirmed by a second sensor type. So it drops when sensors are missing or untrusted, or when the pattern flickers.' },
  health: { keys: ['health index', 'health score', 'index', 'score', 'rule'],
    text: '**Health index (0-100)**: weighted severity of vibration, air temperature, sound, motor current and motor temperature over the trusted sensors (100 = all at rest). Status NORMAL / WATCH / WARNING / CRITICAL comes from fixed prototype limits; sound alone can only reach WATCH.' },
  voting: { keys: ['vote', 'votes', 'voting', 'corroboration', 'corroborated', 'confirmed', 'unconfirmed', 'evidence'],
    text: '**Voting and corroboration**: the AI class must win at least 5 of the last 8 one-second inferences. Each fault class also needs physical evidence from at least two sensor types (VIB, SND, CUR, THERM); otherwise it is shown as UNCONFIRMED, its confidence is reduced and the alert is capped at WATCH.' },
  novelty: { keys: ['novelty', 'unknown', 'unclassified', 'new fault'],
    text: '**Novelty**: how far the current feature pattern is from healthy data, in healthy standard deviations. Above 8 with evidence from two sensor types, but no trained class matching, the device reports an UNCLASSIFIED ANOMALY and asks you to record a labelled sample.' },
  safety: { keys: ['safe', 'safety', 'control', 'stop the lift', 'relay', 'brake control'],
    text: '**Safety boundary**: AeroShaft is an independent monitoring and advisory device. It never controls brakes, door locks, motor drives or safety circuits; the relay output on GPIO4 is locked off. Follow your certified maintenance procedures for any action.' },
};

const SENSORS = {
  vibration: { name: 'Vibration (MPU6050)', keys: ['vibration', 'vib', 'vibrating', 'shake', 'shaking', 'mpu', 'mpu6050', 'imu', 'accelerometer', 'accel', 'oscillation'], pin: 'mpu6050' },
  airtemp: { name: 'Air temperature (DHT22)', keys: ['air', 'ambient temperature', 'room', 'dht', 'dht22'], pin: 'dht22' },
  humidity: { name: 'Humidity (DHT22)', keys: ['humidity', 'humid', 'moisture', 'dew', 'condensation', 'rh'], pin: 'dht22' },
  motortemp: { name: 'Motor temperature (DS18B20)', keys: ['motor temperature', 'motor temp', 'ds18b20', 'ds18', 'probe', 'winding temperature'], pin: 'ds18b20' },
  sound: { name: 'Sound (KY-038)', keys: ['sound', 'noise', 'noisy', 'acoustic', 'mic', 'microphone', 'audio', 'ky038', 'ky-038', 'loud'], pin: 'ky038' },
  current: { name: 'Motor current', keys: ['current', 'amps', 'amp', 'ampere', 'amperes', 'load', 'acs712', 'acs', 'power draw'], pin: 'current' },
  pressure: { name: 'Pressure (BMP280)', keys: ['pressure', 'bmp', 'bmp280', 'barometer', 'altitude', 'height', 'enclosure'], pin: 'bmp280' },
  temperature: { name: 'Temperatures', keys: ['temperature', 'temp', 'temps', 'hot', 'heat', 'warm', 'thermal'], pin: null },
};

const SYN = { vibe: 'vibration', vibrations: 'vibration', temps: 'temperature', tempreture: 'temperature', temprature: 'temperature',
  sensers: 'sensors', sensor: 'sensors', alarms: 'alerts', alarm: 'alerts', alert: 'alerts', warnings: 'alerts',
  faults: 'fault', problems: 'problem', issues: 'problem', issue: 'problem', recomend: 'recommend', recommendation: 'recommend',
  recommendations: 'recommend', diagnose: 'diagnosis', diagnostic: 'diagnosis', prediction: 'predict', predicted: 'predict',
  elevator: 'lift', elevators: 'lift', machine: 'lift', u: 'you', pls: 'please', plz: 'please', wat: 'what', whats: 'what is',
  hw: 'how', r: 'are', thx: 'thanks', ty: 'thanks' };

// ---------------------------------------------------------------- helpers
const isNum = v => v !== null && v !== undefined && v !== '' && Number.isFinite(Number(v));
const f = (v, n = 2, u = '') => isNum(v) ? Number(v).toFixed(n) + (u ? ' ' + u : '') : '--';
const sgn = v => isNum(v) ? (Number(v) >= 0 ? '+' : '') + Number(v).toFixed(1) : '--';
const dot = lvl => lvl === 'ok' ? '🟢' : lvl === 'watch' ? '🟡' : lvl === 'bad' ? '🔴' : '⚪';

function normalize(q) {
  let s = String(q || '').toLowerCase().replace(/[’']/g, '').replace(/[^a-z0-9#.\-+ ]+/g, ' ');
  s = s.split(/\s+/).filter(Boolean).map(w => SYN[w] || w).join(' ');
  return ' ' + s + ' ';
}
function lev(a, b) {
  if (Math.abs(a.length - b.length) > 1) return 2;
  const m = a.length, n = b.length, d = [];
  for (let i = 0; i <= m; i++) { d[i] = [i]; }
  for (let j = 1; j <= n; j++) d[0][j] = j;
  for (let i = 1; i <= m; i++) for (let j = 1; j <= n; j++)
    d[i][j] = Math.min(d[i - 1][j] + 1, d[i][j - 1] + 1, d[i - 1][j - 1] + (a[i - 1] === b[j - 1] ? 0 : 1));
  return d[m][n];
}
// keyword match: phrase substring, whole word, or 1-typo fuzzy for words >= 5 chars
function hit(s, key) {
  if (key.includes(' ')) return s.includes(' ' + key + ' ') || s.includes(' ' + key);
  if (s.includes(' ' + key + ' ')) return true;
  if (key.length >= 5) {
    for (const w of s.trim().split(' ')) if (w.length >= 5 && lev(w, key) <= 1) return true;
  }
  return false;
}
const any = (s, keys) => keys.some(k => hit(s, k));
const count = (s, keys) => keys.reduce((n, k) => n + (hit(s, k) ? 1 : 0), 0);

function findSensor(s) {
  // most specific first
  for (const id of ['motortemp', 'airtemp', 'humidity', 'pressure', 'current', 'sound', 'vibration', 'temperature'])
    if (any(s, SENSORS[id].keys)) return id;
  return null;
}
function findClass(s) {
  let best = null, bn = 0;
  for (const c of CLASS_KB) { const n = count(s, c.keys); if (n > bn) { bn = n; best = c; } }
  return best;
}
function findConcept(s) {
  let best = null, bn = 0;
  for (const [k, c] of Object.entries(CONCEPTS)) { const n = count(s, c.keys); if (n > bn) { bn = n; best = k; } }
  return best;
}

// ---------------------------------------------------------------- live readings
function lim(ctx) { return (ctx.info && ctx.info.limits) || { vib_watch_g: 0.2, vib_warn_g: 0.35, vib_crit_g: 0.6, air_watch_c: 45, air_warn_c: 55, air_crit_c: 65,
  motor_watch_c: 55, motor_warn_c: 70, motor_crit_c: 85, current_rated_a: 2, current_watch_x: 0.9, current_warn_x: 1.1, current_crit_x: 1.4,
  humid_watch_pct: 85, dew_margin_c: 2, sound_watch_idx: 55, sound_warn_idx: 75 }; }

function trendOf(ctx, key, secs = 60) {
  const h = ctx.hist && ctx.hist[key];
  if (!h || h.length < 8) return null;
  const pts = h.slice(-secs).map((v, i) => [i, v]).filter(p => isNum(p[1]));
  if (pts.length < 8) return null;
  const n = pts.length, mx = pts.reduce((a, p) => a + p[0], 0) / n, my = pts.reduce((a, p) => a + p[1], 0) / n;
  let sxy = 0, sxx = 0, mn = Infinity, mxv = -Infinity;
  for (const [x, y] of pts) { sxy += (x - mx) * (y - my); sxx += (x - mx) ** 2; mn = Math.min(mn, y); mxv = Math.max(mxv, y); }
  return { slopePerMin: sxx ? sxy / sxx * 60 : 0, min: mn, max: mxv, avg: my, n };
}
function trendWord(t, unit, eps) {
  if (!t) return '';
  const s = t.slopePerMin;
  const dir = Math.abs(s) < eps ? 'stable' : s > 0 ? 'rising' : 'falling';
  return `Last ${t.n} s: ${dir}${dir === 'stable' ? '' : ' (' + (s > 0 ? '+' : '') + s.toFixed(unit === 'g' ? 3 : 2) + ' ' + unit + '/min)'}, range ${t.min.toFixed(unit === 'g' ? 3 : 1)}-${t.max.toFixed(unit === 'g' ? 3 : 1)} ${unit}.`;
}

function sensorReport(ctx, id, detail) {
  const d = ctx.d || {}, L = lim(ctx), info = ctx.info || {}, pins = info.pins || {};
  const pin = SENSORS[id] && SENSORS[id].pin && pins[SENSORS[id].pin] ? `\nWiring: ${pins[SENSORS[id].pin]}.` : '';
  switch (id) {
    case 'vibration': {
      if (!d.mpu_online) return `${dot('bad')} **Vibration**: the MPU6050 is offline (${d.fault_mpu || 'no data'}). Check SDA GPIO8 / SCL GPIO9 and its 3.3 V supply.` + pin;
      const v = Number(d.vibration_rms_g), lvl = v > L.vib_warn_g ? 'bad' : v > L.vib_watch_g || Number(d.vib_z) > 3 ? 'watch' : 'ok';
      let t = `${dot(lvl)} **Vibration RMS ${f(v, 3, 'g')}** (z ${sgn(d.vib_z)} vs learned normal${isNum(d.vib_base_g) ? ' ' + f(d.vib_base_g, 3) + ' g' : ''}).`;
      t += `\nLimits: watch ${L.vib_watch_g} g, warning ${L.vib_warn_g} g, critical ${L.vib_crit_g} g. Crest factor ${f(d.vib_crest, 1)} (impacts > 5, smooth imbalance < 2).`;
      if (d.phys_vib_ready) t += `\nPhysics: ${sgn(d.phys_vib_resid_z)} sd vs what the motor load predicts${Number(d.phys_vib_resid_z) > 3 ? ' -> **more than load explains**' : ''}.`;
      t += `\nSensor trust ${d.trust_mpu}/100 (${d.fault_mpu}).`;
      if (detail) t += '\n' + trendWord(trendOf(ctx, 'vib'), 'g', 0.002) + pin;
      return t;
    }
    case 'airtemp': {
      if (!d.temp_online) return `${dot('bad')} **Air temperature**: the DHT22 is offline (${d.fault_temp || 'no data'}). Check data on GPIO5 with a 10 kOhm pull-up.` +
        (d.bmp_online ? `\nThe BMP280 enclosure temperature is ${f(d.bmp_temp_c, 1, 'C')}.` : '') + pin;
      const v = Number(d.temperature_c), lvl = v > L.air_warn_c ? 'bad' : v > L.air_watch_c ? 'watch' : 'ok';
      let t = `${dot(lvl)} **Air temperature ${f(v, 1, 'C')}**, slope ${f(d.temp_slope_c_per_min, 2)} C/min. Limits: watch ${L.air_watch_c} C, warning ${L.air_warn_c} C.`;
      if (detail) t += '\n' + trendWord(trendOf(ctx, 'air'), 'C', 0.05) + pin;
      return t;
    }
    case 'humidity': {
      if (!d.temp_online) return `${dot('bad')} **Humidity**: the DHT22 is offline, so humidity and dew point are unavailable.` + pin;
      const margin = Number(d.temperature_c) - Number(d.dew_point_c);
      const lvl = Number(d.humidity_pct) > L.humid_watch_pct || margin < L.dew_margin_c ? 'watch' : 'ok';
      return `${dot(lvl)} **Humidity ${f(d.humidity_pct, 1, '%RH')}**, dew point ${f(d.dew_point_c, 1, 'C')} (margin ${f(margin, 1, 'C')}). Condensation risk starts below a ${L.dew_margin_c} C margin or above ${L.humid_watch_pct} %RH.` + (detail ? pin : '');
    }
    case 'motortemp': {
      if (!d.ds18_online) return `${dot(d.ds18_seen ? 'bad' : 'none')} **Motor temperature**: DS18B20 ${d.ds18_seen ? 'was seen but is now offline' : 'not detected'} (${d.fault_ds18 || 'no data'}). Wire DQ to GPIO17 with a 4.7 kOhm pull-up to 3.3 V and VDD to 3.3 V.` + pin;
      const v = Number(d.motor_temp_c), lvl = v > L.motor_warn_c ? 'bad' : v > L.motor_watch_c || Number(d.therm_resid_c) > 6 ? 'watch' : 'ok';
      let t = `${dot(lvl)} **Motor temperature ${f(v, 1, 'C')}**, slope ${f(d.motor_temp_slope, 2)} C/min. Limits: watch ${L.motor_watch_c} C, warning ${L.motor_warn_c} C, critical ${L.motor_crit_c} C.`;
      if (isNum(d.motor_rise_c)) t += `\nRise over ambient ${f(d.motor_rise_c, 1, 'C')}` + (d.phys_therm_ready ? `, expected from current ${f(d.motor_rise_expected_c, 1, 'C')} -> residual ${sgn(d.therm_resid_c)} C${Number(d.therm_resid_c) > 6 ? ' (**unexplained heat**)' : ''}.` : ' (thermal model still learning).');
      if (detail) t += '\n' + trendWord(trendOf(ctx, 'motor'), 'C', 0.05) + pin;
      return t;
    }
    case 'sound': {
      const tr = Number(d.trust_sound);
      if (tr < 50) return `${dot('bad')} **Sound**: KY-038 signal not usable (${d.fault_sound}). Set the pot so the bias is ~1500-2500 ADC (now ${f(d.sound_bias, 0)}), power it from 3.3 V.` + pin;
      const cls = d.sound_cat || d.sound_class || '--';
      const external = ['MUSIC', 'SPEECH', 'ENVIRONMENT', 'IMPACT'].includes(cls);
      const bad = d.sound_cat !== undefined ? (d.sound_mech_confirmed || cls === 'MECHANICAL') : ['GRINDING', 'SQUEAL/FRICTION', 'LOW HUM', 'RATTLE/KNOCK'].includes(cls);
      let t = `${dot(d.sound_mech_confirmed ? 'bad' : bad ? 'watch' : cls === 'UNCERTAIN' ? 'watch' : 'ok')} **Sound: ${cls}**` +
        (d.sound_cat !== undefined ? ` (${d.sound_cat_conf}% confidence)` : '') + `. Level ${f(d.sound_level_db, 1, 'dB')}` +
        (isNum(d.sound_act_db) ? `, ${sgn(d.sound_act_db)} dB above the background` : '') + `, dominant frequency ${f(d.sound_peak_hz, 0, 'Hz')}.`;
      if (external) t += `\nThis is recognised as **${cls.toLowerCase()}**, not as a machine sound, so it is **ignored** for fault detection (no alert, not learned as normal).`;
      else if (cls === 'UNCERTAIN') t += '\nThe sound could not be classified with enough confidence, so it is **not** treated as a fault.';
      else if (d.sound_mech_confirmed) t += `\n**Mechanical sound pattern confirmed** (${d.sound_mech_votes}/6 windows). A fault alert is raised only if vibration or motor current confirms it.`;
      else if (cls === 'MECHANICAL') t += `\nPossible mechanical sound (${d.sound_mech_votes}/6 windows) - waiting for 4 of 6 to confirm.`;
      if (d.sound_stats) t += `\nSince boot the old spectral rule flagged ${d.sound_stats.legacy_flagged_s} s as abnormal; ${d.sound_stats.legacy_suppressed_s} s of that were recognised as non-mechanical and suppressed.`;
      if (d.sound_fft_baseline_ready) t += `\nFFT z-scores: level ${sgn(d.sound_z)}, 1-4 kHz ${sgn(d.sound_z_hf)}, 60-500 Hz ${sgn(d.sound_z_lf)}; persistent ${d.sound_persist}/5 s. Dominant tone ${f(d.sound_peak_hz, 0, 'Hz')} (${f(d.sound_tonal_db, 1)} dB above floor).`;
      else t += `\nThe FFT baseline is still learning (${d.sound_baseline_n || 0}/60 s).`;
      t += `\nTaps/impacts rejected so far: ${d.sound_impulses_rejected} (rate ${f(d.sound_impulse_rate, 1)}/s).`;
      if (Number(d.sound_test) > 0) t += '\n⚠ An acoustic self-test signal is currently being injected.';
      if (detail) t += pin;
      return t;
    }
    case 'current': {
      if (!d.current_online) return `${dot(d.current_fitted ? 'bad' : 'none')} **Motor current**: sensor ${d.current_fitted ? 'fault' : 'not detected'} (${d.fault_current}). The dashboard shows a demo load of ${f(d.current_sim_a, 2, 'A')} meanwhile.\nWire the sensor output through a 10k/20k divider to GPIO1 with a 100 kOhm pull-down, then run "zero current" with the motor off.` + pin;
      const r = L.current_rated_a, v = Number(d.current_a), x = v / r;
      const lvl = x > L.current_warn_x ? 'bad' : x > L.current_watch_x || Number(d.current_z) > 3 ? 'watch' : 'ok';
      let t = `${dot(lvl)} **Motor current ${f(v, 2, 'A')}** (${(x * 100).toFixed(0)} % of rated ${r} A), motor ${d.motor_running ? 'RUNNING' : 'IDLE'}. Peak ${f(d.current_peak_a, 2, 'A')}, ripple ${f(d.current_ripple_pct, 0)} %, z ${sgn(d.current_z)} vs normal` +
        (isNum(d.cur_base_a) ? ` ${f(d.cur_base_a, 2)} A` : '') + `.\nLimits: watch ${(L.current_watch_x * r).toFixed(2)} A, warning ${(L.current_warn_x * r).toFixed(2)} A, critical ${(L.current_crit_x * r).toFixed(2)} A.`;
      if (detail) t += '\n' + trendWord(trendOf(ctx, 'cur'), 'A', 0.02) + pin;
      return t;
    }
    case 'pressure': {
      if (!d.bmp_online) return `${dot(d.bmp_seen ? 'bad' : 'none')} **BMP280**: ${d.bmp_seen ? 'offline' : 'not detected at 0x76/0x77'} (${d.fault_bmp}). Wire SDA GPIO8 / SCL GPIO9, SDO to GND (0x76), CSB to 3.3 V.` + pin;
      return `${dot('ok')} **Pressure ${f(d.pressure_hpa, 2, 'hPa')}**, enclosure ${f(d.bmp_temp_c, 1, 'C')}, relative height ${f(d.altitude_rel_m, 2, 'm')}, vertical speed ${f(d.vertical_speed_ms, 2, 'm/s')}. Temperature vote: ${d.temp_vote}.` + (detail ? pin : '');
    }
    case 'temperature': {
      return [sensorReport(ctx, 'airtemp', false), sensorReport(ctx, 'motortemp', false), d.bmp_online ? `🌡 Enclosure (BMP280) ${f(d.bmp_temp_c, 1, 'C')}.` : ''].filter(Boolean).join('\n\n');
    }
  }
  return '';
}

function allSensors(ctx) {
  const d = ctx.d || {};
  const row = (ok, name, val) => `${ok === true ? '🟢' : ok === false ? '🔴' : '⚪'} ${name}: ${val}`;
  return '**All sensors**\n' + [
    row(d.mpu_online, 'Vibration (MPU6050)', d.mpu_online ? f(d.vibration_rms_g, 3, 'g') + ' · z ' + sgn(d.vib_z) : 'offline'),
    row(d.temp_online, 'Air temp / humidity (DHT22)', d.temp_online ? f(d.temperature_c, 1, 'C') + ' · ' + f(d.humidity_pct, 0, '%RH') : 'offline'),
    row(d.ds18_online ? true : d.ds18_seen ? false : null, 'Motor temp (DS18B20)', d.ds18_online ? f(d.motor_temp_c, 1, 'C') : d.fault_ds18 || 'not fitted'),
    row(Number(d.trust_sound) >= 50, 'Sound (KY-038)', (d.sound_cat || d.sound_class || '--') + (d.sound_cat !== undefined ? ' ' + d.sound_cat_conf + '%' : '') + ' · ' + f(d.sound_level_db, 1, 'dB')),
    row(d.current_online ? true : d.current_fitted ? false : null, 'Motor current', d.current_online ? f(d.current_a, 2, 'A') + (d.motor_running ? ' running' : ' idle') : (d.fault_current || 'not fitted') + ' (demo ' + f(d.current_sim_a, 2, 'A') + ')'),
    row(d.bmp_online ? true : d.bmp_seen ? false : null, 'Pressure (BMP280)', d.bmp_online ? f(d.pressure_hpa, 1, 'hPa') : d.fault_bmp || 'not fitted'),
  ].join('\n') + '\n⚪ = optional sensor not fitted.';
}

function statusSummary(ctx, full) {
  const d = ctx.d;
  const st = d.health_status || 'LIMITED DATA';
  const lvl = st === 'NORMAL' ? 'ok' : st === 'WATCH' || st === 'LIMITED DATA' ? 'watch' : 'bad';
  let t = `${dot(lvl)} **Health ${f(d.health_score, 0)}/100 - ${st}**. ${d.health_message || ''}`;
  t += `\n🤖 AI: **${d.ai_unknown ? 'UNCLASSIFIED ANOMALY' : d.ai_class}** (${d.ai_confidence_pct}% confidence${d.ai_class !== 'NORMAL' ? ', ' + (d.ai_corroborated ? 'confirmed by ' + d.ai_evidence : 'not confirmed by a second sensor') : ''}).`;
  t += `\n🔎 Cross-check: ${d.xc_verdict} (fusion confidence ${d.confidence_pct}%).`;
  if (Number(d.alerts_active) > 0) t += `\n🚨 ${d.alerts_active} active alert(s), most severe: **${d.alert_severity} ${d.alert_title}**.`;
  else t += '\n✅ No active alerts.';
  if (d.demo_injection_active) t += `\n⚠ Demo scenario "${d.demo_scenario_name}" is active: the health gauge shows a synthetic response.`;
  if (full) {
    t += '\n\n' + allSensors(ctx);
    if (d.leading_risk) t += `\n\nLeading contributor: ${d.leading_risk}. ${d.insight_text || ''}`;
    if (Number(d.lifetrace_ref_runs) >= 20) t += `\nLifeTrace degradation ${f(d.degradation_pct, 0)} % (worst: ${d.degradation_worst}).`;
  }
  return t;
}

function activeAlerts(ctx) {
  const a = (ctx.alerts && ctx.alerts.alerts) || [];
  const order = { CRITICAL: 3, WARNING: 2, WATCH: 1, INFO: 0 };
  return a.filter(x => x.active).sort((x, y) => (order[y.severity] - order[x.severity]) || (y.id - x.id));
}
function alertText(al, long) {
  let t = `🚨 **Alert #${al.id} [${al.severity}] ${al.title}**${al.active ? '' : ' (resolved)'}`;
  if (al.ai) t += `\nAI: ${al.ai}`;
  t += `\nConfidence ${al.confidence_pct}%${al.xcheck ? ' · ' + al.xcheck : ''}`;
  const ab = (al.params || []).filter(p => p.abnormal);
  const show = long ? (al.params || []) : ab;
  if (show.length) t += '\n' + show.map(p => `${p.abnormal ? '▲' : '•'} ${p.name}: ${p.value} (normal ${p.normal})`).join('\n');
  t += `\n**Possible cause:** ${al.cause}\n**Action:** ${al.action}`;
  return t;
}

// ---------------------------------------------------------------- command parsing
const SND_TESTS = { off: 0, stop: 0, tap: 1, taps: 1, grinding: 2, grind: 2, squeal: 3, squeak: 3, hum: 4, rattle: 5, knock: 5, knocking: 5, music: 6, song: 6, speech: 7, speaking: 7, voice: 7, clapping: 8, clap: 8, environment: 9, noise: 9, bearing: 10 };
const PAGES = { overview: 1, sensors: 2, 'sensor suite': 2, lift: 3, 'motor status': 12, 'vibration motor': 12, motor: 4, trend: 5, trends: 5, crosscheck: 6, 'cross check': 6, scenario: 7, device: 8, extended: 9, fft: 10, spectrum: 10, acoustic: 10, ai: 11, diagnosis: 11 };

// Test-rig vibration motor (L298N). Starting it asks for confirmation; stopping never does.
function parseMotor(s) {
  if (!/\bmotor\b/.test(s) || /\b(temperature|temp|heat|hot|current|amps?|load|winding|overload|tft|screen|display|page)\b/.test(s)) return null;
  if (/^\s*(is|are|was|what|what is|how|does|do|why|when|which|show|tell)\b/.test(s.trim())) return null;   // a question, not an order
  if (/\b(emergency|e-stop|estop|kill)\b/.test(s)) return { cmds: ['motor stop'], text: 'Emergency stop: PWM set to 0 immediately, driver outputs off.' };
  if (/\b(off|stop|halt|disable|shut|switch off|turn off)\b/.test(s)) return { cmds: ['motor off'], text: 'Stopping the vibration motor (soft ramp-down, then the driver coasts).' };
  const cmds = [];
  if (/\b(reverse|rev|backward|backwards|anticlockwise|counter)\b/.test(s)) cmds.push('motor rev');
  else if (/\b(forward|fwd|clockwise)\b/.test(s)) cmds.push('motor fwd');
  const m = s.match(/\b(\d{1,3})\s*(%|percent)?/);
  const pct = m && Number(m[1]) <= 100 ? Number(m[1]) : null;
  if (pct !== null) cmds.push('motor ' + pct);
  const start = /\b(on|start|run|enable|spin|turn on|switch on|begin)\b/.test(s);
  if (start) cmds.push('motor on');
  if (!cmds.length) return null;                     // a question about the motor, not a command
  const parts = [];
  if (cmds.includes('motor rev')) parts.push('reverse direction');
  if (cmds.includes('motor fwd')) parts.push('forward direction');
  if (pct !== null) parts.push(`speed ${pct} %`);
  return { cmds, confirm: start, text: `Motor: ${[start ? 'start' : null, ...parts].filter(Boolean).join(', ')}.` +
    (start ? ' The rig will start vibrating; the monitoring should react to it like a real fault.' : pct !== null ? ' (Applies immediately if the motor is running.)' : '') };
}

function motorStatus(d) {
  if (!d || d.motor_on === undefined) return 'This firmware does not report a test motor.';
  const run = d.motor_on ? `**ON** - speed ${d.motor_speed_pct} %, PWM duty ${f(d.motor_duty_pct, 1)} %${d.motor_ramping ? ' (ramping to ' + f(d.motor_target_duty_pct, 0) + ' %)' : ''}, ${d.motor_dir}, running ${d.motor_run_s} s`
    : `**OFF** (speed set-point ${d.motor_speed_pct} %)`;
  return `🌀 Test motor ${run}.\nPWM ${Number(d.motor_pwm_hz) / 1000} kHz on GPIO21 via the L298N; ${d.motor_starts} start(s) since boot; auto-stop after ${d.motor_max_run_min} min.` +
    `\nCurrent: ${d.current_online ? f(d.current_a, 2, 'A') : 'N/A (current sensor not fitted)'} · vibration seen by the MPU6050: ${d.mpu_online ? f(d.vibration_rms_g, 3, 'g') : 'offline'}.`;
}

function parseCommand(s) {
  const mot = parseMotor(s);
  if (mot) return mot;
  const want = /\b(run|start|do|play|inject|simulate|show|switch|go|open|set|record|label|save|zero|re-zero|rezero|calibrate|reset|clear|stop|turn|demo|change)\b/.test(s);
  if (!want) return null;
  if (/(sound|acoustic|audio|mic).*(test|self)|self.?test|inject/.test(s) || (/\b(simulate|play)\b/.test(s) && Object.keys(SND_TESTS).some(k => s.includes(' ' + k)))) {
    if (/\b(stop|off|end|disable|cancel)\b/.test(s)) return { cmd: 'sndtest 0', text: 'Stopping the acoustic self-test.' };
    for (const [k, v] of Object.entries(SND_TESTS)) if (v && s.includes(' ' + k)) return { cmd: 'sndtest ' + v, text: `Injecting a synthetic **${k}** into the live microphone signal. Watch the Acoustics tab: the FFT, sound class and AI react within ~5 s. ${v >= 6 && v <= 9 ? 'This is an external sound: it should be classified as music, speech, impact or environment and must **not** raise a mechanical fault alert.' : 'Sound alone should stay unconfirmed (the AI needs vibration or current to confirm a fault).'} Say "stop sound test" to end it.` };
    return { cmd: null, text: 'Which sound? I can inject **tap, grinding, squeal, hum, rattle, bearing, music, speech, clapping or environment** (e.g. "run sound test grinding").', chips: ['Run sound test grinding', 'Run sound test tap', 'Stop sound test'] };
  }
  let m = s.match(/(tft|screen|display|page)\D{0,12}(\d{1,2})/);
  if (m && /tft|screen|display|page/.test(s)) { const p = Number(m[2]); if (p >= 1 && p <= 12) return { cmd: 'page ' + p, text: `Switching the TFT to page ${p}.` }; }
  if (/\b(tft|screen|display)\b/.test(s)) for (const [k, v] of Object.entries(PAGES)) if (s.includes(' ' + k + ' ')) return { cmd: 'page ' + v, text: `Switching the TFT to page ${v} (${k}).` };
  if (/\bdemo|scenario\b/.test(s)) {
    if (/\b(stop|off|end|live|exit|disable)\b/.test(s)) return { cmd: 'scenario 0', text: 'Back to live sensor mode (demo off).' };
    m = s.match(/(\d)/); if (m && Number(m[1]) <= 5) return { cmd: 'scenario ' + m[1], text: `Starting demo scenario ${m[1]}. This is a synthetic display response only; no real alerts are generated.`, confirm: true };
  }
  if (/\b(label|record|recording)\b/.test(s)) {
    if (/\b(stop|off|end|unlabel|none)\b/.test(s)) return { cmd: 'label -1', text: 'Training label cleared (unlabelled).' };
    m = s.match(/\b([0-7])\b/);
    let c = m ? Number(m[1]) : null;
    if (c === null) { const k = findClass(s); if (k) c = k.id; }
    if (c !== null) return { cmd: 'label ' + c, text: `Labelling live AI features as class ${c} (${CLASS_KB[c].name}). Download them from /features.csv (last 4 min) or use tools/collect_data.py. Make sure the machine is really in that condition.`, confirm: true };
  }
  if (/\b(zero|rezero|re-zero|calibrate)\b/.test(s) && /\b(current|amp|amps|acs)\b/.test(s)) return { cmd: 'czero', text: 'Current zero calibration (2 s). **The motor must be OFF.**', confirm: true };
  if (/\b(zero|rezero|re-zero|calibrate)\b/.test(s) && /\b(altitude|pressure|baro|bmp|height)\b/.test(s)) return { cmd: 'bzero', text: 'Barometric altitude re-zeroed.' };
  if (/\b(reset|clear|relearn)\b/.test(s) && /\b(baseline|baselines|learning|models?)\b/.test(s)) return { cmd: 'baseline', text: 'This erases all learned baselines, physics models and LifeTrace and relearns for ~60 s. **Only do it while the machine is healthy.**', confirm: true };
  if (/\bsave\b/.test(s)) return { cmd: 'save', text: 'Saving learned baselines and models to flash.' };
  return null;
}

// ---------------------------------------------------------------- main entry
function answer(question, ctx) {
  ctx.mem = ctx.mem || {};
  const mem = ctx.mem;
  const s = normalize(question);
  const d = ctx.d;
  const out = (text, chips, extra) => Object.assign({ text, chips: chips || [] }, extra || {});

  // pending confirmation
  if (mem.pending && s.trim().split(' ').length > 1 && parseCommand(s)) mem.pending = null;   // a new command replaces the question
  if (mem.pending) {
    const p = mem.pending; mem.pending = null;
    if (/\b(yes|yeah|yep|ok|okay|sure|confirm|do it|go ahead|proceed|y)\b/.test(s)) return out('Done: ' + p.text, p.cmds ? ['Motor status', 'Stop motor'] : [], { cmd: p.cmd, cmds: p.cmds });
    if (/\b(no|nope|cancel|stop|dont|n)\b/.test(s)) return out('Cancelled - nothing was sent to the device.', ['Status report']);
  }

  if (/^\s*(hi|hello|hey|hai|hii|namaste|good (morning|afternoon|evening)|greetings)\b/.test(s.trim()) && s.trim().split(' ').length <= 4)
    return out(`Hello! I'm the AeroShaft assistant, running offline in your browser on the ESP32's live data.${d ? '\n\n' + statusSummary(ctx, false) : '\nConnect to the device to see live data.'}`, ['Full report', 'All sensors', 'AI diagnosis', 'What can you do?']);
  if (/\b(thanks|thank you|great|awesome|nice|cool|perfect)\b/.test(s) && s.trim().split(' ').length <= 5) return out("You're welcome! Ask me anything about the lift, sensors, AI or alerts.", ['Status report']);
  if (/\b(bye|goodbye|see you)\b/.test(s)) return out('Goodbye! The device keeps monitoring and the alerts stay on the TFT and the dashboard.');
  if (/\b(help|what can you do|capabilit|commands|features|how to use|guide)\b/.test(s) && !findSensor(s))
    return out('I can:\n• **Report** live status, any sensor, trends, normal ranges and wiring ("motor temperature", "is vibration rising?", "normal current range", "where is DS18B20 connected")\n• **Explain** the AI diagnosis, confidence, every alert, causes and actions ("why this alert?", "what should I do?")\n• **Teach** the methods: FFT, tap rejection, baselines/z-scores, CM-SSD cross-check, physics models, LifeTrace, the neural network, training\n• **Run the test motor**: "start motor at 60%", "motor speed 30", "reverse motor", "stop motor", "motor status"\n• **Control** safe device functions: "run sound test grinding", "show page 11 on the TFT", "label 3", "zero current", "save models", "demo scenario 2"\n• Read answers aloud with 🔊', ['Full report', 'Run sound test grinding', 'How does the AI work?', 'Explain tap rejection']);

  // commands (work even when offline: they are queued by the page)
  const cmd = parseCommand(s);
  if (cmd) {
    if (!cmd.cmd && !cmd.cmds) return out(cmd.text, cmd.chips);
    if (cmd.confirm) { mem.pending = cmd; return out(cmd.text + '\n\nShall I send it to the device?', ['Yes', 'No'], { awaitingConfirm: true }); }
    if (cmd.cmds) return out(cmd.text, ['Motor status', 'Stop motor'], { cmds: cmd.cmds });
    return out(cmd.text, ['Status report', 'Stop sound test'], { cmd: cmd.cmd });
  }
  // motor status questions ("is the motor running?", "motor speed")
  if (/\bmotor\b/.test(s) && !/\b(temperature|temp|heat|hot|current|amps?|load|winding|overload|overheating|limit|forecast|when will|history|recommend|recommendations|mode)\b/.test(s)) {
    if (!d) return out('Not connected to the device, so I cannot read the motor state.');
    return out(motorStatus(d), d.motor_on ? ['Stop motor', 'Set motor speed to 80%', 'Vibration'] : ['Start motor at 50%', 'Vibration']);
  }

  const concept = findConcept(s), cls = findClass(s), sensor = findSensor(s);
  const asksExplain = /\b(what is|what are|explain|meaning|mean|define|how does|how do|how is|how are|tell me about|why)\b/.test(s);

  // knowledge that needs no live data
  if (/\b(train|retrain|training|dataset|data set|collect|collection|accuracy|accurate|reliable|how good|synthetic|real data)\b/.test(s)) {
    const acc = ctx.info && ctx.info.ai ? ` Current model: ${ctx.info.ai.model}.` : '';
    return out('**Training the on-device model**' + acc + '\n1. Record labelled features: `python tools/collect_data.py --port COM8 --label 0 --seconds 600 --out data/normal_1.csv` (or say "label 3" here and download /features.csv).\n2. Aim for ≥10 min NORMAL (idle and running, several loads) and ≥3 min per fault class, created safely on a test rig.\n3. `python tools/train_model.py --synthetic 400 --csv "data/*.csv"` prints accuracy and a confusion matrix and writes src/ai_model.h.\n4. `pio run -t upload` to deploy. Synthetic accuracy only shows the classes are separable; real accuracy needs real fault data.', ['How does the AI work?', 'Label 0 (normal)']);
  }
  if ((/\b(pin|pins|gpio|wire|wiring|wired|connect|connected to|connection|hookup|circuit)\b/.test(s) || /\bwhere\b.*\b(connected|plugged|attached|go)\b/.test(s)) && !/\b(online|offline|wifi|bluetooth|ble)\b/.test(s)) {
    const pins = (ctx.info && ctx.info.pins) || {};
    if (sensor && SENSORS[sensor].pin && pins[SENSORS[sensor].pin]) return out(`**${SENSORS[sensor].name}** wiring: ${pins[SENSORS[sensor].pin]}.`, ['All wiring']);
    const lines = Object.entries(pins).map(([k, v]) => `• ${k.toUpperCase()}: ${v}`);
    return out('**Wiring**\n' + (lines.length ? lines.join('\n') : '• MPU6050 + BMP280: I2C SDA 8 / SCL 9 (0x68 / 0x76)\n• DHT22: GPIO5\n• DS18B20: GPIO17 + 4.7k pull-up\n• KY-038: GPIO2\n• Current: GPIO1 via divider + 100k pull-down') + '\nMPU6050 (0x68/0x69) and BMP280 (0x76/0x77) never share an address, so they coexist on one bus.');
  }
  if (concept === 'safety' || /\b(is it safe|safe to)\b/.test(s)) {
    const base = CONCEPTS.safety.text;
    return out(d ? base + '\n\n' + statusSummary(ctx, false) : base);
  }

  // class / concept explanations
  // live yes/no question about a fault ("is the motor overheating?")
  const CLASS_SENSOR = { 1: 'vibration', 2: 'sound', 3: 'current', 4: 'current', 5: 'motortemp', 6: 'vibration', 7: 'sound' };
  if (cls && cls.id !== 0 && d && /^\s*(is|are|any|do|does|did|check|has|have)\b/.test(s.trim()) && !/\b(what is|explain)\b/.test(s)) {
    mem.topic = { type: 'class', id: cls.id };
    const pr = Number((d.ai_probs || [])[cls.id]) || 0, now = d.ai_class === cls.name;
    const rep = sensorReport(ctx, CLASS_SENSOR[cls.id], false);
    const sensorAbnormal = /^(🔴|🟡)/u.test(rep);          // the related reading itself is outside normal
    const verdict = now ? `**Yes - the AI currently reports ${cls.name}** (${d.ai_confidence_pct}% confidence, ${d.ai_corroborated ? 'confirmed by ' + d.ai_evidence : 'not yet confirmed by a second sensor'}).`
      : pr >= 30 ? `**Possibly** - ${cls.name} has ${pr.toFixed(0)}% probability right now, but the stable diagnosis is ${d.ai_class}.`
      : sensorAbnormal ? `**The reading is abnormal, but not because of ${cls.name.toLowerCase()}** - the AI gives that only ${pr.toFixed(0)}% and attributes the pattern to **${d.ai_class}**${d.ai_class !== 'NORMAL' ? ' (' + d.ai_confidence_pct + '% confidence)' : ''}.`
      : `**No** - ${cls.name} has only ${pr.toFixed(0)}% probability; the current diagnosis is **${d.ai_class}**.`;
    const other = !now && sensorAbnormal ? CLASS_KB.find(x => x.name === d.ai_class) : null;
    return out(verdict + '\n\n' + rep + (now ? `\n\n**Action:** ${cls.action}` : other && other.id ? `\n\n**Action (${other.name}):** ${other.action}` : ''),
      ['What is ' + cls.name.split(' /')[0].toLowerCase() + '?', 'AI diagnosis']);
  }
  if (cls && cls.id !== 0 && (asksExplain || !sensor)) {
    mem.topic = { type: 'class', id: cls.id };
    const now = d && d.ai_class === cls.name ? `\n\n➡ The AI currently reports this (${d.ai_confidence_pct}% confidence${d.ai_corroborated ? ', confirmed' : ', unconfirmed'}).` : d ? `\n\nRight now the AI gives it ${f((d.ai_probs || [])[cls.id], 0)}% probability.` : '';
    return out(`**${cls.name}**\n${cls.what}\n• Detected from: ${cls.sensors}\n• Typical cause: ${cls.cause}\n• Action: ${cls.action}${now}`, ['AI diagnosis', 'What should I do?']);
  }
  if (concept && concept !== 'safety' && (asksExplain || !sensor) && !(concept === 'confidence' && !asksExplain && d)) {
    mem.topic = { type: 'concept', id: concept };
    const live = d && concept === 'confidence' ? `Now: AI confidence **${d.ai_confidence_pct}%** (model ${f(Math.max(...(d.ai_probs || [0])), 0)}%, ${d.ai_votes}/8 votes${d.ai_class !== 'NORMAL' ? ', ' + (d.ai_corroborated ? 'confirmed' : 'unconfirmed x0.6') : ''}), sensor-fusion confidence **${d.confidence_pct}%**.\n` : '';
    return out(live + CONCEPTS[concept].text, concept === 'fft' ? ['Sound reading', 'Run sound test squeal'] : ['Status report', 'AI diagnosis']);
  }

  if (!d) return out('I am not connected to the device yet. Join the Wi-Fi **KONE-AeroShaft-AP** (password 12345678) and open http://192.168.4.1, or set the device address at the top and press Connect.\nI can still explain the methods, faults, wiring and training - just ask.', ['How does the AI work?', 'Explain tap rejection', 'Wiring']);

  // follow-ups on the last topic
  const followWhy = /^\s*(why|how come|reason|cause)\b/.test(s.trim()) || /\b(why is that|what caused|cause of|reason for)\b/.test(s);
  const followDo = /\b(what (should|do|can) i do|what now|how (to|do i) fix|fix it|recommend|action|next step|what to do|maintenance|repair|solve)\b/.test(s);
  const maintPlanQ = /\bmaintenance (recommend|plan|schedule|needed|required)\b|\brecommend\w* (for )?maintenance\b|\bwhat maintenance\b|\bservice needed\b/.test(s);
  if ((followWhy || followDo) && !sensor && !maintPlanQ) {
    const al = activeAlerts(ctx)[0];
    if (al) return out(followWhy ? `**Why:** ${al.cause}\nEvidence:\n${(al.params || []).filter(p => p.abnormal).map(p => `▲ ${p.name} ${p.value} (normal ${p.normal})`).join('\n') || '• see the alert parameters'}\n${al.ai ? 'AI: ' + al.ai : ''}` :
      `**Recommended action for "${al.title}":**\n${al.action}\n\nThen watch whether the alert resolves (it clears automatically 10 s after the condition ends).`, ['Explain this alert', 'Status report']);
    if (mem.topic && mem.topic.type === 'class') { const c = CLASS_KB[mem.topic.id]; return out(followWhy ? `**Typical cause of ${c.name}:** ${c.cause}` : `**Action for ${c.name}:** ${c.action}`); }
    return out(`There is nothing to fix right now. ${d.insight_title || ''}: ${d.insight_text || ''}\nRecommendation: ${d.health_status === 'NORMAL' ? 'continue normal monitoring; keep the sensors mounted rigidly.' : d.health_message}`, ['Status report', 'Sensor health']);
  }

  // operating mode / analytics context
  if (/\b(test mode|operating mode|mode|context|settling|learning baseline|is it learning)\b/.test(s) && !/\b(sound test|self.?test)\b/.test(s)) {
    return out(`⚙ Analytics context: **${d.op_ctx_name || 'IDLE'}**${d.ctx_settling ? ` - settling for ${d.ctx_settle_s} s after a motor change (no learning, only critical alerts)` : ''}.\n` +
      (d.test_mode ? 'The test motor is exciting the rig: its normal vibration and sound are learned per speed band and are **not reported as elevator faults**. Deviations from that healthy test signature are still detected and tagged 🧪 TEST.\n' : 'No commanded excitation: everything measured is treated as real machine behaviour.\n') +
      `Baselines for this context: ${d.ctx_baseline_ready ? 'ready' : 'learning (' + (d.ctx_vib_baseline_n || 0) + '/60 s)'}.`, ['Forecasts', 'Fault history']);
  }
  // time-to-limit forecasts
  if (/\b(forecast|forecasts|when will|time to limit|how long until|how long before|reach the limit|predicted|eta|before it fails|going to fail)\b/.test(s)) {
    const fs = d.forecasts || [];
    if (!fs.length) return out('This firmware does not report forecasts.');
    const lines = fs.map(fc => {
      if (fc.n < 90) return `• ${fc.name}: collecting data (${fc.n}/90 s)`;
      if (fc.valid && isNum(fc.eta_min)) return `• ${fc.name}: ${f(fc.value, fc.unit === 'g' ? 3 : 1)} ${fc.unit}, rising ${(+fc.slope_per_min).toFixed(3)} ${fc.unit}/min → **limit ${fc.limit} ${fc.unit} in ~${fc.eta_min < 120 ? fc.eta_min.toFixed(0) + ' min' : (fc.eta_min / 60).toFixed(1) + ' h'}** (R² ${f(fc.r2, 2)})`;
      return `• ${fc.name}: ${isNum(fc.value) ? f(fc.value, fc.unit === 'g' ? 3 : 1) + ' ' + fc.unit + ', ' : ''}no rising trend - no limit crossing predicted`;
    });
    return out('📈 **Time-to-limit forecasts** (trend over the last 5 min):\n' + lines.join('\n') +
      (Number(d.lifetrace_ref_runs) >= 20 ? `\n• LifeTrace wear: ${f(d.degradation_pct, 0)} %${isNum(d.runs_to_limit) ? ', ~' + f(d.runs_to_limit, 0) + ' runs to the alarm level' : ''}` : '') +
      '\nThese are trend extrapolations, not a remaining-useful-life estimate.', ['Maintenance recommendations', 'Fault history']);
  }
  // persistent fault / maintenance history
  if (/\b(fault history|fault log|history|maintenance log|maintenance history|past faults|previous faults|logbook|log book)\b/.test(s) && Array.isArray(ctx.history)) {
    const h = ctx.history.slice(-12).reverse();
    if (!h.length) return out(`The stored history is empty (${d.history_records || 0} records on the device).`);
    const t = r => r.epoch > 0 ? new Date(r.epoch * 1000).toLocaleString() : `boot #${r.boot} +${Math.floor(r.up / 60)} min`;
    return out(`🗂 **Fault & maintenance history** (${d.history_records} records stored on the ESP32, newest first):\n` +
      h.map(r => r.ev === 'MAINT' ? `🔧 ${t(r)} - maintenance: ${r.note}${r.by ? ' (' + r.by + ')' : ''}`
        : `${r.ev === 'RESOLVED' ? '✅' : r.test ? '🧪' : '🔴'} ${t(r)} - ${r.ev} #${r.id} ${r.title}${r.sev ? ' [' + r.sev + ']' : ''}${r.conf != null ? ' ' + r.conf + '%' : ''}`).join('\n'),
      ['Active alerts', 'Maintenance recommendations']);
  }
  if (maintPlanQ) {
    const act = activeAlerts(ctx), rec = [];
    for (const a of act) rec.push(`${a.test ? '🧪 TEST' : a.severity === 'CRITICAL' ? '🔴 IMMEDIATE' : a.severity === 'WARNING' ? '🟠 HIGH' : a.severity === 'WATCH' ? '🟡 MEDIUM' : 'ℹ INFO'}: ${a.title} - ${a.action}`);
    for (const fc of (d.forecasts || [])) if (fc.valid && isNum(fc.eta_min) && fc.eta_min <= 240) rec.push(`🔵 PLAN: ${fc.name} predicted to reach ${fc.limit} ${fc.unit} in ~${fc.eta_min.toFixed(0)} min - inspect before then.`);
    if (Number(d.lifetrace_ref_runs) >= 20 && Number(d.degradation_pct) >= 25) rec.push(`🔵 PLAN: gradual drift in ${d.degradation_worst} (${f(d.degradation_pct, 0)} %).`);
    return out('🛠 **Maintenance recommendations**\n' + (rec.length ? rec.join('\n') : '✅ No maintenance required now; continue routine inspections.'), ['Forecasts', 'Fault history']);
  }

  // alerts
  const alertNo = s.match(/(?:alerts?|#)\s*#?(\d{1,4})/);
  if (/\balerts\b/.test(s) || alertNo) {
    const list = (ctx.alerts && ctx.alerts.alerts) || [];
    if (alertNo) { const al = list.find(x => x.id === Number(alertNo[1])); if (al) { mem.topic = { type: 'alert', id: al.id }; return out(alertText(al, true), ['What should I do?', 'Why?']); } }
    const act = activeAlerts(ctx);
    if (/\b(history|past|previous|all|last|recent|log)\b/.test(s)) {
      if (!list.length) return out('No alerts have been raised since boot.');
      return out(`**Alert history** (${ctx.alerts.total} since boot, newest first):\n` + list.map(a => `${a.active ? '🔴' : '⚪'} #${a.id} ${a.severity} ${a.title} - ${a.active ? 'ACTIVE' : 'resolved'} (t+${a.t_start_s}s, ${a.confidence_pct}%)`).join('\n'), list.length ? ['Explain alert ' + list[0].id] : []);
    }
    if (!act.length) return out(`✅ No active alerts.${list.length ? ` ${ctx.alerts.total} raised since boot; the last was #${list[0].id} ${list[0].title}.` : ''}`, ['Alert history', 'Status report']);
    mem.topic = { type: 'alert', id: act[0].id };
    return out(act.map((a, i) => alertText(a, i === 0)).join('\n\n'), ['What should I do?', 'Why?', 'Alert history']);
  }

  // AI diagnosis
  if (/\b(ai|diagnosis|predict|fault|problem|wrong|anomaly|anomalies|detect|classif|class|classes|is everything|anything wrong|any fault)\b/.test(s) && !sensor) {
    mem.topic = { type: 'ai' };
    const p = (d.ai_probs || []).map((v, i) => [i, Number(v)]).sort((a, b) => b[1] - a[1]);
    const names = (ctx.info && ctx.info.ai && ctx.info.ai.classes) || CLASS_KB.map(c => c.name);
    let t = `🤖 **AI diagnosis: ${d.ai_unknown ? 'UNCLASSIFIED ANOMALY' : d.ai_class}** - ${d.ai_confidence_pct}% confidence, ${d.ai_votes}/8 votes${d.ai_class !== 'NORMAL' ? ', ' + (d.ai_corroborated ? '**confirmed** by ' + d.ai_evidence : '**unconfirmed** (needs a second sensor type)') : ''}.`;
    t += '\nTop probabilities now: ' + p.slice(0, 3).map(([i, v]) => `${names[i]} ${v.toFixed(0)}%`).join(', ') + '.';
    t += `\nEvidence from sensor types: ${d.ai_evidence}. Novelty ${f(d.ai_novelty, 1)} (healthy < ~5).`;
    const c = CLASS_KB.find(x => x.name === d.ai_class);
    if (c && c.id !== 0) t += `\n${c.what}\n**Action:** ${c.action}`;
    t += `\nModel: ${d.ai_model}, ${d.ai_infer_us} us per inference on the ESP32.`;
    return out(t, ['Why this confidence?', 'Show alerts', 'How does the AI work?']);
  }
  if (concept === 'confidence') return out(`AI confidence is **${d.ai_confidence_pct}%** and sensor-fusion confidence **${d.confidence_pct}%**.\n` + CONCEPTS.confidence.text, ['Sensor health']);

  // sensor health / trust
  if (/\b(offline|online|working|broken|faulty|health of sensors|sensors health|trust|which sensors|disconnected|not working|status of sensors|connected)\b/.test(s) || (/\bsensors\b/.test(s) && /\b(ok|health|status|check)\b/.test(s))) {
    const rows = [['MPU6050', d.trust_mpu, d.fault_mpu, true], ['DHT22', d.trust_temp, d.fault_temp, true], ['KY-038', d.trust_sound, d.fault_sound, true],
      ['Current', d.trust_current, d.fault_current, d.current_fitted ?? d.current_online], ['DS18B20', d.trust_ds18, d.fault_ds18, d.ds18_seen ?? d.ds18_online], ['BMP280', d.trust_bmp, d.fault_bmp, d.bmp_seen ?? d.bmp_online]];
    const t = rows.map(([n, tr, fl, fit]) => `${!fit ? '⚪' : tr >= 80 ? '🟢' : tr >= 50 ? '🟡' : '🔴'} ${n}: trust ${fit ? tr : '-'} (${fl})`).join('\n');
    const bad = rows.filter(r => r[3] && r[1] < 50).map(r => r[0]);
    return out(`**Sensor self-diagnostics (CM-SSD)**\n${t}\nCross-check verdict: **${d.xc_verdict}** - ${d.xc_detail}` + (bad.length ? `\n\nFix first: ${bad.join(', ')} (excluded from the health index and the AI until trusted again).` : ''), bad.length ? ['Wiring', 'Explain cross-check'] : ['Explain cross-check']);
  }

  // thresholds / normal ranges
  if (/\b(normal range|range|limit|limits|threshold|thresholds|safe value|maximum|max|allowed|acceptable|should be)\b/.test(s)) {
    const L = lim(ctx);
    const r = L.current_rated_a;
    const lines = {
      vibration: `Vibration RMS: watch > ${L.vib_watch_g} g, warning > ${L.vib_warn_g} g, critical > ${L.vib_crit_g} g; learned normal ${isNum(d.vib_base_g) ? f(d.vib_base_g, 3) + ' ± ' + f(3 * d.vib_base_sd, 3) + ' g' : 'still learning'}.`,
      airtemp: `Air temperature: watch > ${L.air_watch_c} C, warning > ${L.air_warn_c} C, critical > ${L.air_crit_c} C.`,
      humidity: `Humidity: watch > ${L.humid_watch_pct} %RH or dew-point margin < ${L.dew_margin_c} C.`,
      motortemp: `Motor temperature: watch > ${L.motor_watch_c} C, warning > ${L.motor_warn_c} C, critical > ${L.motor_crit_c} C; unexplained heat > ${L.therm_resid_watch_c || 6} C over the I^2 model.`,
      current: `Motor current (rated ${r} A): watch > ${(L.current_watch_x * r).toFixed(2)} A, warning > ${(L.current_warn_x * r).toFixed(2)} A, critical > ${(L.current_crit_x * r).toFixed(2)} A${isNum(d.cur_base_a) ? `; learned normal ${f(d.cur_base_a, 2)} ± ${f(3 * d.cur_base_sd, 2)} A` : ''}.`,
      sound: `Sound: abnormal when the FFT z-score stays > 3 for 3 of 5 s (learned level ${isNum(d.sound_level_base_db) ? f(d.sound_level_base_db, 1) + ' dB' : 'learning'}); index watch > ${L.sound_watch_idx}, warning > ${L.sound_warn_idx} only with vibration/current support.`,
      pressure: 'Pressure is not a fault indicator here; it gives enclosure temperature (sensor voting) and cabin height/vertical speed.',
    };
    if (sensor && sensor !== 'temperature') return out('**Normal range** - ' + lines[sensor]);
    if (sensor === 'temperature') return out('**Normal ranges**\n• ' + lines.airtemp + '\n• ' + lines.motortemp);
    return out('**Normal ranges and limits**\n• ' + Object.values(lines).join('\n• '));
  }

  // trends
  if (/\b(trend|trends|rising|increasing|going up|falling|decreasing|going down|changing|last minute|history|over time|stable)\b/.test(s)) {
    const map = { vibration: ['vib', 'g', 0.002], airtemp: ['air', 'C', 0.05], temperature: ['air', 'C', 0.05], motortemp: ['motor', 'C', 0.05], current: ['cur', 'A', 0.02], sound: ['soundDb', 'dB', 0.3], humidity: ['hum', '%', 0.3], pressure: ['press', 'hPa', 0.05] };
    const ids = sensor ? [sensor] : ['vibration', 'airtemp', 'motortemp', 'current', 'sound'];
    const lines = ids.map(id => { const m = map[id]; const t = trendOf(ctx, m[0]); return t ? `• ${SENSORS[id].name}: ${trendWord(t, m[1], m[2])}` : `• ${SENSORS[id].name}: not enough data yet`; });
    const h = trendOf(ctx, 'health');
    if (!sensor && h) lines.push(`• Health index: ${trendWord(h, 'pts', 0.5)}`);
    return out('**Trends (browser history)**\n' + lines.join('\n'), ['Full report']);
  }

  // reports
  if (/\b(report|summary|summarize|summarise|overview|brief|everything|full)\b/.test(s)) return out(statusSummary(ctx, true), ['Trends', 'Show alerts', 'AI diagnosis']);
  if (/\b(all sensors|sensors|readings|values|measurements|data|live)\b/.test(s) && !sensor) return out(allSensors(ctx), ['Sensor health', 'Trends']);

  // single sensor
  if (sensor) {
    mem.topic = { type: 'sensor', id: sensor };
    return out(sensorReport(ctx, sensor, true), sensor === 'sound' ? ['Explain FFT', 'Run sound test grinding'] : ['Normal range', 'Is it rising?']);
  }

  // device / misc
  if (/\b(uptime|ip|firmware|version|heap|memory|wifi|bluetooth|ble|device|esp32|esp)\b/.test(s))
    return out(`**Device**: firmware ${d.firmware}, IP ${d.ip}, uptime ${Math.floor(d.uptime_s / 3600)}h ${Math.floor(d.uptime_s % 3600 / 60)}m, free heap ${d.heap_kb ?? '--'} KB.\nWi-Fi AP ${(ctx.info && ctx.info.ap) || 'KONE-AeroShaft-AP'} · BLE terminal ${d.ble_name} (${d.ble_connected ? 'linked' : 'advertising'}) · TFT page ${Number(d.tft_page) + 1}/${d.tft_page_count}.\nADC DMA ${d.adc_dma ? 'active' : 'polled'}, overflows ${d.adc_overflows ?? 0}, restarts ${d.adc_restarts ?? 0}.`, ['Sensor health']);
  if (/\b(lift|floor|cabin|car|position|door)\b/.test(s))
    return out(`🛗 Lift (simulation - no position sensor fitted): **${d.lift_state}**, floor ${d.floor === 0 ? 'G' : d.floor}, ${f(d.lift_position_m, 1, 'm')}, cycle ${f(d.lift_phase_pct, 0)} %.` + (d.bmp_online ? `\nBarometric height change ${f(d.altitude_rel_m, 2, 'm')}, vertical speed ${f(d.vertical_speed_ms, 2, 'm/s')}.` : ''));
  if (/\b(status|health|condition|how is|how are|ok|fine|state)\b/.test(s)) return out(statusSummary(ctx, false), ['Full report', 'AI diagnosis', 'Show alerts']);
  if (concept) return out(CONCEPTS[concept].text);
  if (cls) return out(`**${cls.name}**: ${cls.what}`);

  return out("I'm not sure I understood. Try one of these, or ask about a sensor, the AI, alerts, trends, limits, wiring or training.", ['Status report', 'All sensors', 'AI diagnosis', 'Show alerts', 'What can you do?']);
}

const api = { answer, normalize, parseCommand, CLASS_KB, CONCEPTS };
if (typeof module !== 'undefined' && module.exports) module.exports = api;
else root.AeroChat = api;
})(typeof window !== 'undefined' ? window : globalThis);
