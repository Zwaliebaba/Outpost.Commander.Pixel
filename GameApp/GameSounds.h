#pragma once

#include "SoundBank.h"

#include <cstddef>
#include <cstdint>
#include <filesystem>

namespace Game
{

  /// Each has an entry of the same name in Assets/Audio.json, which says what file it is and how it plays.
  enum class SoundId : std::uint8_t
  {
    SpaceBackground, // Loops from here on.
    StationInside,
    Engine,
    CannonShot, // And from here on they play once.
    LanceShot,
    BurnerLaunch,
    RaiderShot,
    Dodge,
    Overheated,
    AttackWarning,
    ShipHit,
    Impact,
    Explosion,
    Taken,
    Recovered,
    Fitted,
    Generator,
    StationWakes,
    Victory,
    HomeSafe,
    StationLights
  };
  inline constexpr std::size_t SOUND_COUNT = 21;

  /// The sounds in the order of SoundId. Throws std::runtime_error when Audio.json or a .wav file is missing or makes no sense, or when a
  /// sound loops that should not, or the other way around.
  [[nodiscard]] Neuron::SoundBank LoadGameSounds(const std::filesystem::path& _audioFile);

} // namespace Game
