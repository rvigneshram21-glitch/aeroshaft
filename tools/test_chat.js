// Offline test of the dashboard assistant (web/chat_engine.js).
// Run: node tools/test_chat.js   (fixtures: JSON captured from the device)
const fs = require('fs'), path = require('path');
const chat = require(path.join(__dirname, '..', 'web', 'chat_engine.js'));
const lines = fs.readFileSync(path.join(__dirname, 'sample_api_alerts.jsonl'), 'utf8').trim().split('\n');
const api = JSON.parse(lines[0]), alerts = JSON.parse(lines[1]);

// Variant with every sensor fitted and a confirmed fault, to cover all branches
const full = Object.assign({}, api, {
  current_online: true, current_fitted: true, current_a: 2.45, current_peak_a: 2.9, current_ripple_pct: 22, current_z: 6.1,
  motor_running: true, trust_current: 100, fault_current: 'OK', cur_base_a: 1.3, cur_base_sd: 0.05,
  ds18_online: true, ds18_seen: true, motor_temp_c: 63.4, motor_temp_slope: 1.8, trust_ds18: 100, fault_ds18: 'OK',
  motor_rise_c: 33, motor_rise_expected_c: 18, therm_resid_c: 15, phys_therm_ready: true, phys_vib_ready: true, phys_vib_resid_z: 1.2,
  bmp_online: true, bmp_seen: true, pressure_hpa: 1008.2, bmp_temp_c: 33.1, altitude_rel_m: 0.12, vertical_speed_ms: 0.01, trust_bmp: 100, fault_bmp: 'OK', temp_vote: 'AGREE',
  temp_online: true, temperature_c: 30.4, humidity_pct: 61, dew_point_c: 22.1, trust_temp: 100, fault_temp: 'OK',
  ai_class: 'FRICTION / BRAKE DRAG', ai_confidence_pct: 81, ai_corroborated: true, ai_evidence: 'SND CUR THERM', ai_votes: 7,
  ai_probs: [3, 1, 4, 85, 5, 1, 0, 1], health_status: 'WARNING', health_score: 61, alerts_active: 1,
  alert_title: 'FRICTION / BRAKE DRAG', alert_severity: 'WARNING',
  motor_on: true, motor_speed_pct: 60, motor_duty_pct: 70, motor_target_duty_pct: 70, motor_dir: 'FWD', motor_ramping: false, motor_pwm_hz: 24000,
  motor_pwm_ok: true, motor_run_s: 42, motor_starts: 3, motor_min_duty: 25, motor_max_run_min: 30, motor_source: 'web',
  op_ctx: 3, op_ctx_name: 'MOTOR TEST 51-75%', test_mode: true, ctx_settling: false, ctx_settle_s: 0, ctx_baseline_ready: true, ctx_vib_baseline_n: 140,
  ai_inferences: 900, time_synced: true, epoch: 1793700000, boot_count: 4, history_records: 3, history_ok: true,
  forecasts: [{ name: 'Motor temperature', unit: 'C', valid: true, value: 63.4, slope_per_min: 0.42, limit: 70, eta_min: 15.7, r2: 0.93, n: 300 },
    { name: 'Motor current', unit: 'A', valid: false, value: 2.45, slope_per_min: 0.001, limit: 2.2, eta_min: null, r2: 0.1, n: 300 },
    { name: 'Vibration RMS', unit: 'g', valid: false, value: 0.004, slope_per_min: 0, limit: 0.35, eta_min: null, r2: 0, n: 40 },
    { name: 'Air temperature', unit: 'C', valid: false, value: 30.4, slope_per_min: 0.0, limit: 55, eta_min: null, r2: 0, n: 300 }],
});
const historySample = [
  { seq: 1, ev: 'RAISED', epoch: 1793699000, boot: 4, up: 300, id: 2, sev: 'WARNING', title: 'FRICTION / BRAKE DRAG', test: false, conf: 81, params: 'Motor current 2.45 A (normal 1.15 - 1.45 A)' },
  { seq: 2, ev: 'MAINT', epoch: 1793699500, boot: 4, up: 800, id: 2, note: 'Adjusted brake air gap', by: 'Tech A' },
  { seq: 3, ev: 'RAISED', epoch: 0, boot: 3, up: 120, id: 1, sev: 'WATCH', title: '[TEST] BEARING WEAR / GRINDING ?', test: true, conf: 40 }];
