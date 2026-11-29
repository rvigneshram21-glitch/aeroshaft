function M = load_sound_model(hfile)
%LOAD_SOUND_MODEL  Read the deployed KY-038 sound classifier (22-32-6 MLP).
%
%   M = LOAD_SOUND_MODEL(HFILE) parses the C header the ESP32 firmware is
%   compiled with (src/sound_model.h, written by tools/train_sound_model.py).
%   The file is only read, never changed. model/sound_model.h in this demo
%   folder is a copy so the demo also runs without the firmware project.

txt = fileread(hfile);
M.mean = grab(txt, 'SND_FEAT_MEAN');
M.std  = grab(txt, 'SND_FEAT_STD');
M.W1   = reshape(grab(txt, 'SND_W1'), 22, 32)';     % C array [32][22], row-major
M.b1   = grab(txt, 'SND_B1')';
M.W2   = reshape(grab(txt, 'SND_W2'), 32, 6)';      % C array [6][32]
M.b2   = grab(txt, 'SND_B2')';
cls = regexp(txt, 'SND_CLASS_NAMES\[[^=]*=\s*\{(.*?)\};', 'tokens', 'once');
M.classes = regexp(cls{1}, '"([^"]*)"', 'tokens'); M.classes = [M.classes{:}];
info = regexp(txt, 'SND_MODEL_INFO\[\]\s*=\s*"([^"]*)"', 'tokens', 'once');
M.info = info{1};
assert(numel(M.mean) == 22 && isequal(size(M.W1), [32 22]) && isequal(size(M.W2), [6 32]), ...
    'Unexpected model layout in %s', hfile);
end

function v = grab(txt, name)
tok = regexp(txt, [name '\[[^=]*=\s*\{(.*?)\};'], 'tokens', 'once');
assert(~isempty(tok), 'Array %s not found', name);
nums = regexp(tok{1}, '[-+]?(\d+\.?\d*|\.\d+)([eE][-+]?\d+)?', 'match');
v = str2double(nums);
end
