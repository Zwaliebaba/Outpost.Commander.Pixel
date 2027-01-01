#!/usr/bin/env python3
"""Makes the .wav files in OutpostCommander/Assets/Audio out of nothing but sums, so no sound of anybody else is in the game.

They are placeholders. Replace any file by a better one of the same name, or name another file in Assets/Audio.json, and take it
out of SOUNDS below. Needs numpy, which does not ship with the game.

    python Tools/BakeSounds.py StationLights Generator

Without names it makes all of them, also those that were edited by hand after this made them.
"""
import sys
import wave
from pathlib import Path

import numpy as np

RATE = 32000
TARGET = Path(__file__).resolve().parent.parent / "OutpostCommander" / "Assets" / "Audio"


def seconds(length):
    return np.arange(int(length * RATE)) / RATE


def noise(length, low, high, seed, tilt=0.0):
    """Noise between two frequencies. It fits onto its own beginning without a click, so it can loop."""
    count = int(length * RATE)
    frequencies = np.fft.rfftfreq(count, 1 / RATE)
    inside = (frequencies >= low) & (frequencies <= high)
    phases = np.random.default_rng(seed).uniform(0, 2 * np.pi, frequencies.size)
    spectrum = np.where(inside, np.exp(1j * phases) * np.maximum(frequencies, 1.0) ** tilt, 0)
    samples = np.fft.irfft(spectrum, count)
    return samples / np.abs(samples).max()


def sweep(length, start, end, shape=np.sin):
    """A tone that goes from one pitch to another."""
    pitch = start * (end / start) ** (seconds(length) / length)
    return shape(2 * np.pi * np.cumsum(pitch) / RATE)


def fall(length, speed, attack=0.002):
    """Loud at once, and then dying away to silence."""
    t = seconds(length)
    return np.minimum(t / attack, 1) * np.exp(-speed * t / length) * np.minimum((length - t) / 0.01, 1)


def soft_square(phase):
    return np.tanh(3 * np.sin(phase))


def space_background():
    length = 12
    t = seconds(length)
    sides = []
    for seed, beat in ((1, 1), (2, -1)):
        # Whole numbers of waves in the loop, a little apart left and right.
        drone = sum(np.sin(2 * np.pi * (tone + beat * k) / length * t) / (k + 1) for k, tone in enumerate((660, 990, 1326)))
        swell = 0.6 + 0.4 * np.sin(2 * np.pi * t / length + seed)
        sides.append(noise(length, 30, 700, seed, -1.0) * 0.7 + drone * 0.15 * swell)
    return np.stack(sides, axis=1)


def engine():
    t = seconds(2)
    tone = sum(np.sin(2 * np.pi * 55 * k * t) / k for k in range(1, 7))
    return noise(2, 50, 900, 3, -0.6) * 0.8 + tone * 0.25


def attack_warning():
    beep = sweep(0.09, 880, 880, soft_square) * fall(0.09, 1.5)
    return np.concatenate([beep, np.zeros(int(0.04 * RATE)), beep])


def clank(pitch, seed):
    """Metal that locks onto metal."""
    ring = sum(sweep(0.5, pitch * k, pitch * k) / k for k in (1, 2.76, 5.4))
    return (ring + noise(0.5, 800, 9000, seed) * 0.8 * fall(0.5, 25)) * fall(0.5, 7)


def fitted():
    # Two clanks, and then a hum that rises: it has power.
    hum = sweep(0.9, 110, 440, soft_square) * 0.5 * np.minimum(seconds(0.9) / 0.3, 1) * fall(0.9, 2)
    return np.concatenate([clank(300, 14)[: int(0.22 * RATE)], clank(380, 15)[: int(0.3 * RATE)], hum])


def over(length, parts):
    """Several sounds on top of each other, each from its own second."""
    samples = np.zeros(int(length * RATE))
    for start, part in parts:
        first = int(start * RATE)
        samples[first : first + len(part)] += part[: len(samples) - first]
    return samples


