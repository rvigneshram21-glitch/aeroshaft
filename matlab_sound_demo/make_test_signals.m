function S = make_test_signals(outDir, fs, seed)
%MAKE_TEST_SIGNALS  Synthetic and recorded test signals for the sound demo.
%
%   S = MAKE_TEST_SIGNALS(OUTDIR, FS, SEED) builds the test library at FS
%   (default 16 kHz) and writes each one as a WAV file into OUTDIR. Every
%   signal starts with a few seconds of quiet elevator background so the
%   adaptive background level settles (as on the device after power-up).
%
%   Signals (scaled in ADC counts, zero mean; see ky038_capture):
%     normal_elevator   healthy drive: 2x line-frequency hum + harmonics, fan noise
%     music             procedural song: chords, bass, melody, drums, hi-hat
%     speech            held-out Windows TTS recordings (never used in training)
%     environment       traffic rumble + rain-like broadband hiss, slow swells
%     clapping          irregular hand claps
%     mech_bearing      bearing defect: 118 Hz impacts ringing a 3.1 kHz resonance
%     mech_grinding     broadband 1-4 kHz noise modulated by the shaft rotation
%     mech_rattle       loose part: rotation-locked knocks, 7 per second
%     mech_gear         gear mesh 650 Hz, modulated + tooth clicks at 12 Hz
%     mech_squeal       2.2 kHz friction squeal, stick-slip with rotation
%     scenario_mixed    66 s timeline: elevator, music, speech, clapping,
%                       environment, then a bearing defect that develops over
%                       8 s (a fault grows; it does not switch on at full level)
%
%   The mechanical generators follow tools/build_sound_dataset.py (the
%   classifier's training data). They are physics-motivated synthetic
%   sounds, NOT recordings of a real elevator fault.

if nargin < 2 || isempty(fs), fs = 16000; end
if nargin < 3, seed = 7; end
rng(seed);
FG = 40; BG = 6; LEAD = 6;     % foreground / background RMS in ADC counts, lead-in seconds
secs = 12;

lib = {'normal_elevator','music','speech','environment','clapping', ...
       'mech_bearing','mech_grinding','mech_rattle','mech_gear','mech_squeal'};
truth = {'NORMAL ELEVATOR','MUSIC','SPEECH','ENVIRONMENT','IMPACT', ...
         'MECHANICAL','MECHANICAL','MECHANICAL','MECHANICAL','MECHANICAL'};
S = struct();
for i = 1:numel(lib)
    fg = make_fg(lib{i}, fs, secs, outDir);
    bg = gen_normal(fs, LEAD + secs);
    x = BG*bg;
    x(LEAD*fs + (1:numel(fg))) = x(LEAD*fs + (1:numel(fg))) + FG*fade(fg, fs);
    S.(lib{i}) = struct('x', x, 'fs', fs, 'lead', LEAD, 'truth', truth{i});
    write_wav(fullfile(outDir, [lib{i} '.wav']), x, fs);
end

% ---- mixed scenario: one continuous recording with every sound type ----
seg = {'normal_elevator', 0, 6; 'music', 6, 14; 'normal_elevator', 14, 17; 'speech', 17, 25; ...
       'normal_elevator', 25, 28; 'clapping', 28, 34; 'normal_elevator', 34, 37; ...
       'environment', 37, 45; 'normal_elevator', 45, 48; 'mech_bearing', 48, 62; 'normal_elevator', 62, 66};
T = 66;
x = BG*gen_normal(fs, T);
for i = 1:size(seg, 1)
    if strcmp(seg{i,1}, 'normal_elevator'), continue; end
    a = seg{i,2}; b = seg{i,3};
    fg = fade(make_fg(seg{i,1}, fs, b-a, outDir), fs);
    if startsWith(seg{i,1}, 'mech_')                % developing fault: 8 s growth
        fg = fg.*min(1, (0:numel(fg)-1)'/(8*fs));
    end
    idx = round(a*fs) + (1:numel(fg));
    x(idx) = x(idx) + FG*fg;
end
S.scenario_mixed = struct('x', x, 'fs', fs, 'lead', 0, 'truth', 'mixed', ...
    'segments', {seg});
write_wav(fullfile(outDir, 'scenario_mixed.wav'), x, fs);
S.names = lib; S.truth = truth;
end

% =====================================================================
function y = make_fg(name, fs, secs, outDir)
switch name
    case 'normal_elevator', y = gen_normal(fs, secs);
    case 'music',           y = gen_music(fs, secs);
    case 'speech',          y = gen_speech(fs, secs, outDir);
    case 'environment',     y = gen_environment(fs, secs);
    case 'clapping',        y = gen_clapping(fs, secs);
    otherwise,              y = gen_mech(fs, secs, erase(name, 'mech_'));
end
y = y(:)/(std(y) + 1e-12);
end

function y = bandnoise(n, lo, hi, fs)
% white noise restricted to lo..hi Hz (FFT masking), unit RMS
X = fft(randn(n, 1));
f = (0:n-1)'*fs/n; f = min(f, fs - f);
X(f < lo | f > hi) = 0;
y = real(ifft(X)); y = y/(std(y) + 1e-12);
end

function y = gen_normal(fs, secs)
% Healthy elevator drive: 2 x line-frequency hum (100 Hz for 50 Hz mains)
% with harmonics, slow rotation modulation, fan/airflow noise
n = round(secs*fs); t = (0:n-1)'/fs; line = 50; fr = 15;
amps = [0.9 0.6 0.4 0.3]; y = zeros(n, 1);
for k = 1:4, y = y + amps(k)/k*sin(2*pi*(2*line*k)*t + 2*pi*rand); end
y = y.*(1 + 0.1*sin(2*pi*fr*t));
y = y + 0.6*cumsum(randn(n, 1))/sqrt(n)*3;       % brown fan noise
y = y + 0.2*bandnoise(n, 100, 1500, fs);
y = y - movmean(y, round(0.05*fs));               % remove drift
y = y/(std(y) + 1e-12);
end

function y = gen_mech(fs, secs, kind)
n = round(secs*fs); t = (0:n-1)'/fs; fr = 12;     % fr = shaft rotation (Hz)
y = zeros(n, 1);
switch kind
    case 'bearing'          % defect impacts (118 Hz) each ringing a 3.1 kHz structural resonance
        fd = 118; fres = 3100; tau = 1e-3;
        k = (0:round(0.006*fs)-1)'; ring = exp(-k/fs/tau).*sin(2*pi*fres*k/fs);
        tt = 0;
        while tt < secs
            i = round(tt*fs) + 1;
            if i + numel(ring) <= n, y(i:i+numel(ring)-1) = y(i:i+numel(ring)-1) + ring*(1 + 0.5*sin(2*pi*fr*tt)); end
            tt = tt + (1/fd)*(1 + 0.02*randn);
        end
        y = y + 0.2*std(y)*bandnoise(n, 1500, 3900, fs);
    case 'grinding'         % broadband HF noise, modulated by the rotation
        y = bandnoise(n, 1000, 3950, fs).*(1 + 0.6*sin(2*pi*fr*t));
    case 'squeal'           % friction squeal with stick-slip at the rotation rate
        wob = 1 + 0.01*sin(2*pi*6*t);
        y = sin(2*pi*cumsum(2200*wob)/fs).*(sin(2*pi*8*t) > 0);
    case 'gear'             % mesh tone modulated by rotation + tooth clicks
        fm = 650;
        y = (1 + 0.8*sin(2*pi*fr*t)).*sin(2*pi*fm*t) + 0.4*sin(2*pi*2*fm*t);
        k = (0:round(0.004*fs)-1)';
        for tt = 0.03:1/fr:secs
            i = round(tt*fs) + 1;
            if i + numel(k) <= n, y(i:i+numel(k)-1) = y(i:i+numel(k)-1) + 3*exp(-k/(0.0008*fs)).*randn(numel(k), 1); end
        end
    case 'rattle'           % loose part: decaying knocks locked to the rotation
        k = (0:round(0.01*fs)-1)';
        for tt = 0:1/7:secs
            i = round(tt*(1 + 0.05*randn)*fs) + 1;
            if i >= 1 && i + numel(k) <= n
                y(i:i+numel(k)-1) = y(i:i+numel(k)-1) + exp(-k/(0.002*fs)).*bandnoise(numel(k), 300, 3900, fs);
            end
        end
end
y = y/(std(y) + 1e-12) + 0.5*gen_normal(fs, secs);    % fault on top of the running drive
end

function y = gen_music(fs, secs)
% Procedural music with content up to ~7.5 kHz (cymbals / harmonics)
n = round(secs*fs); y = zeros(n, 1);
note = @(m) 440*2.^((m - 69)/12);
bpm = 112; beat = 60/bpm; key = 55; scale = [0 2 4 5 7 9 11];
prog = [0 5 3 4]; nh = 6; bright = 0.7;
    function s = tone(f, dur, amp, vib)
        m = round(dur*fs); tt = (0:m-1)'/fs;
        ph = 2*pi*cumsum(f*(1 + vib*sin(2*pi*5.5*tt)))/fs; s = zeros(m, 1);
        for hh = 1:nh
            if f*hh < 7500, s = s + bright^(hh-1)*sin(hh*ph); end
        end
        s = amp*s.*min(1, tt/0.01).*exp(-tt/(dur*0.8));
    end
    function add(i, s)
        if i >= 1 && i <= n, e = min(n, i + numel(s) - 1); y(i:e) = y(i:e) + s(1:e-i+1); end
    end
t = 0; bar = 0;
while t < secs
    root = key + scale(prog(mod(bar, 4) + 1) + 1);
    for mm = [root, root + 4, root + 7], add(round(t*fs) + 1, tone(note(mm + 12), beat*4, 0.25, 0)); end
    for b = 0:3
        i = round((t + b*beat)*fs) + 1;
        add(i, tone(note(root - 12), beat, 0.5, 0));
        add(i, tone(note(key + 24 + scale(randi(7))), beat*(0.5 + 0.5*(rand > 0.5)), 0.35, 0.006));
        L = round(0.15*fs); k = (0:L-1)'/fs;
        if mod(b, 2) == 0, drum = sin(2*pi*cumsum(linspace(120, 45, L)')/fs).*exp(-k/0.05);
        else, drum = (0.6*randn(L, 1) + sin(2*pi*190*k)).*exp(-k/0.04); end
        add(i, 0.6*drum);
        Lh = round(0.03*fs);
        add(round((t + (b + 0.5)*beat)*fs) + 1, 0.2*bandnoise(Lh, 3000, 7500, fs).*exp(-(0:Lh-1)'/(0.008*fs)));
    end
    t = t + 4*beat; bar = bar + 1;
end
end

function y = gen_speech(fs, secs, outDir)
% Real speech: held-out Windows TTS sentences shipped in test_signals/
% (indices 48-59 were the classifier's test split, never used for training).
files = dir(fullfile(outDir, 'heldout_speech_*.wav'));
n = round(secs*fs); y = zeros(n, 1);
if isempty(files)          % fallback: formant-synthesised syllables
    t = (0:n-1)'/fs; f0 = 150 + 30*sin(2*pi*0.4*t);
    ph = 2*pi*cumsum(f0)/fs; env = max(0, sin(pi*mod(t, 0.25)/0.25)).^2;
    y = env.*(sin(ph) + 0.5*sin(2*ph) + 0.3*sin(3*ph)); return
end
pos = 1; k = 0;
while pos < n
    f = files(mod(k, numel(files)) + 1); k = k + 1;
    [s, sr] = audioread(fullfile(f.folder, f.name)); s = mean(s, 2);
    s = resample(s, fs, sr); s = s/(std(s) + 1e-12);
    e = min(n, pos + numel(s) - 1); y(pos:e) = s(1:e-pos+1);
    pos = e + round(0.3*fs);
end
end

function y = gen_environment(fs, secs)
% Traffic rumble + rain/air hiss (broadband to 7.5 kHz) with slow swells
n = round(secs*fs); t = (0:n-1)'/fs;
swell = 0.6 + 0.4*sin(2*pi*0.15*t + 1);
y = swell.*(2.5*bandnoise(n, 30, 400, fs) + 0.8*bandnoise(n, 500, 7500, fs));
end

function y = gen_clapping(fs, secs)
% Hand claps: 5-10 ms broadband bursts, irregular spacing
n = round(secs*fs); y = zeros(n, 1); tt = 0.2;
while tt < secs
    L = round(0.03*fs); k = (0:L-1)';
    i = round(tt*fs) + 1;
    if i + L <= n, y(i:i+L-1) = y(i:i+L-1) + (0.6 + 0.8*rand)*bandnoise(L, 800, 7000, fs).*exp(-k/(0.006*fs)); end
    tt = tt + 0.25 + 0.65*rand;
end
end

function y = fade(y, fs)
% 50 ms raised-cosine fade in / out so segment edges are not clicks
L = min(round(0.05*fs), floor(numel(y)/2)); w = 0.5 - 0.5*cos(pi*(0:L-1)'/L);
y(1:L) = y(1:L).*w; y(end-L+1:end) = y(end-L+1:end).*flipud(w);
end

function write_wav(f, x, fs)
audiowrite(f, 0.9*x/max(abs(x)), fs);
end
