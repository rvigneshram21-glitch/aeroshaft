function C = aeroshaft_sound_classifier(R, M)
%AEROSHAFT_SOUND_CLASSIFIER  Port of src/sound_classifier.cpp (decision chain).
%
%   C = AEROSHAFT_SOUND_CLASSIFIER(R, M) classifies every 1 s window of the
%   front-end result R (afe_process) with the deployed MLP M
%   (load_sound_model), exactly like the firmware:
%
%     activity gate -> MLP 22-32-6 -> UNCERTAIN if p < 0.55
%     -> stable category = must win 4 of the last 6 windows with mean p >= 0.60
%     -> MECHANICAL CONFIRMED with hysteresis (enter 4/6, leave <= 1/6)
%
%   Classes (ids): 1 NORMAL ELEVATOR, 2 MECHANICAL, 3 MUSIC, 4 SPEECH,
%                  5 ENVIRONMENT, 6 IMPACT, 7 UNCERTAIN
%
%   Not ported (they need other sensors): on the device a confirmed
%   mechanical sound only becomes a fault alert when the MPU6050 vibration
%   or the ACS712 motor current also shows evidence. The firmware's gate
%   also opens when the older spectral-anomaly rule fires; that rule needs
%   learned per-context baselines and is not part of this demo.

VOTE_N = 6; VOTE_K = 4; MECH_EXIT = 1; CONF_MIN = 0.60; UNCERTAIN_P = 0.55;
NORMAL = 1; MECH = 2; IMPACT = 6; UNCERTAIN = 7;
nW = size(R.feat, 1);
C.names = [M.classes, {'UNCERTAIN'}];
C.probs = zeros(nW, 6); C.rawCat = zeros(nW, 1); C.rawProb = zeros(nW, 1);
C.cat = zeros(nW, 1); C.conf = zeros(nW, 1); C.mechVotes = zeros(nW, 1); C.mechConfirmed = false(nW, 1);
hCat = []; hProb = []; confirmed = false;
for w = 1:nW
    p = zeros(1, 6);
    if ~R.active(w)                          % quiet: nothing to classify
        rc = NORMAL; rp = 1; p(NORMAL) = 1;
    elseif ~R.cfValid(w)                     % only impacts this second (claps, taps, knocks)
        if R.onsets(w) > 0, rc = IMPACT; else, rc = NORMAL; end
        rp = 0.9; p(rc) = 0.9;
    else
        p = mlp(R.feat(w, :), M);
        [rp, rc] = max(p);
        if rp < UNCERTAIN_P, rc = UNCERTAIN; end
    end
    C.probs(w, :) = p; C.rawCat(w) = rc; C.rawProb(w) = rp;

    % temporal vote over the last 6 windows
    hCat(end+1) = rc; hProb(end+1) = rp; %#ok<AGROW>
    if numel(hCat) > VOTE_N, hCat(1) = []; hProb(1) = []; end
    cnt = accumarray(hCat(:), 1, [7 1])';
    ps = accumarray(hCat(:), hProb(:), [7 1])';
    mechVotes = sum(hCat == MECH & hProb >= CONF_MIN);
    [~, mode] = max(cnt);
    if ~R.active(w) && rc == NORMAL && cnt(NORMAL) >= 2
        cat = NORMAL;                                   % quiet again
    elseif cnt(mode) >= VOTE_K && ps(mode)/cnt(mode) >= CONF_MIN
        cat = mode;
    elseif R.active(w)
        cat = UNCERTAIN;
    else
        cat = NORMAL;
    end
    if cnt(cat) > 0, pc = ps(cat)/cnt(cat); else, pc = rp; end
    C.conf(w) = round(100*pc*min(1, cnt(cat)/VOTE_K));
    C.cat(w) = cat;
    % hysteresis on the mechanical decision
    if ~confirmed && mechVotes >= VOTE_K, confirmed = true;
    elseif confirmed && mechVotes <= MECH_EXIT, confirmed = false;
    end
    C.mechVotes(w) = mechVotes; C.mechConfirmed(w) = confirmed;
end
end

function p = mlp(x, M)
z = (x - M.mean)./M.std;                 % standardise with the training statistics
h = max(M.W1*z' + M.b1, 0);              % hidden layer, ReLU
o = M.W2*h + M.b2;                       % logits
o = exp(o - max(o)); p = (o/sum(o))';    % softmax
end
