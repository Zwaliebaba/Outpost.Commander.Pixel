# ADR-009: Sound with XAudio2, described by Audio.json

30 December 2026. Accepted. Stefan asked for XAudio2, 3D sound, `.wav` files that play once or loop, and `OutpostCommander/Assets/Audio.json` that says how. The rest follows from it.

## Context

The game needs sound that comes from a place, and it must be possible to change a sound without changing code.

## Decision

**`Audio.json` has one entry for every sound of the game.** The names are those of `SoundId` in `GameApp/GameSounds.h`. File names count from the directory of `Audio.json`; ours are in `Assets/Audio/`.

```json
{ "masterVolume": 0.8, "sounds": { "Engine": { "file": "Audio/Engine.wav", "loop": true, "volume": 0.2 } } }
```

| Setting | Default | Meaning |
|---|---|---|
| `file` | required | PCM of 8, 16, 24 or 32 bits or 32-bit float, one or two channels, no compression |
| `loop` | `false` | Goes on for as long as the game asks for it |
| `loopStartSeconds`, `loopEndSeconds` | whole file | The part that repeats. What is before it plays once |
| `fadeSeconds` | 0.1 | How long a loop takes to come and to go |
| `positional` | `true` | Comes from a place in the region, and must be mono. `false` is for background and music |
| `nearUnits`, `farUnits` | 50, 500 | Full volume up to the first, silence from the second |
| `volume` | 1 | 0 to 4 |
| `pitchVariation` | 0 | 0.1 plays it up to 10% higher or lower, differently every time |
| `maxVoices` | 4 | How many at once. One more replaces the oldest |

**A mistake in the file stops the game with a message that names the sound**, as a missing texture does. That includes a setting that does not exist, because a typing error that does nothing costs more time.

**A frame of sound is a list, like a frame of sprites.** `BattleSounds` compares two snapshots and makes the list; `SoundEngine` plays it. A loop must be in the list in every frame and fades out when it is not, so nothing can be left on by mistake. The server sends no sounds. The engine of a Raider is heard only while it is seen, or the ears would find what the scanner cannot.

**X3DAudio finds the direction, and the game the loudness.** The ears are on the ship and look up the screen, so right on the screen is right in the ears. With two speakers the quieter one always gets a quarter of the louder one, because a sound in one ear only is unpleasant on headphones.

**Without a sound device the game runs in silence** and looks again every five seconds. The same happens when the device is pulled out.

**JSON is read by `NeuronCore/Json.h`, which is ours.** Nothing from third parties is allowed (R14 in `AGENTS.md`). `Windows.Data.Json` was the alternative; it brings C++/WinRT into the engine and does not say on which line a mistake is.

## Consequences

- All `.wav` files are in memory from the start. That is 2.1 MB for fourteen files (sizes on disk). Long music needs streaming, about 10 MB for each minute otherwise.
- `Tools/BakeSounds.py` makes the files. They are placeholders, and nobody has judged them by ear yet.
- Adding a sound is a name in `SoundId`, an entry in `Audio.json`, and the file in the two project files of the executable and of `GameAppTests`. `SOUND_COUNT` and the names in `GameSounds.cpp` go along. Replacing one is only the file.
- There is no Doppler effect, no echo, and no virtual surround for headphones. Front and back sound the same on two speakers.
