#pragma once

#include "Wave.h"

#include <cstdint>
#include <filesystem>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace Neuron
{

  /// One sound and how to play it. The settings and their defaults are those of Audio.json (ADR-009).
  struct SoundType
  {
    std::string name;
    Wave wave;
    float volume = 1.0F;         // One plays the file as it is.
    float pitchVariation = 0.0F; // 0.1 plays it up to 10% higher or lower, so that a sound that comes often does not tire.
    std::uint32_t maxVoices = 4; // How many of it may sound at once. One more takes the place of the oldest.

    bool isLooping = false;
    std::uint32_t loopFirstFrame = 0; // What is before it plays once.
    std::uint32_t loopFrameCount = 0; // Zero goes on to the end of the file.
    float fadeSeconds = 0.1F;         // How long a loop takes to come and to go.

    bool isPositional = true; // It comes from a place. Otherwise it is everywhere, like music.
    float nearUnits = 50.0F;  // Up to here it is as loud as it gets.
    float farUnits = 500.0F;  // From here on nobody hears it.
  };

  struct SoundBank
  {
    float masterVolume = 1.0F;
    std::vector<SoundType> sounds;
  };

  /// Reads a file such as Audio.json and every .wav file it names, seen from its own directory. The sounds come out in the order of _names.
  /// Throws std::runtime_error that names the sound when one of them is missing, when there is one that is not in _names, or when a
  /// setting makes no sense.
  [[nodiscard]] SoundBank LoadSoundBank(const std::filesystem::path& _filePath, std::span<const std::string_view> _names);

} // namespace Neuron
