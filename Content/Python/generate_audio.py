#!/usr/bin/env python3
"""Procedurally generate all Fog Town sound effects (no copyrighted audio).

Writes mono 22050 Hz 16-bit WAV files into ../Audio/. Run:
    python3 generate_audio.py
The game loads these WAV files at runtime (see FogTownAudio.cpp).
"""
import math
import os
import random
import struct
import wave

SR = 22050
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "Audio")
random.seed(307)


def save(name, samples):
    os.makedirs(OUT, exist_ok=True)
    path = os.path.join(OUT, name)
    frames = b"".join(
        struct.pack("<h", int(max(-1.0, min(1.0, s)) * 32767)) for s in samples
    )
    with wave.open(path, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(SR)
        w.writeframes(frames)
    print(name, len(samples), "samples")


def lowpass(samples, alpha):
    out, prev = [], 0.0
    for s in samples:
        prev += alpha * (s - prev)
        out.append(prev)
    return out


def envelope(n, attack, release):
    env = []
    for i in range(n):
        a = min(1.0, i / max(1, attack))
        r = min(1.0, (n - i) / max(1, release))
        env.append(a * r)
    return env


def mix(*tracks):
    n = max(len(t) for t in tracks)
    return [sum(t[i] if i < len(t) else 0.0 for t in tracks) for i in range(n)]


def scale(samples, gain):
    return [s * gain for s in samples]


def loopable(samples, fade=2205):
    """Crossfade tail into head so the loop point is seamless."""
    out = list(samples)
    for i in range(fade):
        t = i / fade
        out[i] = out[i] * t + samples[-fade + i] * (1.0 - t)
    return out[:-fade]


# --- Wind ambience loop (6s): slow-breathing filtered noise ---
n = SR * 6
noise = [random.uniform(-1, 1) for _ in range(n)]
wind = lowpass(noise, 0.02)
wind = [s * (0.55 + 0.45 * math.sin(2 * math.pi * i / n * 3)) for i, s in enumerate(wind)]
save("wind_loop.wav", scale(loopable(wind), 2.4))

# --- Radio static loop (2s): white noise with crackle bursts ---
n = SR * 2
static = []
for i in range(n):
    s = random.uniform(-1, 1) * 0.35
    if random.random() < 0.002:
        s += random.uniform(-1, 1)
    static.append(s)
save("radio_static_loop.wav", scale(loopable(lowpass(static, 0.55), 1102), 0.8))

# --- Gunshot (0.45s): noise crack + low thump ---
n = int(SR * 0.45)
crack = [random.uniform(-1, 1) * math.exp(-i / (SR * 0.035)) for i in range(n)]
thump = [math.sin(2 * math.pi * (90 - 45 * i / n) * i / SR) * math.exp(-i / (SR * 0.09))
         for i in range(n)]
save("gunshot.wav", scale(mix(crack, scale(thump, 0.9)), 0.95))

# --- Dry fire click ---
n = int(SR * 0.14)
click = [random.uniform(-1, 1) * math.exp(-i / (SR * 0.008)) for i in range(n)]
click2 = [0.0] * int(SR * 0.05) + [random.uniform(-1, 1) * math.exp(-i / (SR * 0.01))
                                   for i in range(n - int(SR * 0.05))]
save("dry_fire.wav", scale(mix(click, click2), 0.6))

# --- Reload: magazine out, in, slide ---
n = int(SR * 0.7)
parts = []
for start, dur, gain in ((0.0, 0.05, 0.5), (0.28, 0.06, 0.7), (0.5, 0.09, 0.9)):
    seg = [0.0] * int(SR * start) + [
        random.uniform(-1, 1) * math.exp(-i / (SR * 0.015)) * gain
        for i in range(int(SR * dur))]
    parts.append(seg)
save("reload.wav", scale(mix(*parts), 0.8))

# --- Footstep: soft ground thud ---
n = int(SR * 0.22)
step = lowpass([random.uniform(-1, 1) for _ in range(n)], 0.08)
step = [s * math.exp(-i / (SR * 0.05)) for i, s in enumerate(step)]
save("footstep.wav", scale(step, 2.2))

# --- Creature groan (1.6s): detuned low sweep with breath noise ---
n = int(SR * 1.6)
env = envelope(n, SR // 3, SR // 2)
groan = []
for i in range(n):
    f = 82 - 26 * (i / n) + 6 * math.sin(2 * math.pi * 5 * i / SR)
    s = (math.sin(2 * math.pi * f * i / SR)
         + 0.6 * math.sin(2 * math.pi * f * 1.5 * i / SR)
         + 0.25 * random.uniform(-1, 1))
    groan.append(s * env[i])
save("creature_groan.wav", scale(lowpass(groan, 0.35), 0.55))

# --- Door creak (1.2s): slow pitch-bent squeak ---
n = int(SR * 1.2)
env = envelope(n, SR // 5, SR // 3)
creak = []
phase = 0.0
for i in range(n):
    f = 320 + 260 * math.sin(2 * math.pi * 0.8 * i / SR) + 40 * math.sin(2 * math.pi * 13 * i / SR)
    phase += 2 * math.pi * f / SR
    creak.append(math.sin(phase) * 0.5 * env[i] * (0.7 + 0.3 * math.sin(2 * math.pi * 23 * i / SR)))
save("door_creak.wav", scale(creak, 0.7))

# --- Pickup chime ---
n = int(SR * 0.45)
chime = [(math.sin(2 * math.pi * 880 * i / SR) + 0.5 * math.sin(2 * math.pi * 1320 * i / SR))
         * math.exp(-i / (SR * 0.12)) for i in range(n)]
save("pickup.wav", scale(chime, 0.45))

# --- Hurt thud + gasp noise ---
n = int(SR * 0.4)
hurt = [math.sin(2 * math.pi * 65 * i / SR) * math.exp(-i / (SR * 0.1)) for i in range(n)]
gasp = [random.uniform(-1, 1) * math.exp(-i / (SR * 0.06)) * 0.4 for i in range(n)]
save("hurt.wav", scale(mix(hurt, lowpass(gasp, 0.3)), 0.9))

# --- Cutscene drone / music pad loop (8s): minor chord, slow swell ---
n = SR * 8
pad = []
for i in range(n):
    swell = 0.65 + 0.35 * math.sin(2 * math.pi * i / n * 2 - math.pi / 2)
    s = sum(math.sin(2 * math.pi * f * i / SR) for f in (110.0, 130.81, 164.81, 220.0))
    pad.append(s * 0.16 * swell)
save("cutscene_drone_loop.wav", loopable(pad, 4410))

print("done ->", os.path.normpath(OUT))
