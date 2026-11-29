function R = afe_process(raw)
%AFE_PROCESS  MATLAB port of the AeroShaft KY-038 acoustic front end.
%
%   R = AFE_PROCESS(RAW) runs the same frame-by-frame processing as the
%   ESP32-S3 firmware (src/sound_analyzer.cpp, Python mirror
%   tools/sound_dsp.py) on RAW, a vector of 12-bit ADC counts sampled at
%   8 kHz. Nothing here is tuned for MATLAB: thresholds and order of
%   operations are the firmware's, so the 22 features match what the
%   device computes and what the deployed classifier was trained on.
%
%   Per 256-sample frame (32 ms):
%     1. single-sample glitch removal (despike)
%     2. frame-mean removal (DC block)
%     3. 8 ms sub-block onset detection, clipping and crest/energy-jump tests
%        -> an impulsive frame (tap, clap, knock, EMI burst) and the frame
%           after it are EXCLUDED from all spectra (impact rejection)
%     4. Hann window, 256-point FFT, one-sided power spectrum (31.25 Hz bins)
%     5. adaptive background energy (fast down / slow up)
%   Per second (8000 samples): Welch average of the clean frames, median
%   level, adaptive background level and the 22 classifier features.
%
%   R fields:
%     despiked      raw counts after glitch removal (same length as RAW)
%     frameReject   0 clean, 1 clipped, 2 onset/impact, 3 energy+crest jump,
%                   4 ring-down hold after an impulsive frame
%     frameSpikes   glitches removed per frame
%     frameP        per-frame power spectrum (NaN for rejected frames)
%     welch         per-second Welch spectrum of the clean frames (128 x nWin)
%     feat          nWin x 22 classifier features (names in R.featNames)
%     active        activity gate (act >= 4 dB above background or >= 2 onsets)
%     cfValid       >= 4 clean frames in the second (else features unusable)
%     level, bg, act, onsets, domFreq

N = 256; FS = 8000; SUB = 64;
TR_ENERGY_JUMP = 8; TR_CREST = 4; TR_MIN_ENERGY = 400;
SPIKE_COUNTS = 40; TR_TAIL = 1;
GATE_ACT_DB = 4; GATE_ONSETS = 2;
n = (0:N-1)';
HANN = 0.5 - 0.5*cos(2*pi*n/(N-1));
NORM = 2/(N*sum(HANN.^2));
BAND8 = [2 3; 4 7; 8 15; 16 31; 32 47; 48 63; 64 95; 96 127];   % FFT bins, 0-based inclusive
kk = (0:N/2-1)';

raw = double(raw(:));
nWin = floor(numel(raw)/FS);
nFr = floor(nWin*FS/N);

R = struct();
R.fs = FS; R.N = N; R.binHz = FS/N; R.f = kk*FS/N;
R.featNames = {'act_db','b62_125','b125_250','b250_500','b500_1k','b1k_1k5','b1k5_2k','b2k_3k','b3k_4k', ...
    'centroid_khz','rolloff_khz','flatness','tonal_db','harmonic_ratio','flux','level_std_db', ...
    'centroid_std_khz','peak_std_khz','impulse_rate','onset_cv','crest','clean_frac'};
R.despiked = raw;
R.frameReject = zeros(nFr,1);
R.frameSpikes = zeros(nFr,1);
R.frameP = nan(N/2,nFr);
R.welch = nan(N/2,nWin);
R.feat = zeros(nWin,22);
R.active = false(nWin,1); R.cfValid = false(nWin,1); R.valid = false(nWin,1);
R.level = nan(nWin,1); R.bg = nan(nWin,1); R.act = zeros(nWin,1);
R.onsets = zeros(nWin,1); R.domFreq = nan(nWin,1); R.cleanFrames = zeros(nWin,1);

