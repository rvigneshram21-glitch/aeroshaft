%% AeroShaft AI - sound filtering and classification demo (offline MATLAB)
%
% Stand-alone demonstration of how the elevator monitor processes the
% KY-038 microphone signal. It does not talk to, modify or replace the
% ESP32-S3 firmware, its FFT, its AI model or the web dashboard: it only
% READS a copy of the deployed sound model (model/sound_model.h).
%
% Two separate things are shown, and kept apart on purpose:
%
%   A. NOISE FILTERING  - makes the signal cleaner. It decides nothing.
%        [FW]  = done by the firmware            [OFF] = offline extra only
%        [HW]  = hardware recommendation (analog filter before the ADC)
%      A1 [HW]  anti-alias low-pass 3.6 kHz (the KY-038 has none -> aliasing)
%      A2 [FW]  single-sample glitch removal (despike)
%      A3 [FW]  DC / sub-62.5 Hz removal (frame mean removal + FFT bins 0-1 ignored)
%      A4 [FW]  impact rejection: frames with taps, claps, knocks, EMI bursts
%               or clipping are excluded from every spectrum
%      A5 [OFF] spectral-subtraction noise reduction (learned background)
%      A6 [FW]  Hann window + Welch averaging (cleaner spectrum estimate)
%
%   B. SOUND CLASSIFICATION - decides WHAT the sound is. Runs on the
%      device-equivalent signal (A2-A4, A6), never on the A5 output.
%      22 features/s -> deployed 22-32-6 MLP -> UNCERTAIN if p < 0.55
%      -> 4-of-6 vote -> MECHANICAL CONFIRMED with hysteresis.
%      On the device a confirmed mechanical sound becomes a fault alert only
%      when vibration (MPU6050) or motor current (ACS712) agrees.
%
% Requirements: MATLAB R2021a+ with Signal Processing Toolbox.
% Run: open this folder in MATLAB and run aeroshaft_sound_demo
% Figures are written to ./figures, a text summary to ./results.

clearvars; close all; clc;

%% ---------------- configuration ----------------
cfg.source        = 'scenario';   % 'scenario' | 'file' | 'mic' | a library name, e.g. 'mech_bearing'
cfg.file          = '';           % audio file for cfg.source = 'file' (any rate, mono/stereo)
cfg.micSeconds    = 15;           % recording length for cfg.source = 'mic'
cfg.deviceEffects = true;         % add KY-038/ADC noise, display EMI bursts, glitches
cfg.fgCounts      = 40;           % loudness of a loaded/recorded sound in ADC counts RMS
cfg.focus         = [];           % [t0 t1] s for the spectra / envelope analysis; [] = auto
cfg.runLibrary    = true;         % classify every library signal (Figure 7)
cfg.play          = false;        % play original and filtered audio
cfg.saveFigures   = true;

here = fileparts(mfilename('fullpath'));
if isempty(here), here = pwd; end
addpath(here);
figDir = fullfile(here, 'figures'); resDir = fullfile(here, 'results'); sigDir = fullfile(here, 'test_signals');
if ~exist(figDir, 'dir'), mkdir(figDir); end
if ~exist(resDir, 'dir'), mkdir(resDir); end
if batchStartupOptionUsed, set(groot, 'defaultFigureVisible', 'off'); end
assert(license('test', 'Signal_Toolbox') == 1, 'This demo needs the Signal Processing Toolbox.');

FS_SRC = 16000;                  % acoustic source rate (content up to 8 kHz)
FS = 8000;                       % ESP32 ADC rate per channel
NAMES = {'NORMAL ELEVATOR','MECHANICAL','MUSIC','SPEECH','ENVIRONMENT','IMPACT','UNCERTAIN'};
CCOL = [0.20 0.65 0.30; 0.85 0.15 0.15; 0.55 0.35 0.80; 0.15 0.50 0.85; 0.55 0.55 0.55; 0.95 0.60 0.10; 0.85 0.85 0.85];

% Frequency ranges of the abnormal mechanical sounds the classifier was trained on
% (tools/build_sound_dataset.py). They describe the training generators, not a
% standard: real machines differ with speed, size and mounting.
MECH_BANDS = { ...
    'Healthy drive hum (2x line + harmonics)',  90,  420, [0.20 0.65 0.30]
    'Gear mesh / rubbing tones',               300, 1200, [0.95 0.60 0.10]
    'Squeal / friction (tonal)',               900, 3500, [0.55 0.35 0.80]
    'Grinding / rub (broadband)',             1200, 3950, [0.85 0.45 0.15]
    'Bearing-defect resonance',               1800, 3800, [0.85 0.15 0.15]};

M = load_sound_model(fullfile(here, 'model', 'sound_model.h'));
fprintf('Deployed sound model: %s\n\n', M.info);

