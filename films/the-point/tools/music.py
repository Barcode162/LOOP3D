"""The score and the mix: a slow, warm pad that follows the chapters, a soft chime at each chapter card,
a swell at the two big moments; then the voice is warmed, given a little room, laid on top, and the
music steps back whenever he speaks.

    python -I tools/music.py <out dir>      (reads timeline.json and narration.wav, writes mix.wav)
"""
import json, os, sys
import numpy as np, soundfile as sf
from scipy.signal import butter, sosfilt, oaconvolve, resample_poly

SR = 48000
out = sys.argv[1]
T = json.load(open(os.path.join(out, "timeline.json")))
D = T["duration"]
N = int(D * SR)
L = T["lines"]
S = lambda k: L[k]["s"]
E = lambda k: L[k]["e"]
def Wt(k, w, n=1):
    c = 0
    for x, t in L[k]["w"]:
        if x == w:
            c += 1
            if c == n:
                return t
    raise KeyError(k + ":" + w)

C = {
    "Dmaj9": [38, 45, 50, 54, 57, 64], "Bm9": [35, 42, 50, 54, 57, 61], "Gmaj9": [31, 43, 50, 54, 57, 59],
    "Glyd": [31, 43, 50, 54, 59, 61], "Em9": [28, 40, 47, 50, 54, 55], "Aadd9": [33, 45, 52, 57, 59, 61],
    "F#m7": [30, 42, 49, 52, 57, 61], "D/F#": [30, 45, 50, 54, 57, 62], "Clyd": [36, 43, 52, 55, 59, 66],
    "A/C#": [37, 45, 52, 57, 61, 64],
}
first = {s["id"]: S(s["first"]) - 2.5 for s in T["scenes"]}
plan = [(0, "Dmaj9")]
add = lambda t, c: plan.append((t, c))
add(first["zoom"], "Bm9"); add(S("z5"), "Gmaj9")
add(first["rules"], "Glyd"); add(S("r4"), "Em9"); add(S("r7"), "Glyd")
add(first["spark"], "Em9"); add(S("p3"), "Aadd9"); add(S("p6"), "Dmaj9")
add(first["views"], "Bm9"); add(S("v3"), "Gmaj9"); add(S("v6"), "Dmaj9")
add(first["space"], "Glyd"); add(S("s4"), "Em9"); add(S("s5"), "Aadd9"); add(S("s7"), "Dmaj9")
add(first["time"], "F#m7"); add(S("t4"), "Bm9"); add(S("t6"), "Gmaj9")
cyc = ["Gmaj9", "D/F#", "Em9", "Aadd9"]
t, i = first["life"], 0
while t < S("l11") - 6:
    add(t, cyc[i % 4]); t += 14; i += 1
add(S("l11"), "Bm9"); add(S("l12"), "Gmaj9"); add(S("l13"), "Aadd9")
t, i = first["have"], 0
while t < S("h9") - 6:
    add(t, ["Bm9", "Gmaj9"][i % 2]); t += 18; i += 1
add(S("h9"), "Dmaj9"); add(S("h10"), "Gmaj9"); add(S("h12"), "Glyd")
t, i = first["done"], 0
while t < S("d9") - 4:
    add(t, ["Dmaj9", "A/C#", "Bm9", "Gmaj9"][i % 4]); t += 9; i += 1
add(S("d9"), "Aadd9")
add(first["inf"], "Em9"); add(S("i4"), "Clyd"); add(S("i5"), "Em9"); add(S("i7"), "Clyd"); add(S("i8"), "Dmaj9")
add(first["point"], "Gmaj9"); add(S("x2"), "Aadd9"); add(S("x3"), "Bm9"); add(S("x4"), "Glyd"); add(S("x6"), "Aadd9"); add(Wt("x6", "because") - .3, "Dmaj9")
add(first["believe"], "Gmaj9")
for k, c in [("b1", "Dmaj9"), ("b2", "Gmaj9"), ("b3", "Bm9"), ("b4", "Gmaj9"), ("b5", "Aadd9")]:
    add(S(k) - .2, c)
add(first["end"], "Bm9"); add(S("e3"), "Gmaj9"); add(S("e4"), "Aadd9"); add(S("e5") - .2, "Dmaj9")
plan.sort()

ATK, REL = 3.2, 4.5
rng = np.random.default_rng(7)
mus = np.zeros((N + SR * 8, 2), np.float32)

def note(m, t0, t1, amp, pan, atk=ATK, rel=REL, bright=0.12):
    a, b = int(t0 * SR), min(len(mus), int((t1 + rel) * SR))
    if b <= a:
        return
    tt = np.arange(b - a) / SR
    env = np.minimum(1, tt / atk) ** 2
    hold = t1 - t0
    env = env * np.where(tt > hold, np.exp(-(tt - hold) / (rel / 4.5)), 1.0)
    f = 440 * 2 ** ((m - 69) / 12)
    sig = np.zeros_like(tt)
    for c, g in ((-4.5, .34), (0, .33), (4.0, .33)):
        sig += g * np.sin(2 * np.pi * f * 2 ** (c / 1200) * tt + rng.uniform(0, 6.28))
    sig += bright * np.sin(2 * np.pi * 2 * f * tt + rng.uniform(0, 6.28))
    sig *= env * (1 + .07 * np.sin(2 * np.pi * rng.uniform(.05, .12) * tt + rng.uniform(0, 6.28))) * amp
    mus[a:b, 0] += (sig * np.cos(pan * np.pi / 2)).astype(np.float32)
    mus[a:b, 1] += (sig * np.sin(pan * np.pi / 2)).astype(np.float32)

