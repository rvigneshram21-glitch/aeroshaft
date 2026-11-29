function counts = ky038_capture(x, fs, opts)
%KY038_CAPTURE  Model of the KY-038 microphone + ESP32-S3 12-bit ADC.
%
%   COUNTS = KY038_CAPTURE(X, FS, OPTS) turns an acoustic signal X (already
%   scaled to ADC counts, zero mean) into what the firmware actually reads:
%     - DC bias of the KY-038 output (OPTS.bias, about 1310 counts on the bench)
%     - ADC noise (OPTS.adcNoise counts RMS)
%     - display SPI / Wi-Fi interference bursts (OPTS.emiRate per second)
%     - single-sample glitches (OPTS.glitchRate per second)
%     - 12-bit quantisation and clipping to 0..4095
%   Same model as capture() in tools/build_sound_dataset.py, which produced
%   the classifier's training data.

if nargin < 3, opts = struct(); end
d = struct('bias', 1310, 'adcNoise', 2.6, 'emiRate', 3, 'glitchRate', 0.5, 'enable', true);
fn = fieldnames(d);
for i = 1:numel(fn)
    if ~isfield(opts, fn{i}), opts.(fn{i}) = d.(fn{i}); end
end
x = x(:); n = numel(x);
if opts.enable
    x = x + opts.adcNoise*randn(n, 1);
    nb = round(opts.emiRate*n/fs);                       % EMI bursts: 1-6 ms of noise
    for i = 1:nb
        s = randi(max(1, n-60)); L = randi([10 50]);
        x(s:s+L-1) = x(s:s+L-1) + (20 + 70*rand)*randn(L, 1).*exp(-(0:L-1)'/(L/3));
    end
    ng = round(opts.glitchRate*n/fs);                    % lone-sample glitches
    for i = 1:ng
        s = randi(n); x(s) = x(s) + sign(randn)*(50 + 150*rand);
    end
end
counts = min(max(round(opts.bias + x), 0), 4095);
end