%% ---------------- 1. load, record or generate the sound ----------------
segments = {};
switch cfg.source
    case 'file'
        [y, sr] = audioread(cfg.file); y = mean(y, 2);
        x16 = resample(y, FS_SRC, sr); x16 = cfg.fgCounts*x16/(std(x16) + 1e-12);
        [~, fnm, fext] = fileparts(cfg.file); label = ['file ' fnm fext];
    case 'mic'
        rec = audiorecorder(FS_SRC, 16, 1);
        fprintf('Recording %d s from the default microphone...\n', cfg.micSeconds);
        recordblocking(rec, cfg.micSeconds);
        y = getaudiodata(rec); x16 = cfg.fgCounts*(y - mean(y))/(std(y) + 1e-12);
        label = 'microphone recording';
    otherwise
        fprintf('Generating test signals in %s ...\n', sigDir);
        LIB = make_test_signals(sigDir, FS_SRC, 7);
        if strcmp(cfg.source, 'scenario'), key = 'scenario_mixed'; else, key = cfg.source; end
        x16 = LIB.(key).x;
        if isfield(LIB.(key), 'segments'), segments = LIB.(key).segments; end
        label = strrep(key, '_', ' ');
end
x16 = x16(:);
if isempty(cfg.focus)                 % scenario: look at the developed bearing fault
    if strcmp(cfg.source, 'scenario'), cfg.focus = [52 62]; else, cfg.focus = [0 numel(x16)/FS_SRC]; end
end

%% ---------------- 2. what the ESP32 records ----------------
% The KY-038 + ESP32 has NO anti-alias filter: sampling at 8 kHz simply keeps
% every second 16 kHz sample, so 4-8 kHz content folds into 0-4 kHz.
x8_device = x16(1:2:end);
rng(11);
raw = ky038_capture(x8_device, FS, struct('enable', cfg.deviceEffects));
t = (0:numel(raw)-1)'/FS;
orig = raw - median(raw);                         % original signal (ADC counts, AC part)

%% ---------------- A. noise-filtering chain ----------------
% A1 [HW] anti-alias filter: what an analog low-pass before the ADC would do
aaFir = fir1(160, 3600/(FS_SRC/2), kaiser(161, 8));
x8_aa = filtfilt(aaFir, 1, x16); x8_aa = x8_aa(1:2:end);

% A2-A4 [FW] firmware front end (despike, DC removal, impact rejection, Welch)
R = afe_process(raw);
despiked = R.despiked - median(R.despiked);

% A3 [FW-equivalent] the firmware removes each frame's mean and ignores FFT
% bins 0-1 (< 62.5 Hz). As a continuous filter that is a 62.5 Hz high-pass:
[z, p, k] = butter(4, 62.5/(FS/2), 'high'); [hpSos, hpG] = zp2sos(z, p, k);
hp = filtfilt(hpSos, hpG, despiked);

% A4 [FW] impact rejection as a time mask (the firmware drops these frames from
% the spectra; here they are muted with 2 ms ramps so the effect can be heard)
nFr = numel(R.frameReject);
mask = ones(size(hp));
for f = find(R.frameReject > 0)'
    mask((f-1)*256 + (1:256)) = 0;
end
ramp = round(0.002*FS); mask = movmean(mask, 2*ramp + 1);
gated = hp.*mask;

% A5 [OFF] spectral subtraction. Background noise spectrum = mean of the 20 %
% quietest STFT frames (the device also learns its background from the
% quietest periods: "fast down, slow up"). Gain per bin and frame:
%   G = sqrt( max(1 - alpha*Pn/Py, beta^2) ),  alpha = 2 (over-subtraction), beta = 0.1 (floor)
win = hann(256, 'periodic'); ov = 128;
[Sx, fS, tS] = stft(gated, FS, 'Window', win, 'OverlapLength', ov, 'FFTLength', 256, 'FrequencyRange', 'onesided');
Py = abs(Sx).^2;
fe = sum(Py, 1); live = fe > 1e-6*max(fe);
q = sort(fe(live)); thr = q(max(1, round(0.2*numel(q))));
Pn = mean(Py(:, live & fe <= thr), 2);
alpha = 2; beta = 0.1;
G = sqrt(max(1 - alpha*Pn./max(Py, eps), beta^2));
G = movmean(G, 3, 2);                             % 3-frame smoothing against "musical noise"
filtered = istft(Sx.*G, FS, 'Window', win, 'OverlapLength', ov, 'FFTLength', 256, 'FrequencyRange', 'onesided');
filtered = real(filtered(:)); filtered(end+1:numel(gated)) = 0; filtered = filtered(1:numel(gated));

fprintf('Filtering summary (%s, %.0f s):\n', label, numel(raw)/FS);
fprintf('  A2 despike     : %d single-sample glitches removed\n', sum(R.frameSpikes));
fprintf('  A4 impacts     : %d of %d frames rejected (clipped %d, onset %d, energy jump %d, ring-down %d)\n', ...
    sum(R.frameReject > 0), nFr, sum(R.frameReject == 1), sum(R.frameReject == 2), sum(R.frameReject == 3), sum(R.frameReject == 4));
