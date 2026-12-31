#!/usr/bin/env python3
"""Makes the .wav files in OutpostCommander/Assets/Audio out of nothing but sums, so no sound of anybody else is in the game.

They are placeholders. Replace any file by a better one of the same name, or name another file in Assets/Audio.json, and take it
out of SOUNDS below. Needs numpy, which does not ship with the game.

    python Tools/BakeSounds.py
"""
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


def lance_charge():
    t = seconds(1)
    return soft_square(2 * np.pi * 220 * t) * 0.3 + np.sin(2 * np.pi * 331 * t) * (0.5 + 0.3 * np.sin(2 * np.pi * 12 * t))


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


SOUNDS = {
    "SpaceBackground": space_background,
    "Engine": engine,
    "LanceCharge": lance_charge,
    "CannonShot": lambda: (sweep(0.16, 1100, 180, soft_square) + noise(0.16, 500, 6000, 4) * 0.5) * fall(0.16, 5),
    "LanceShot": lambda: (sweep(0.6, 2400, 90) + sweep(0.6, 1210, 60, soft_square) * 0.4 + noise(0.6, 800, 9000, 5) * 0.3) * fall(0.6, 5),
    "MissileLaunch": lambda: (noise(0.9, 150, 3500, 6, -0.5) + sweep(0.9, 90, 260) * 0.5) * fall(0.9, 4, 0.05),
    "RaiderShot": lambda: (sweep(0.25, 520, 130, soft_square) + noise(0.25, 200, 2500, 7) * 0.4) * fall(0.25, 5),
    "Dodge": lambda: noise(0.35, 250, 2500, 8, -0.4) * fall(0.35, 4, 0.02),
    "Overheated": lambda: noise(0.9, 3000, 12000, 9) * fall(0.9, 3, 0.02),
    "AttackWarning": attack_warning,
    "ShipHit": lambda: (sweep(0.35, 130, 42) + noise(0.35, 30, 500, 10, -0.7) * 0.6) * fall(0.35, 5),
    "Impact": lambda: (noise(0.14, 700, 8000, 11, -0.4) + sweep(0.14, 600, 150) * 0.4) * fall(0.14, 6),
    "Explosion": lambda: (noise(1.4, 25, 2200, 12, -0.9) + sweep(1.4, 80, 28) * 0.5) * fall(1.4, 5),
    "Taken": lambda: clank(240, 13),
    "Fitted": fitted,
}


def main():
    TARGET.mkdir(parents=True, exist_ok=True)
    for name, make in SOUNDS.items():
        samples = make()
        samples = np.round(samples / np.abs(samples).max() * 0.9 * 32767).astype("<i2")
        with wave.open(str(TARGET / f"{name}.wav"), "wb") as file:
            file.setnchannels(1 if samples.ndim == 1 else samples.shape[1])
            file.setsampwidth(2)
            file.setframerate(RATE)
            file.writeframes(samples.tobytes())
        print(f"{name}.wav: {len(samples) / RATE:.2f} s")


if __name__ == "__main__":
    main()