const fullAlerts = { total: 2, active: 1, alerts: [
  { id: 2, active: true, severity: 'WARNING', title: 'FRICTION / BRAKE DRAG', ai: 'FRICTION / BRAKE DRAG p=85% votes 7/8', confidence_pct: 81,
    xcheck: 'CONFIRMED: SND CUR THERM', t_start_s: 300, t_last_s: 330, cause: 'Brake shoe not fully lifting.', action: 'Check brake air gap.',
    params: [{ name: 'Motor current', value: '2.45 A', normal: '1.15 - 1.45 A', abnormal: true }, { name: 'Vibration RMS', value: '0.004 g', normal: '< 0.033 g', abnormal: false }] },
  alerts.alerts[0]] };
const hist = { vib: [], air: [], motor: [], cur: [], soundDb: [], hum: [], press: [], health: [] };
for (let i = 0; i < 90; i++) { hist.vib.push(0.003 + i * 1e-5); hist.motor.push(50 + i * 0.05); hist.cur.push(2.4); hist.health.push(70 - i * 0.1); hist.air.push(30); hist.soundDb.push(14); }

const qs = ['hi', 'what can you do', 'status', 'give me a full report', 'all sensor values', 'vibration?', 'whats the temprature',
  'motor temperature', 'humidity', 'is the sound normal', 'current', 'pressure', 'which sensor is faulty', 'any fault?',
  'why this confidence', 'show alerts', 'alert history', 'explain alert 1', 'why?', 'what should I do', 'what is bearing wear',
  'explain fft', 'why did tapping the mic not trigger an alarm', 'how does the ai work', 'what is lifetrace', 'is vibration rising',
  'trends', 'normal range of current', 'limits', 'where is ds18b20 connected', 'wiring', 'how do I train the model', 'run sound test grinding', 'play music sound test', 'run sound test speech', 'run sound test clapping', 'run sound test bearing',
  'stop sound test', 'show page 11 on the tft', 'switch screen to spectrum', 'label 3', 'yes', 'zero the current sensor', 'no',
  'reset baselines', 'save models', 'demo scenario 2', 'stop demo', 'is it safe', 'device info', 'lift floor', 'brake drag', 'asdf qwerty',
  'thanks', 'vibraton level', 'motor status', 'is the motor running?', 'is motor on', 'start motor at 60%', 'yes', 'motor speed 30', 'set motor speed to 80%', 'reverse motor', 'stop motor', 'emergency stop motor', 'turn on the motor', 'no', 'show motor status page on tft', 'motor temperature', 'motor current', 'forecasts', 'when will the motor reach the limit', 'fault history', 'maintenance recommendations', 'operating mode', 'is it in test mode', 'is the motor overheating', 'explain cross check', 'what is a z score', 'how accurate is the model'];

let fails = 0;
for (const [label, d, al] of [['DEVICE (bench data)', api, alerts], ['FULLY WIRED (mock)', full, fullAlerts], ['OFFLINE', null, null]]) {
  console.log('\n==================== ' + label + ' ====================');
  const ctx = { d, alerts: al, hist, info: null, mem: {}, history: label === 'FULLY WIRED (mock)' ? historySample : [] };
  for (const q of (label === 'OFFLINE' ? ['status', 'explain fft', 'vibration', 'run sound test tap'] : qs)) {
    try {
      const r = chat.answer(q, ctx);
      if (!r || typeof r.text !== 'string' || !r.text.length || /undefined|NaN|\[object/.test(r.text)) { fails++; console.log('!! BAD OUTPUT for', q); }
      console.log(`\n> ${q}\n${r.text}${r.cmd ? '\n   [CMD -> ' + r.cmd + ']' : ''}${r.chips && r.chips.length ? '\n   chips: ' + r.chips.join(' | ') : ''}`);
    } catch (e) { fails++; console.log('!! EXCEPTION for', q, e.stack); }
  }
}
console.log('\nFAILURES:', fails);
process.exit(fails ? 1 : 0);