def station_lights():
    # A heavy switch, and then one lamp after another, each deeper in the station and softer than the one before.
    length = 3.6
    parts = [(0.0, clank(150, 20) * 1.1)]
    for lamp in range(5):
        buzz = sweep(0.3, 240, 240, soft_square) * fall(0.3, 6) * 0.5
        volume = 0.85 ** lamp
        parts += [(0.5 + 0.38 * lamp, clank(520 - 45 * lamp, 21 + lamp) * 0.45 * volume), (0.54 + 0.38 * lamp, buzz * volume)]
    t = seconds(length)
    hum = sum(np.sin(2 * np.pi * 60 * k * t) / k for k in (1, 2, 3)) * 0.2
    return over(length, parts + [(0.0, hum * np.clip((t - 0.5) / 1.5, 0, 1) * np.clip((length - t) / 1.0, 0, 1))])


def generator():
    # It turns over three times, and the third time it runs.
    length = 2.4
    t = seconds(length)
    run = (sweep(length, 28, 62, soft_square) * 0.5 + noise(length, 40, 500, 30, -0.6) * 0.5) * np.clip((t - 0.7) / 0.6, 0, 1)
    coughs = [(0.25 * k, (sweep(0.22, 50, 30, soft_square) + noise(0.22, 40, 700, 31 + k) * 0.6) * fall(0.22, 4) * 0.8) for k in range(3)]
    return over(length, coughs + [(0.0, run * np.clip((length - t) / 0.9, 0, 1))])


LAMP_SECONDS = (0.6, 1.2, 1.8)  # When StationView lights the three lamps over the beds, counted from the switch.
D3, A3, D4, FSHARP4, A4, D5 = 146.83, 220.0, 293.66, 369.99, 440.0, 587.33  # The key moments share these, so that they belong together.


def bell(pitch, length):
    """A clear tone that rings out. The higher parts die first."""
    parts = ((1, 1.0, 5), (2, 0.45, 8), (3, 0.2, 12), (4.2, 0.1, 18))
    return sum(sweep(length, pitch * k, pitch * k) * volume * fall(length, speed, 0.004) for k, volume, speed in parts)


def pad(pitch, length, rise):
    """A warm tone that swells and goes, a little out of tune with itself."""
    t = seconds(length)
    tone = sum(np.sin(2 * np.pi * pitch * k * detune * t) / k**2 for k in (1, 2, 3, 4) for detune in (0.997, 1.003))
    return tone * 0.5 * np.minimum(t / rise, 1) * np.minimum((length - t) / (length * 0.5), 1)


def station_inside():
    # Air, and machines far away. It is what silence sounds like where somebody could live.
    length = 10
    t = seconds(length)
    hum = sum(np.sin(2 * np.pi * 60 * k * t) * volume for k, volume in ((1, 1.0), (2, 0.5), (3, 0.25), (5, 0.1)))
    sides = []
    for seed in (40, 41):
        breath = 0.8 + 0.2 * np.sin(2 * np.pi * t / length + seed)
        sides.append(noise(length, 90, 1600, seed, -0.7) * 1.2 * breath + hum * 0.18)
    return np.stack(sides, axis=1)


def station_wakes():
    # A relay for every lamp, and under it the machines that come up to speed and stay there until StationInside has taken over.
    length = 5.2
    t = seconds(length)
    speed = np.clip((t - 0.3) / 2.1, 0, 1)
    pitch = 24 + 96 * speed**1.5
    turning = soft_square(2 * np.pi * np.cumsum(pitch) / RATE) * 0.3 + np.sin(4 * np.pi * np.cumsum(pitch) / RATE) * 0.3
    air = noise(length, 90, 2400, 42, -0.5) * 0.9 * speed
    machines = (turning * np.minimum(speed * 4, 1) + air) * np.clip((length - t) / 2.4, 0, 1)
    relays = [(lamp, (clank(210 - 25 * i, 43 + i) + sweep(0.5, 95, 45) * fall(0.5, 6) * 1.4) * 0.8) for i, lamp in enumerate(LAMP_SECONDS)]
    return over(length, [(0.0, machines)] + relays)