for i, (t0, name) in enumerate(plan):
    t1 = plan[i + 1][0] if i + 1 < len(plan) else D - 4
    for j, m in enumerate(C[name]):
        amp = .055 if m < 40 else .05 if m < 52 else .036
        note(m, t0, t1 + .6, amp, .25 + .5 * (j / 5), bright=.16 if m > 44 else .05)

def chime(t0, m, amp=.03):
    a = int(t0 * SR); n = int(5 * SR); tt = np.arange(n) / SR
    f = 440 * 2 ** ((m - 69) / 12)
    sig = (np.sin(2 * np.pi * f * tt) * np.exp(-tt / 1.6) + .35 * np.sin(2 * np.pi * 2.0 * f * tt) * np.exp(-tt / .7)
           + .12 * np.sin(2 * np.pi * 3.01 * f * tt) * np.exp(-tt / .35)) * (1 - np.exp(-tt / .006)) * amp
    mus[a:a + n, 0] += sig * .8; mus[a:a + n, 1] += sig * .9

prev = None
for s in T["scenes"]:
    if prev and s["title"] != prev and "·" in s["title"]:
        chord = max((p for p in plan if p[0] <= first[s["id"]] + 1.6), key=lambda p: p[0])[1]
        chime(first[s["id"]] + .9, C[chord][-1] + 12)
    prev = s["title"]
# the two big moments: "here is the point of it all", and "You."
for m in C["Bm9"][2:]:
    note(m + 12, S("x3") - .5, E("x3") + 2.5, .018, .6, atk=2.5, rel=6)
for m in C["Dmaj9"]:
    note(m + 12, S("e5") - .3, S("e5") + 5, .02, .5, atk=.9, rel=7)
note(26, S("e5") - .3, D - 8, .05, .5, atk=1.2, rel=8, bright=0)
chime(S("e5") + .05, 74, .035)

# the room: a long soft reverb for the music
def ir(sec, seed, cut):
    n = int(sec * SR); g = np.random.default_rng(seed)
    x = sosfilt(butter(2, cut / (SR / 2), output="sos"), g.standard_normal((n, 2)), axis=0)
    x *= np.exp(-np.arange(n) / SR * (6.9 / sec))[:, None]
    return (x / np.sqrt((x ** 2).sum(axis=0))).astype(np.float32)
R = ir(4.2, 3, 4500)
wet = np.stack([oaconvolve(mus[:, c], R[:, c])[: len(mus)] for c in range(2)], 1)
mus = mus * .55 + wet * 1.6
mus = mus[:N]

# the voice: 24 kHz -> 48 kHz, cleaned low end, warmer, a touch less bright, a small room
v, vsr = sf.read(os.path.join(out, "narration.wav"), dtype="float32")
v = resample_poly(v, 2, 1).astype(np.float32)[:N]
v = np.pad(v, (0, N - len(v)))
v = sosfilt(butter(2, 70 / (SR / 2), "highpass", output="sos"), v)
def shelf(x, f, gain_db, kind):
    # first-order shelf made from a split: low part + high part
    lo = sosfilt(butter(1, f / (SR / 2), output="sos"), x)
    hi = x - lo
    g = 10 ** (gain_db / 20)
    return lo * g + hi if kind == "low" else lo + hi * g
v = shelf(v, 180, 1.8, "low")
v = shelf(v, 7000, -2.5, "high")
Rv = ir(.6, 9, 6000)
vw = np.stack([oaconvolve(v, Rv[:, c])[:N] for c in range(2)], 1)
voice = np.stack([v, v], 1) * .92 + vw * .22

# the music steps back while he speaks
hop = SR // 100
env = np.sqrt(np.convolve(v[: len(v) // hop * hop].reshape(-1, hop).__pow__(2).mean(1), np.ones(5) / 5, "same"))
env = env / (np.percentile(env[env > 1e-4], 95) + 1e-9)
sm = np.zeros_like(env); a_up, a_dn = np.exp(-1 / 8), np.exp(-1 / 60)
for i in range(len(env)):
    x = min(env[i], 1.0); p = sm[i - 1] if i else 0
    sm[i] = a_up * p + (1 - a_up) * x if x > p else a_dn * p + (1 - a_dn) * x
duck = 1 - .6 * np.clip(sm * 1.6, 0, 1)
duck = np.repeat(duck, hop)[:N]; duck = np.pad(duck, (0, N - len(duck)), constant_values=1)
mix = voice + mus * duck[:, None] * .23
# fade the very end
fe = int(3 * SR); mix[-fe:] *= np.linspace(1, 0, fe)[:, None] ** 2
peak = np.abs(mix).max()
mix = mix / peak * .89
sf.write(os.path.join(out, "mix.wav"), mix.astype(np.float32), SR, subtype="FLOAT")
sf.write(os.path.join(out, "music_only.wav"), (mus / (np.abs(mus).max() + 1e-9) * .5).astype(np.float32), SR, subtype="FLOAT")
rms = lambda x: 20 * np.log10(np.sqrt((x ** 2).mean()) + 1e-12)
speech = np.repeat(sm > .3, hop)[:N]
speech = np.pad(speech, (0, N - len(speech)))
print(f"mix {D:.0f}s, peak was {peak:.2f}; voice {rms(voice[speech[:len(voice)]]):.1f} dB, music under speech {rms((mus * duck[:, None] * .23)[speech]):.1f} dB, music alone {rms(mus[~speech] * .23):.1f} dB")
