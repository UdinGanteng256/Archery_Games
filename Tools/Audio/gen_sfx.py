"""Synthesize grounded, realistic procedural WAV foley SFX for NOCK into Saved/AudioGen."""
from pathlib import Path
import wave
import numpy as np

SR = 44100
out = Path(__file__).resolve().parents[2] / "Saved/AudioGen"
out.mkdir(parents=True, exist_ok=True)
rng = np.random.default_rng(1337)

def save_wav(name, sig, peak=0.88):
    sig = np.asarray(sig, dtype=np.float64)
    m = np.max(np.abs(sig))
    if m > 1e-6:
        sig = sig / m * peak
    pcm = np.clip(sig * 32767.0, -32768, 32767).astype('<i2')
    p = out / f"{name}.wav"
    with wave.open(str(p), 'wb') as wf:
        wf.setnchannels(1)
        wf.setsampwidth(2)
        wf.setframerate(SR)
        wf.writeframes(pcm.tobytes())
    print(f"WROTE {name}.wav ({len(sig)/SR:.2f}s)")

def lowpass(x, alpha):
    y = np.empty_like(x)
    acc = 0.0
    for i, v in enumerate(x):
        acc += alpha * (v - acc)
        y[i] = acc
    return y

def bandpass(x, low_a, high_a):
    return lowpass(x, high_a) - lowpass(x, low_a)

def env(n, attack=0.005, decay=4.0):
    t = np.linspace(0, 1, n)
    a = np.clip(t / max(attack, 1e-4), 0, 1)
    return a * np.exp(-decay * t)

# 1. Bow draw (subtle wood creak + hemp tension friction, 0.85s)
n = int(0.85 * SR)
t = np.arange(n) / SR
creak_f = 155.0 + 38.0 * np.sin(2 * np.pi * 6.5 * t) + 60.0 * t
creak = np.sin(2 * np.pi * np.cumsum(creak_f) / SR) * (0.35 + 0.65 * np.maximum(0, np.sin(2 * np.pi * 17.0 * t)))
creak = bandpass(creak, 0.02, 0.14) * np.sin(np.pi * t / 0.85) ** 0.7
scrape = bandpass(rng.standard_normal(n), 0.08, 0.38) * (0.3 + 0.7 * t / 0.85) * np.sin(np.pi * t / 0.85)
save_wav("SFX_BowDraw", creak * 0.55 + scrape * 0.35, 0.55)

# 2. Bow release (crisp string twang + wood limb thump + air whip, 0.42s)
n = int(0.42 * SR)
t = np.arange(n) / SR
twang = (np.sin(2 * np.pi * 112 * t) * 0.65 + np.sin(2 * np.pi * 226 * t) * 0.3 + np.sin(2 * np.pi * 342 * t) * 0.15) * np.exp(-11.0 * t)
thump = np.sin(2 * np.pi * (85 * np.exp(-18 * t) + 42) * t) * np.exp(-22.0 * t)
whip = bandpass(rng.standard_normal(n), 0.12, 0.52) * np.exp(-18.0 * t)
save_wav("SFX_BowRelease", twang * 0.75 + thump * 0.6 + whip * 0.45, 0.88)

# 3. Dry drop (short damped string tap, 0.14s)
n = int(0.14 * SR)
t = np.arange(n) / SR
sig = (np.sin(2 * np.pi * 145 * t) * 0.5 + bandpass(rng.standard_normal(n), 0.08, 0.25) * 0.4) * np.exp(-32.0 * t)
save_wav("SFX_DryDrop", sig, 0.45)

# 4. Wet forest mud footsteps (3 variations, 0.22s each)
for i, (f0, alpha, g) in enumerate([(74, 0.16, 0.55), (86, 0.20, 0.48), (68, 0.14, 0.60)], 1):
    n = int(0.22 * SR)
    t = np.arange(n) / SR
    heel = np.sin(2 * np.pi * (f0 * np.exp(-20 * t) + 32) * t) * np.exp(-24 * t)
    grit = bandpass(rng.standard_normal(n), 0.06, alpha * 2.2) * env(n, 0.04, 14.0)
    squelch = bandpass(rng.standard_normal(n), 0.22, 0.55) * env(n, 0.12, 18.0) * 0.35
    save_wav(f"SFX_StepMud{i}", heel * 0.7 + grit * g + squelch, 0.65)