def victory():
    # It lets the explosion speak first, and then it climbs.
    notes = ((0.7, D4, 1.2), (0.95, FSHARP4, 1.2), (1.2, A4, 1.2), (1.45, D5, 2.0))
    parts = [(start, bell(pitch, length)) for start, pitch, length in notes]
    chord = sum(pad(pitch, 2.3, 0.25) for pitch in (D3, A3, D4, FSHARP4)) * 0.3
    return over(3.8, parts + [(1.45, chord)])


def recovered():
    return over(0.95, [(0.0, bell(A4, 0.6) * 0.8), (0.13, bell(D5, 0.8))])


def home_safe():
    # Two clamps, the air that comes in, and a chord that has arrived.
    air = noise(0.9, 1200, 9000, 46, -0.4) * fall(0.9, 4, 0.08) * 0.5
    chord = sum(pad(pitch, 2.0, 0.35) for pitch in (D3, A3, D4, FSHARP4)) * 0.45
    return over(2.7, [(0.0, clank(160, 47) * 0.7), (0.16, clank(130, 48) * 0.8), (0.35, air), (0.6, chord), (0.6, bell(D4, 1.6) * 0.5)])


SOUNDS = {
    "SpaceBackground": space_background,
    "StationInside": station_inside,
    "Engine": engine,
    "CannonShot": lambda: (sweep(0.16, 1100, 180, soft_square) + noise(0.16, 500, 6000, 4) * 0.5) * fall(0.16, 5),
    "LanceShot": lambda: (sweep(0.6, 2400, 90) + sweep(0.6, 1210, 60, soft_square) * 0.4 + noise(0.6, 800, 9000, 5) * 0.3) * fall(0.6, 5),
    "BurnerLaunch": lambda: (noise(0.9, 150, 3500, 6, -0.5) + sweep(0.9, 90, 260) * 0.5) * fall(0.9, 4, 0.05),
    "RaiderShot": lambda: (sweep(0.25, 520, 130, soft_square) + noise(0.25, 200, 2500, 7) * 0.4) * fall(0.25, 5),
    "Dodge": lambda: noise(0.35, 250, 2500, 8, -0.4) * fall(0.35, 4, 0.02),
    "Overheated": lambda: noise(0.9, 3000, 12000, 9) * fall(0.9, 3, 0.02),
    "AttackWarning": attack_warning,
    "ShipHit": lambda: (sweep(0.35, 130, 42) + noise(0.35, 30, 500, 10, -0.7) * 0.6) * fall(0.35, 5),
    "Impact": lambda: (noise(0.14, 700, 8000, 11, -0.4) + sweep(0.14, 600, 150) * 0.4) * fall(0.14, 6),
    "Explosion": lambda: (noise(1.4, 25, 2200, 12, -0.9) + sweep(1.4, 80, 28) * 0.5) * fall(1.4, 5),
    "Taken": lambda: clank(240, 13),
    "Recovered": recovered,
    "Fitted": fitted,
    "Generator": generator,
    "StationWakes": station_wakes,
    "Victory": victory,
    "HomeSafe": home_safe,
    "StationLights": station_lights,
}


def main():
    TARGET.mkdir(parents=True, exist_ok=True)
    for name in sys.argv[1:] or SOUNDS:
        samples = SOUNDS[name]()
        samples = np.round(samples / np.abs(samples).max() * 0.9 * 32767).astype("<i2")
        with wave.open(str(TARGET / f"{name}.wav"), "wb") as file:
            file.setnchannels(1 if samples.ndim == 1 else samples.shape[1])
            file.setsampwidth(2)
            file.setframerate(RATE)
            file.writeframes(samples.tobytes())
        print(f"{name}.wav: {len(samples) / RATE:.2f} s")


if __name__ == "__main__":
    main()