fprintf('  A5 noise floor : background estimated from %d quiet STFT frames\n', sum(live & fe <= thr));
fprintf('  A5 removed     : %.1f dB of the signal energy was background noise\n\n', -10*log10(1 - min(0.999, sum((gated - filtered).^2)/sum(gated.^2))));

if cfg.play
    soundsc(orig, FS); pause(numel(orig)/FS + 0.5); soundsc(filtered, FS);
end

%% ---------------- B. classification (device-equivalent path) ----------------
C = aeroshaft_sound_classifier(R, M);
nW = numel(C.cat); tw = (0:nW-1)' + 0.5;

%% ---------------- Figure 1: waveforms ----------------
f1 = newFig('Name', 'Waveforms', 'Position', [40 40 1300 760]);
tl = tiledlayout(f1, 3, 1, 'TileSpacing', 'compact');
title(tl, sprintf('Waveforms - %s', label), 'FontWeight', 'bold');
ax1 = nexttile; plot(t, orig, 'Color', [0.3 0.3 0.3]); hold on;
shadeSegments(ax1, segments, NAMES, CCOL);
ylabel('ADC counts'); title('Original: what the ESP32 reads (bias removed) - EMI bursts, glitches, claps included');
ax2 = nexttile; plot(t, gated, 'Color', [0.10 0.45 0.75]); hold on;
rej = find(R.frameReject > 0);
yl = max(abs(orig))*[-1 1];
for f = rej', patch(ax2, ((f-1)*256 + [0 256 256 0])/FS, yl([1 1 2 2]), [1 0.5 0.4], 'EdgeColor', 'none', 'FaceAlpha', 0.25); end
ylim(ax2, yl); ylabel('ADC counts');
title('After firmware stages A2-A4: despiked, < 62.5 Hz removed, impact frames rejected (red)');
ax3 = nexttile; plot(t, filtered, 'Color', [0.15 0.55 0.25]); ylim(ax3, yl);
ylabel('ADC counts'); xlabel('Time (s)'); title('After offline spectral subtraction (A5): stationary background reduced');
linkaxes([ax1 ax2 ax3], 'x'); xlim(ax1, [0 t(end)]);
saveFig(f1, figDir, '1_waveforms', cfg);

%% ---------------- Figure 2: filter frequency responses ----------------
f2 = newFig('Name', 'Filter responses', 'Position', [60 60 1300 780]);
tl = tiledlayout(f2, 2, 3, 'TileSpacing', 'compact'); title(tl, 'Frequency response of each filtering stage', 'FontWeight', 'bold');
nexttile; [H, fH] = freqz(aaFir, 1, 4096, FS_SRC);
plot(fH, 20*log10(abs(H) + 1e-12), 'LineWidth', 1.3); grid on; xline(4000, 'r--', 'Nyquist of 8 kHz ADC');
ylim([-100 5]); xlabel('Hz'); ylabel('dB'); title('A1 [HW] anti-alias low-pass (FIR, 3.6 kHz)');
nexttile; [H, fH] = freqz(hpSos, 8192, FS); H = H*hpG;
semilogx(fH(2:end), 20*log10(abs(H(2:end)).^2 + 1e-12), 'LineWidth', 1.3); grid on;   % squared: filtfilt
xline(62.5, 'r--', '62.5 Hz'); xline(100, 'g--', '100 Hz hum kept'); ylim([-80 5]); xlim([5 4000]);
xlabel('Hz'); ylabel('dB'); title('A3 [FW-eq] high-pass 62.5 Hz (Butterworth, zero-phase)');
nexttile; Nw = 256; nf = 8192;
Wh = fftshift(abs(fft(hann(Nw, 'symmetric'), nf))); Wr = fftshift(abs(fft(ones(Nw, 1), nf)));
fb = (-nf/2:nf/2-1)'/nf*Nw;
plot(fb, 20*log10(Wr/max(Wr)), fb, 20*log10(Wh/max(Wh)), 'LineWidth', 1.2); grid on;
xlim([-12 12]); ylim([-100 5]); legend('rectangular', 'Hann (firmware)', 'Location', 'south');
xlabel('Frequency offset (FFT bins of 31.25 Hz)'); ylabel('dB'); title('A6 [FW] window: spectral leakage');
nexttile; fr = find(R.frameReject == 0, 40); fr = fr(fr <= nFr);
Pone = R.frameP(:, fr(min(end, 10))); Pavg = mean(R.frameP(:, fr), 2, 'omitnan');
plot(R.f, 10*log10(Pone + 1e-3), 'Color', [0.7 0.7 0.7]); hold on; plot(R.f, 10*log10(Pavg + 1e-3), 'k', 'LineWidth', 1.3);
grid on; xlabel('Hz'); ylabel('dB'); legend('one 32 ms frame', sprintf('Welch mean of %d frames', numel(fr)));
title('A6 [FW] Welch averaging: lower variance');
nexttile;
plot(fS, 20*log10(mean(G, 2)), 'LineWidth', 1.3); hold on; plot(fS, 20*log10(min(G, [], 2) + 1e-6), ':');
grid on; ylim([-25 2]); xlabel('Hz'); ylabel('Gain (dB)'); legend('mean gain', 'minimum (floor -20 dB)', 'Location', 'south');
title('A5 [OFF] spectral subtraction: data-adaptive gain');
nexttile; axis off;
text(0, 0.95, {'Non-linear stages (no frequency response):', '', ...
    '\bfA2 despike\rm - a lone sample far from both neighbours', '   (which agree) is replaced by their mean.', ...
    '   Removes ADC glitches without touching the spectrum.', '', ...
    '\bfA4 impact rejection\rm - a 32 ms frame is dropped when an', '   8 ms block is > 8x the background energy and > 4x the', ...
    '   previous block, when it clips, or when energy AND crest', '   factor jump; the next frame (ring-down) is dropped too.', ...
    '   Taps, claps, knocks and display EMI never reach the FFT.'}, 'VerticalAlignment', 'top', 'FontSize', 9);
