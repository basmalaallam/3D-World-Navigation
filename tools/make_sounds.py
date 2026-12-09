# Helper script (not part of the C++ program).
# Creates the 8 sound effects in assets/sounds/ by synthesizing them with numpy,
# so no outside sound files (or licences) are needed.
#
# Usage:  python tools/make_sounds.py
import os
import wave
import numpy as np

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "assets", "sounds")
RATE = 44100
rng = np.random.default_rng(7)


def t_axis(seconds):
    return np.arange(int(seconds * RATE)) / RATE


def lowpass(x, amount):
    # simple one-pole low-pass filter (amount 0..1, smaller = darker)
    y = np.zeros_like(x)
    acc = 0.0
    for i in range(len(x)):
        acc += amount * (x[i] - acc)
        y[i] = acc
    return y


def save(name, x, peak=0.8):
    x = x / (np.max(np.abs(x)) + 1e-9) * peak
    data = (x * 32767).astype(np.int16)
    with wave.open(os.path.join(OUT, name), "wb") as f:
        f.setnchannels(1)
        f.setsampwidth(2)
        f.setframerate(RATE)
        f.writeframes(data.tobytes())
    print("saved", name, "%.2f s" % (len(x) / RATE))


def footstep():
    t = t_axis(0.18)
    thump = np.sin(2 * np.pi * 85 * t) * np.exp(-t * 40)
    scuff = lowpass(rng.standard_normal(len(t)), 0.15) * np.exp(-t * 30)
    return thump + 0.6 * scuff


def interact():
    # eerie bell: a few inharmonic partials that fade out
    t = t_axis(1.8)
    x = np.zeros_like(t)
    for f, a, d in [(440, 1.0, 2.5), (659, 0.6, 3.0), (1046, 0.4, 4.0), (1397, 0.25, 5.0)]:
        x += a * np.sin(2 * np.pi * f * t) * np.exp(-t * d)
    return x * (1 - np.exp(-t * 200))


def bump():
    t = t_axis(0.35)
    x = np.sin(2 * np.pi * 55 * t) * np.exp(-t * 18)
    x += 0.5 * lowpass(rng.standard_normal(len(t)), 0.05) * np.exp(-t * 25)
    return x


def camera():
    t = t_axis(0.12)
    click = np.sin(2 * np.pi * 1800 * t) * np.exp(-t * 90)
    click += 0.6 * np.sin(2 * np.pi * 2600 * t) * np.exp(-np.maximum(t - 0.05, 0) * 120) * (t > 0.05)
    return click


def flashlight():
    t = t_axis(0.1)
    x = rng.standard_normal(len(t)) * np.exp(-t * 120)
    x += 0.5 * np.sin(2 * np.pi * 900 * t) * np.exp(-t * 80)
    return x


def switch_scene():
    # dark whoosh: filtered noise that swells and fades, with a falling tone
    t = t_axis(1.4)
    env = np.sin(np.pi * t / t[-1]) ** 2
    noise = lowpass(rng.standard_normal(len(t)), 0.08) * env
    freq = 300 * np.exp(-t * 1.2)
    tone = 0.3 * np.sin(2 * np.pi * np.cumsum(freq) / RATE) * env
    return noise + tone


def horror():
    # dissonant chord stab with a rising screech
    t = t_axis(2.5)
    env = (1 - np.exp(-t * 60)) * np.exp(-t * 1.3)
    x = np.zeros_like(t)
    for f in [110, 116.5, 155.6, 233]:   # clashing notes
        x += np.sign(np.sin(2 * np.pi * f * t)) * 0.25 + np.sin(2 * np.pi * f * 2.01 * t) * 0.3
    screech_f = 900 + 600 * t
    x += 0.4 * np.sin(2 * np.pi * np.cumsum(screech_f) / RATE) * np.sin(2 * np.pi * 7 * t)
    return lowpass(x, 0.35) * env


def music():
    # 32-second ambient drone that loops cleanly (every partial repeats a whole number
    # of times in 32 s, and the slow changes use periods that divide 32 s)
    seconds = 32
    t = t_axis(seconds)
    x = np.zeros_like(t)
    for f in [55.0, 82.5, 110.0, 164.0625]:
        cycles = round(f * seconds)
        f = cycles / seconds
        swell = 0.6 + 0.4 * np.sin(2 * np.pi * t / 16 + f)
        x += np.sin(2 * np.pi * f * t) * swell
    wind = lowpass(rng.standard_normal(len(t)), 0.02)
    wind *= 0.6 + 0.4 * np.sin(2 * np.pi * t / 8)
    x = x / np.max(np.abs(x)) + 1.5 * wind / np.max(np.abs(wind))
    # far-away bell every 8 seconds
    for start in range(0, seconds, 8):
        tt = t - start - 3
        mask = tt >= 0
        x[mask] += 0.5 * np.sin(2 * np.pi * 311 * tt[mask]) * np.exp(-tt[mask] * 1.5)
    # smooth the loop point
    fade = int(0.05 * RATE)
    ramp = np.linspace(0, 1, fade)
    x[:fade] = x[:fade] * ramp + x[-fade:] * (1 - ramp)
    return x[:-fade]


if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    save("footstep.wav", footstep(), 0.6)
    save("interact.wav", interact())
    save("bump.wav", bump())
    save("camera.wav", camera(), 0.5)
    save("flashlight.wav", flashlight(), 0.5)
    save("switch.wav", switch_scene())
    save("horror.wav", horror(), 0.9)
    save("music.wav", music(), 0.45)