# 5. Arrow impacts: stone clink, flesh thud, mud thump
n = int(0.28 * SR)
t = np.arange(n) / SR
ring = (np.sin(2 * np.pi * 1950 * t) * 0.5 + np.sin(2 * np.pi * 3120 * t) * 0.35) * np.exp(-28 * t)
crack = bandpass(rng.standard_normal(n), 0.18, 0.85) * np.exp(-42 * t)
save_wav("SFX_StoneImpact", ring * 0.65 + crack * 0.75, 0.85)

n = int(0.24 * SR)
t = np.arange(n) / SR
meat = np.sin(2 * np.pi * (105 * np.exp(-24 * t) + 38) * t) * np.exp(-19 * t)
slap = bandpass(rng.standard_normal(n), 0.05, 0.28) * np.exp(-30 * t)
save_wav("SFX_FleshImpact", meat * 0.85 + slap * 0.55, 0.85)

n = int(0.22 * SR)
t = np.arange(n) / SR
mud = np.sin(2 * np.pi * (78 * np.exp(-20 * t) + 30) * t) * np.exp(-22 * t)
splat = bandpass(rng.standard_normal(n), 0.08, 0.34) * np.exp(-20 * t)
save_wav("SFX_MudImpact", mud * 0.7 + splat * 0.5, 0.70)

# 6. Knife slash & silent takedown
n = int(0.26 * SR)
t = np.arange(n) / SR
swish = bandpass(rng.standard_normal(n), 0.12, 0.62) * np.sin(np.pi * t / 0.26) ** 1.8
edge = np.sin(2 * np.pi * 2400 * t) * np.exp(-24 * t) * 0.12
save_wav("SFX_KnifeSlash", swish * 0.85 + edge, 0.72)

n = int(0.36 * SR)
t = np.arange(n) / SR
td_thud = np.sin(2 * np.pi * (92 * np.exp(-18 * t) + 34) * t) * np.exp(-14 * t)
td_rust = bandpass(rng.standard_normal(n), 0.04, 0.24) * env(n, 0.06, 9.0)
save_wav("SFX_Takedown", td_thud * 0.85 + td_rust * 0.45, 0.88)

# 7. Retrieve arrow (crisp wood shaft slide/pop)
n = int(0.18 * SR)
t = np.arange(n) / SR
slide = bandpass(rng.standard_normal(n), 0.16, 0.48) * env(n, 0.08, 16.0)
pop = np.sin(2 * np.pi * 260 * t) * np.exp(-42 * t) * 0.35
save_wav("SFX_Retrieve", slide * 0.65 + pop, 0.62)

# 8. Wound hit (muffled low thump + double heartbeat)
n = int(0.75 * SR)
t = np.arange(n) / SR
hit = np.sin(2 * np.pi * (72 * np.exp(-16 * t) + 28) * t) * np.exp(-11 * t)
hb1 = np.sin(2 * np.pi * 48 * np.maximum(0, t - 0.18)) * np.exp(-26 * np.abs(t - 0.21))
hb2 = np.sin(2 * np.pi * 44 * np.maximum(0, t - 0.36)) * np.exp(-28 * np.abs(t - 0.39))
save_wav("SFX_Wound", hit * 0.8 + (hb1 + hb2 * 0.7) * 0.65, 0.90)

# 9. UI dry mechanical ticks (hover + click)
n = int(0.035 * SR)
t = np.arange(n) / SR
save_wav("SFX_UIHover", bandpass(rng.standard_normal(n), 0.28, 0.72) * np.exp(-95 * t), 0.30)

n = int(0.055 * SR)
t = np.arange(n) / SR
clk = np.sin(2 * np.pi * 880 * t) * np.exp(-70 * t) * 0.45 + bandpass(rng.standard_normal(n), 0.22, 0.78) * np.exp(-85 * t) * 0.65
save_wav("SFX_UIClick", clk, 0.42)