saveFig(f2, figDir, '2_filter_responses', cfg);

%% ---------------- Figure 3: FFT spectra before / after ----------------
nF = floor(numel(orig)/256); tf0 = ((1:nF)' - 0.5)*256/FS;
inF = tf0 >= cfg.focus(1) & tf0 < cfg.focus(2);
useA = false(nF, 1); useA(1:nFr) = R.frameReject == 0;
[Pb, fb1] = welchFrames(orig, FS, inF);
[Pa, ~]  = welchFrames(filtered, FS, inF & useA);
f3 = newFig('Name', 'Spectra', 'Position', [80 80 1300 760]);
tl = tiledlayout(f3, 2, 1, 'TileSpacing', 'compact');
title(tl, sprintf('FFT spectrum %.0f-%.0f s (256-point Hann, 31.25 Hz bins - same as the firmware) before and after filtering', cfg.focus), 'FontWeight', 'bold');
pkB = plotSpectrum(nexttile, fb1, Pb, MECH_BANDS, 'Original (all frames, incl. impacts and EMI)');
pkA = plotSpectrum(nexttile, fb1, Pa, MECH_BANDS, 'Filtered (clean frames, background subtracted)');
saveFig(f3, figDir, '3_fft_spectra', cfg);
fprintf('Dominant frequency components (prominence >= 6 dB):\n');
fprintf('  original: %s\n', strjoin(compose('%.0f Hz', pkB), ', '));
fprintf('  filtered: %s\n\n', strjoin(compose('%.0f Hz', pkA), ', '));

%% ---------------- Figure 4: spectrograms ----------------
f4 = newFig('Name', 'Spectrograms', 'Position', [100 100 1300 760]);
tl = tiledlayout(f4, 2, 1, 'TileSpacing', 'compact'); title(tl, 'Spectrogram before and after filtering', 'FontWeight', 'bold');
specPlot(nexttile, orig, FS, 'Original', segments, NAMES);
specPlot(nexttile, filtered, FS, 'Filtered (A2-A5)', segments, NAMES);
saveFig(f4, figDir, '4_spectrograms', cfg);

%% ---------------- Figure 5: non-linear stages and aliasing close-up ----------------
f5 = newFig('Name', 'Despike, impact rejection, aliasing', 'Position', [120 120 1300 760]);
tl = tiledlayout(f5, 2, 2, 'TileSpacing', 'compact'); title(tl, 'What the non-linear firmware stages and the missing anti-alias filter do', 'FontWeight', 'bold');
nexttile; fe1 = arrayfun(@(f) std(raw((f-1)*256 + (1:256))), (1:nFr)');           % quietest frame with one glitch
cand = find(R.frameSpikes == 1 & R.frameReject == 0); [~, ci] = min(fe1(cand));
if isempty(cand), cand = find(R.frameSpikes > 0); ci = 1; end
if ~isempty(cand)
    i0 = (cand(ci)-1)*256; idx = i0 + (1:256); [~, j] = max(abs(raw(idx) - R.despiked(idx)));
    zz = max(1, j-20):min(256, j+20); tm = (zz - j)/FS*1000;
    plot(tm, raw(idx(zz)), 'r.-', tm, R.despiked(idx(zz)), 'b.-', 'MarkerSize', 10); grid on;
    legend('raw ADC', 'after despike'); title(sprintf('A2 glitch removal at t = %.3f s (one sample replaced)', (i0 + j)/FS));
end
xlabel('ms relative to the glitch'); ylabel('counts');
nexttile; im = find(R.frameReject == 2, 1);
if isempty(im), im = find(R.frameReject > 0, 1); end
if ~isempty(im)
    zz = max(1, (im-3)*256+1):min(numel(orig), (im+3)*256);
    plot(zz/FS, orig(zz), 'Color', [0.4 0.4 0.4]); hold on; plot(zz/FS, gated(zz), 'b');
    legend('original', 'after A2-A4'); title(sprintf('A4 impact rejection around t = %.2f s', im*256/FS));
end
grid on; xlabel('s'); ylabel('counts');
nexttile; codes = R.frameReject; tf = ((1:numel(codes))' - 0.5)*256/FS;
stairs(tf, codes, 'LineWidth', 1); yticks(0:4); yticklabels({'clean','clipped','onset','energy+crest','ring-down'});
grid on; xlabel('Time (s)'); title(sprintf('A4 per-frame decision: %d of %d frames rejected', sum(codes > 0), numel(codes)));
nexttile; [Pd, fd] = welchFrames(x8_device - mean(x8_device), FS, []); [Pq, ~] = welchFrames(x8_aa - mean(x8_aa), FS, []);
[P16, f16] = pwelch(x16, hann(512), 256, 512, FS_SRC);
plot(f16, 10*log10(P16*FS/256 + 1e-3), 'Color', [0.7 0.7 0.7]); hold on;
plot(fd, 10*log10(Pd + 1e-3), 'r', fd, 10*log10(Pq + 1e-3), 'b'); xline(4000, 'k--');
grid on; xlabel('Hz'); ylabel('dB'); xlim([0 8000]);
legend('acoustic source (16 kHz)', 'ESP32 today: no anti-alias (4-8 kHz folds down)', 'with A1 anti-alias filter', 'Location', 'southwest');
title('A1 aliasing: why an analog low-pass before the ADC helps');
saveFig(f5, figDir, '5_nonlinear_and_aliasing', cfg);

%% ---------------- Figure 8: envelope analysis (offline diagnostic) ----------------
% [OFF] Classic bearing diagnosis, NOT in the firmware: band-pass around the
% structural resonance, demodulate with the Hilbert envelope, then FFT the
% envelope. The impact repetition rate (the defect frequency) appears as a
% line with harmonics. The firmware's 31.25 Hz FFT bins cannot resolve it
% directly; it sees the same fault as regular onsets and 1-4 kHz energy.
seg8 = filtered(max(1, round(cfg.focus(1)*FS)+1):min(numel(filtered), round(cfg.focus(2)*FS)));
[bz, bp, bk] = butter(4, [2000 3900]/(FS/2), 'bandpass'); [bpSos, bpG] = zp2sos(bz, bp, bk);
band = filtfilt(bpSos, bpG, seg8);
env = abs(hilbert(band)); env = env - mean(env);
[Pe, fe] = pwelch(env, hann(FS), FS/2, 4*FS, FS);
sel = fe >= 20 & fe <= 600;
[~, ie] = max(Pe(sel)); fsel = fe(sel); fDef = fsel(ie);
f8 = newFig('Name', 'Envelope analysis', 'Position', [150 150 1300 700]);
tl = tiledlayout(f8, 2, 2, 'TileSpacing', 'compact');
title(tl, sprintf('[OFFLINE] Envelope analysis %.0f-%.0f s - finds the impact (defect) rate; not part of the firmware', cfg.focus), 'FontWeight', 'bold');
nexttile; [H, fH] = freqz(bpSos, 4096, FS); plot(fH, 20*log10(abs(H*bpG).^2 + 1e-12), 'LineWidth', 1.3);
grid on; ylim([-80 5]); xlabel('Hz'); ylabel('dB'); title('Band-pass 2-3.9 kHz (resonance band), zero-phase');
nexttile; tt8 = (0:numel(band)-1)'/FS + cfg.focus(1); zz = 1:min(numel(band), round(0.06*FS));
plot(tt8(zz), band(zz), 'Color', [0.6 0.6 0.6]); hold on; plot(tt8(zz), abs(hilbert(band(zz))), 'r', 'LineWidth', 1.2);
grid on; xlabel('s'); ylabel('counts'); legend('band-passed', 'Hilbert envelope'); title('60 ms of the resonance band and its envelope');
nexttile([1 2]); plot(fe(fe <= 600), 10*log10(Pe(fe <= 600) + 1e-9), 'k', 'LineWidth', 1.2); hold on;
for h = 1:4, xline(h*fDef, 'r--', sprintf('%dx %.1f Hz', h, h*fDef), 'LabelVerticalAlignment', 'bottom'); end
grid on; xlabel('Envelope frequency (Hz)'); ylabel('dB');
title(sprintf('Envelope spectrum: strongest line %.1f Hz (scenario generator: 118 Hz bearing-defect rate)', fDef));
saveFig(f8, figDir, '8_envelope_analysis', cfg);
fprintf('Envelope analysis (%.0f-%.0f s): strongest repetition rate %.1f Hz\n\n', cfg.focus, fDef);

%% ---------------- Figure 6: classification timeline ----------------
f6 = newFig('Name', 'Classification', 'Position', [140 140 1300 760]);
tl = tiledlayout(f6, 4, 1, 'TileSpacing', 'compact');
title(tl, {'Classification - deployed 22-32-6 MLP on the device-equivalent signal', ...
    'Filtering cleans the signal; this stage decides what the sound is'}, 'FontWeight', 'bold');
ax = nexttile; hold on;
if ~isempty(segments)
    for i = 1:size(segments, 1)
        c = classId(segments{i, 1}, NAMES);
        patch(ax, [segments{i,2} segments{i,3} segments{i,3} segments{i,2}], [0 0 1 1], CCOL(c, :), 'EdgeColor', 'w');
        lab = NAMES{c}; if c == 1, lab = 'normal'; end
        text(ax, mean([segments{i,2} segments{i,3}]), 0.5, lab, 'HorizontalAlignment', 'center', 'FontSize', 8, 'Color', 'w', 'FontWeight', 'bold');
    end
    title(ax, 'Ground truth (what was played)');
else
    title(ax, 'Ground truth unknown (file / microphone input)');
end
xlim(ax, [0 nW]); yticks(ax, []);
ax = nexttile; ar = area(ax, tw, C.probs, 'EdgeColor', 'none');
for i = 1:6, ar(i).FaceColor = CCOL(i, :); end
yline(ax, 0.55, 'k--', 'UNCERTAIN below 0.55'); xlim(ax, [0 nW]); ylim(ax, [0 1]);
ylabel(ax, 'p'); legend(ax, NAMES(1:6), 'Location', 'eastoutside', 'FontSize', 7); title(ax, 'MLP class probabilities per 1 s window (gate closed = quiet = NORMAL)');
ax = nexttile; hold on;
for w = 1:nW
    patch(ax, [w-1 w w w-1], [1 1 2 2], CCOL(C.rawCat(w), :), 'EdgeColor', 'none');
    patch(ax, [w-1 w w w-1], [0 0 1 1], CCOL(C.cat(w), :), 'EdgeColor', 'none');
end
xlim(ax, [0 nW]); yticks(ax, [0.5 1.5]); yticklabels(ax, {'stable (4 of 6 vote)', 'raw per second'});
title(ax, 'Decision: raw MLP class and stable class after the temporal vote (light grey = UNCERTAIN)');
ax = nexttile; stairs(ax, (0:nW)', [C.mechVotes; C.mechVotes(end)], 'k'); hold on;
bar(ax, tw, 6*C.mechConfirmed, 1, 'FaceColor', [0.85 0.15 0.15], 'FaceAlpha', 0.3, 'EdgeColor', 'none');
xlim(ax, [0 nW]); ylim(ax, [0 6.5]); yline(ax, 4, 'r--', 'enter 4/6'); yline(ax, 1, 'b--', 'leave <= 1/6');
ylabel(ax, 'mech votes'); xlabel(ax, 'Time (s)');
title(ax, 'MECHANICAL CONFIRMED (red) - on the device an alert also needs vibration or motor-current evidence');
saveFig(f6, figDir, '6_classification_timeline', cfg);

fprintf('Classification per segment (stable class, majority after the 4-of-6 vote):\n');
if ~isempty(segments)
    for i = 1:size(segments, 1)
        w = (segments{i,2} + 1):min(nW, segments{i,3});
        if isempty(w), continue; end
        cats = C.cat(w); mc = mode(cats);
        fprintf('  %5.0f-%-3.0f s  %-16s -> %-16s (%3.0f %% of windows)  mech confirmed %d s\n', segments{i,2}, segments{i,3}, ...
            NAMES{classId(segments{i,1}, NAMES)}, NAMES{mc}, 100*mean(cats == mc), sum(C.mechConfirmed(w)));
    end
else                                   % file / microphone: no ground truth, show time per class
    for c = 1:7
        if any(C.cat == c), fprintf('  %-16s %3d s\n', NAMES{c}, sum(C.cat == c)); end
    end
    fprintf('  MECHANICAL CONFIRMED for %d s of %d s\n', sum(C.mechConfirmed), nW);
end
fprintf('\n');

%% ---------------- Figure 7: test library - how the classes differ ----------------
if cfg.runLibrary && exist('LIB', 'var')
    nL = numel(LIB.names); FP = zeros(nL, 22); res = cell(nL, 6);
    for i = 1:nL
        s = LIB.(LIB.names{i});
        rng(20 + i); rr = ky038_capture(s.x(1:2:end), FS, struct('enable', cfg.deviceEffects));
        Ri = afe_process(rr); Ci = aeroshaft_sound_classifier(Ri, M);
        w = (s.lead + 1):numel(Ci.cat); wa = w(Ri.active(w) & Ri.cfValid(w));
        if isempty(wa), wa = w; end
        FP(i, :) = mean(Ri.feat(wa, :), 1);
        st = Ci.cat(w(5:end));                                   % after the vote has filled
        mc = mode(st);
        res(i, :) = {LIB.names{i}, s.truth, NAMES{mc}, 100*mean(st == mc), sum(Ci.mechConfirmed(w)), ...
            100*mean(Ci.rawCat(w) == 2)};
    end
    f7 = newFig('Name', 'Feature fingerprints', 'Position', [160 160 1300 800]);
    tl = tiledlayout(f7, 2, 2, 'TileSpacing', 'compact');
    title(tl, 'How mechanical faults differ from music, speech, environment and impacts (mean features of active windows)', 'FontWeight', 'bold');
    nexttile([1 2]); imagesc(FP(:, 2:9)'); colormap(gca, parula); cb = colorbar; cb.Label.String = 'dB relative to total energy';
    yticks(1:8); yticklabels({'62-125 Hz','125-250','250-500','500-1k','1k-1.5k','1.5k-2k','2k-3k','3k-4k'});
    xticks(1:nL); xticklabels(strrep(LIB.names, '_', ' ')); xtickangle(25);
    title('Spectral energy distribution (8 firmware bands)');
    nexttile; keyF = [12 13 14 15 19 20]; Z = (FP(:, keyF) - M.mean(keyF))./M.std(keyF);
    imagesc(Z'); colormap(gca, redblue()); clim([-2.5 2.5]); cb = colorbar; cb.Label.String = 'z vs training mean';
    yticks(1:numel(keyF)); yticklabels({'flatness (noise-like)','tonality','harmonic ratio','spectral flux (change)','onset rate','onset irregularity'});
    xticks(1:nL); xticklabels(strrep(LIB.names, '_', ' ')); xtickangle(25); title('Discriminating features');
    nexttile; hold on; axis off;
    text(0, 1, sprintf('%-16s %-16s -> %-16s %5s %6s', 'signal', 'truth', 'stable class', 'share', 'mech s'), 'FontName', 'Consolas', 'FontSize', 8.5, 'FontWeight', 'bold', 'Interpreter', 'none');
    for i = 1:nL
        ok = strcmp(res{i,2}, res{i,3}) || (strcmp(res{i,2}, 'MECHANICAL') && res{i,5} > 0);
        text(0, 1 - i*0.085, sprintf('%-16s %-16s -> %-16s %4.0f%% %5d', res{i,1}, res{i,2}, res{i,3}, res{i,4}, res{i,5}), ...
            'FontName', 'Consolas', 'FontSize', 8.5, 'Color', ifelse(ok, [0 0.45 0], [0.8 0 0]), 'Interpreter', 'none');
    end
    title('Result per test signal (green = expected, red = missed)');
    saveFig(f7, figDir, '7_library_fingerprints', cfg);
    fprintf('Test library (stable class after the vote, MECH confirmed seconds):\n');
    for i = 1:nL
        fprintf('  %-16s truth %-16s -> %-16s (%3.0f %%), mech confirmed %2d s, raw MECH windows %3.0f %%\n', res{i,:});
    end
    fid = fopen(fullfile(resDir, 'library_results.csv'), 'w');
    fprintf(fid, 'signal,truth,stable_class,share_pct,mech_confirmed_s,raw_mech_pct\n');
    for i = 1:nL, fprintf(fid, '%s,%s,%s,%.0f,%d,%.0f\n', res{i,:}); end
    fclose(fid);
end

%% ---------------- explanation printed with the results ----------------
fprintf(['\nHow the sound types are told apart (features the MLP uses):\n' ...
 '  MECHANICAL  steady or rotation-locked: periodic impacts (regular onset intervals), energy in\n' ...
 '              1-4 kHz resonances, harmonic/sideband structure; persists for many seconds.\n' ...
 '  MUSIC       strong harmonic series that changes every beat: high harmonic ratio + high\n' ...
 '              spectral flux, moving dominant frequency, rhythmic but varying.\n' ...
 '  SPEECH      syllable rhythm (3-6 Hz level changes), pitch 100-250 Hz with formants,\n' ...
 '              large level standard deviation, pauses.\n' ...
 '  ENVIRONMENT noise-like: high spectral flatness, little tonality, slow swells.\n' ...
 '  IMPACT      claps/knocks/taps: onsets with irregular spacing, high crest factor, few clean\n' ...
 '              frames (most are rejected by A4).\n' ...
 'Filtering (A1-A6) only makes these features more reliable. The decision is made by the\n' ...
 'classifier, then the vote, then (on the device) the vibration/current cross-check.\n']);
fprintf('\nFigures: %s\n', figDir);

%% =================== local functions ===================
function [P, f] = welchFrames(x, fs, use)
% 256-point Hann Welch spectrum over non-overlapping frames (firmware scaling)
N = 256; n = floor(numel(x)/N); w = 0.5 - 0.5*cos(2*pi*(0:N-1)'/(N-1)); nrm = 2/(N*sum(w.^2));
if isempty(use), use = true(n, 1); end
use = use(1:n); P = zeros(N/2, 1); c = 0;
for i = find(use(:))'
    s = x((i-1)*N + (1:N)); s = s(:) - mean(s); X = fft(s.*w); P = P + abs(X(1:N/2)).^2*nrm; c = c + 1;
end
P = P/max(c, 1); P(1:2) = NaN; f = (0:N/2-1)'*fs/N;
end

function pk = plotSpectrum(ax, f, P, bands, ttl)
L = 10*log10(P + 1e-3); hold(ax, 'on');
yl = [min(L(3:end)) - 5, max(L) + 12];
for i = 1:size(bands, 1)
    yy = yl(2) - (i - 1)*(yl(2) - yl(1))*0.055 - [0 (yl(2) - yl(1))*0.045];
    patch(ax, [bands{i,2} bands{i,3} bands{i,3} bands{i,2}], [yl(1) yl(1) yy(1) yy(1)], bands{i,4}, 'FaceAlpha', 0.07, 'EdgeColor', 'none');
    patch(ax, [bands{i,2} bands{i,3} bands{i,3} bands{i,2}], [yy(2) yy(2) yy(1) yy(1)], bands{i,4}, 'FaceAlpha', 0.6, 'EdgeColor', 'none');
    text(ax, bands{i,3} + 30, mean(yy), bands{i,1}, 'FontSize', 7.5, 'Color', bands{i,4}*0.8);
end
plot(ax, f, L, 'k', 'LineWidth', 1.3);
v = L; v(~isfinite(v)) = min(L);
[pv, pl] = findpeaks(v, f, 'MinPeakProminence', 6, 'SortStr', 'descend', 'NPeaks', 6);
plot(ax, pl, pv, 'rv', 'MarkerFaceColor', 'r');
for i = 1:numel(pl), text(ax, pl(i), pv(i) + 2.5, sprintf('%.0f', pl(i)), 'HorizontalAlignment', 'center', 'FontSize', 8, 'Color', 'r'); end
pk = sort(pl)';
grid(ax, 'on'); xlim(ax, [0 4000]); ylim(ax, yl); xlabel(ax, 'Frequency (Hz)'); ylabel(ax, 'Power (dB)'); title(ax, ttl);
end

function shadeSegments(ax, seg, names, col)
if isempty(seg), return; end
yl = ylim(ax);
for i = 1:size(seg, 1)
    c = classId(seg{i,1}, names);
    patch(ax, [seg{i,2} seg{i,3} seg{i,3} seg{i,2}], yl([1 1 2 2]), col(c, :), 'FaceAlpha', 0.12, 'EdgeColor', 'none');
    if c ~= 1, text(ax, mean([seg{i,2} seg{i,3}]), yl(2)*0.85, names{c}, 'FontSize', 8, 'Color', col(c, :)*0.75, ...
            'HorizontalAlignment', 'center', 'FontWeight', 'bold'); end
end
ylim(ax, yl);
end

function specPlot(ax, x, fs, ttl, seg, names)
% spectrogram: 256-point Hann, 75 % overlap, power in dB, fixed colour scale
[s, f, t] = spectrogram(x, hann(256), 192, 256, fs);
imagesc(ax, t, f/1000, 10*log10(abs(s).^2 + 1e-3)); axis(ax, 'xy'); colormap(ax, turbo); clim(ax, [-10 50]);
cb = colorbar(ax); cb.Label.String = 'dB';
xlabel(ax, 'Time (s)'); ylabel(ax, 'Frequency (kHz)'); title(ax, ttl);
for i = 1:size(seg, 1)
    if strcmp(seg{i,1}, 'normal_elevator'), continue; end
    c = classId(seg{i,1}, names);
    text(ax, (seg{i,2} + seg{i,3})/2, 3.8, names{c}, 'Color', 'w', 'HorizontalAlignment', 'center', 'FontSize', 7.5, 'FontWeight', 'bold');
end
end

function c = classId(name, names)
map = struct('normal_elevator', 1, 'mech_bearing', 2, 'mech_grinding', 2, 'mech_rattle', 2, 'mech_gear', 2, ...
    'mech_squeal', 2, 'music', 3, 'speech', 4, 'environment', 5, 'clapping', 6);
if isfield(map, name), c = map.(name); else, c = find(strcmp(names, name), 1); end
end

function fig = newFig(varargin)
fig = figure(varargin{:});
try, theme(fig, 'light'); catch, end      % R2025a+: export in the light theme
end

function saveFig(fig, dirName, name, cfg)
if cfg.saveFigures, exportgraphics(fig, fullfile(dirName, [name '.png']), 'Resolution', 130); end
end

function m = redblue()
a = linspace(0, 1, 128)';
m = [[a; ones(128, 1)], [a; flipud(a)], [ones(128, 1); flipud(a)]];
end

function v = ifelse(c, a, b)
if c, v = a; else, v = b; end
end