st = struct('ebg',-1,'prevSub',1e30,'tail',0,'prevP',[],'subIdx',0,'bg',NaN);
fDone = 0;
for w = 1:nWin
    A = struct('tot',[],'crest',[],'cent',[],'peak',[],'lvl',[], ...
        'welch',zeros(N/2,1),'wframes',0,'nAll',0,'nTrans',0,'onsets',[],'fluxSum',0,'fluxN',0);
    fEnd = floor(w*FS/N);              % frames run continuously across 1 s windows
    for f = fDone+1:fEnd
        idx = (f-1)*N + (1:N)';
        b = raw(idx);
        % ---- 1. single-sample glitch removal: a lone sample far from both
        %         neighbours (which agree with each other) is replaced by their mean
        d = abs(diff(b));
        spikeT = max(SPIKE_COUNTS, floor(6*sum(d)/(N-1)));
        a = b(1:end-2); m = b(2:end-1); c = b(3:end);
        sp = abs(m-a) > spikeT & abs(m-c) > spikeT & abs(a-c) < floor(spikeT/2) & ((m>a) == (m>c));
        k = find(sp) + 1;
        b(k) = floor((b(k-1) + b(k+1))/2);
        R.despiked(idx) = b; R.frameSpikes(f) = numel(k);
        % ---- 2. DC removal and frame statistics
        mn = min(b); mx = max(b);
        x = b - sum(b)/N;
        v = mean(x.^2); r = sqrt(v); pk = max(abs(x));
        if r > 0.5, crest = pk/r; else, crest = 0; end
        A.nAll = A.nAll + 1;
        % ---- 3. impulse detection on 8 ms sub-blocks
        es = mean(reshape(x,SUB,N/SUB).^2, 1);
        onsets = 0; minSub = 1e30;
        for e = es
            minSub = min(minSub, e);
            if st.ebg > 0 && e > TR_MIN_ENERGY && e > TR_ENERGY_JUMP*st.ebg && e > 4*st.prevSub
                onsets = onsets + 1; A.onsets(end+1) = st.subIdx; %#ok<AGROW>
            end
            st.prevSub = e; st.subIdx = st.subIdx + 1;
        end
        clipped = mn <= 8 || mx >= 4087;
        A.nTrans = A.nTrans + onsets;
        jump = st.ebg > 0 && v > TR_MIN_ENERGY && v > TR_ENERGY_JUMP*st.ebg && crest > TR_CREST;
        if clipped || onsets > 0 || jump
            if clipped, R.frameReject(f) = 1; elseif onsets > 0, R.frameReject(f) = 2; else, R.frameReject(f) = 3; end
            st.tail = TR_TAIL; st.prevP = [];
            continue
        end
        if st.tail > 0                       % ring-down of the previous impulse
            st.tail = st.tail - 1; st.prevP = []; R.frameReject(f) = 4;
            continue
        end
        % ---- 4. Hann window + FFT power spectrum (clean frames only)
        X = fft(x.*HANN);
        P = abs(X(1:N/2)).^2 * NORM;
        P(1) = 0;
        A.welch = A.welch + P; A.wframes = A.wframes + 1;
        % ---- 5. adaptive background energy: fast down, slow up
        if st.ebg < 0, st.ebg = minSub;
        elseif minSub < st.ebg, st.ebg = st.ebg + 0.2*(minSub - st.ebg);
        else, st.ebg = st.ebg + 0.01*(minSub - st.ebg);
        end
        st.ebg = max(st.ebg, 1);
        tot = sum(P(3:end));
        A.tot(end+1) = tot; A.crest(end+1) = crest; %#ok<AGROW>
        if tot > 0, A.cent(end+1) = sum(kk(3:end).*P(3:end))/tot*31.25; else, A.cent(end+1) = 0; end %#ok<AGROW>
        [~,ip] = max(P(4:end)); A.peak(end+1) = (3+ip-1)*31.25; %#ok<AGROW>
        A.lvl(end+1) = dbOf(tot); %#ok<AGROW>
        if ~isempty(st.prevP)
            den = sum(P(3:end) + st.prevP(3:end));
            if den > 0
                A.fluxSum = A.fluxSum + sum(abs(P(3:end) - st.prevP(3:end)))/den; A.fluxN = A.fluxN + 1;
            end
        end
        st.prevP = P;
        R.frameP(:,f) = P;
    end
    fDone = fEnd;

    % ======== per-second aggregation and the 22 classifier features ========
    F = zeros(1,22);
    nClean = numel(A.tot);
    valid = nClean > 0 && A.wframes > 0;
    level = NaN;
    if valid
        level = dbOf(median(A.tot));
        P = A.welch/A.wframes;                    % Welch spectrum of the clean frames
        tot = sum(P(3:end)); totDb = dbOf(tot);
        for j = 1:8                               % energy distribution, dB relative to total
            F(1+j) = dbOf(sum(P(BAND8(j,1)+1:BAND8(j,2)+1))) - totDb;
        end
        if tot > 0, F(10) = sum(kk(3:end).*P(3:end))/tot*31.25/1000; end     % spectral centroid
        rk = 2;
        if tot > 0                                                            % 85 % roll-off
            i0 = find(cumsum(P(3:end)) >= 0.85*tot, 1) - 1;
            if isempty(i0), i0 = numel(P) - 2; end
            rk = 2 + i0;
        end
        F(11) = min(rk,127)*31.25/1000;
        am = tot/(N/2-2);                                                     % flatness = geo / arith mean
        if am > 0, F(12) = clip(exp(mean(log(P(3:end)+1e-6)))/am, 0, 1); end
        [~,ip] = max(P(4:end)); pk0 = 3+ip-1;                                 % tonality: peak over median
        med = median(P(4:2:126));
        F(13) = clip(dbOf(P(pk0+1)) - dbOf(med), 0, 40);
        [~,i0] = max(P(4:33)); k0 = 3+i0-1; h = 0;                            % harmonic ratio
        for mm = 1:6
            cc = mm*k0;
            if cc+1 >= N/2, break; end
            h = h + P(cc) + P(cc+1) + P(cc+2);
        end
        if tot > 0, F(14) = clip(h/tot, 0, 1); end
        R.welch(:,w) = P; R.domFreq(w) = pk0*31.25;
    end
    cfValid = nClean >= 4 && A.wframes > 0;
    if isfinite(level)                     % adaptive background level (fast down, slow up)
        if ~isfinite(st.bg), st.bg = level;
        elseif level < st.bg, st.bg = st.bg + 0.3*(level - st.bg);
        else, st.bg = st.bg + 0.002*(level - st.bg);
        end
    end
    if isfinite(level) && isfinite(st.bg), act = level - st.bg; else, act = 0; end
    F(1) = clip(act, -5, 40);
    if ~cfValid, F(2:14) = 0; end
    if A.fluxN > 0, F(15) = A.fluxSum/A.fluxN; end
    F(16) = sd(A.lvl); F(17) = sd(A.cent)/1000; F(18) = sd(A.peak)/1000;
    F(19) = min(A.nTrans, 30);
    cv = 1;
    if numel(A.onsets) >= 4
        iv = diff(A.onsets(1:min(32,end)));
        if mean(iv) > 0, cv = clip(std(iv)/mean(iv), 0, 3); end
    end
    F(20) = cv;
    if valid, F(21) = clip(median(A.crest), 0, 10); end
    if A.nAll > 0, F(22) = nClean/A.nAll; end

    R.feat(w,:) = F; R.valid(w) = valid; R.cfValid(w) = cfValid;
    R.level(w) = level; R.bg(w) = st.bg; R.act(w) = act; R.onsets(w) = A.nTrans;
    R.cleanFrames(w) = nClean;
    R.active(w) = act >= GATE_ACT_DB || A.nTrans >= GATE_ONSETS;
end
end

function y = dbOf(p), y = 10*log10(p + 1e-3); end
function y = clip(x, lo, hi), y = min(max(x, lo), hi); end
function s = sd(v)
if numel(v) >= 2, s = std(v); else, s = 0; end
end
