#include "pch.h"

#include "GameSounds.h"

#include <format>
#include <stdexcept>

namespace Game
{

  Neuron::SoundBank LoadGameSounds(const std::filesystem::path& _audioFile)
  {
    constexpr std::array<std::string_view, SOUND_COUNT> NAMES{
      "SpaceBackground", "StationInside", "Engine",        "CannonShot",   "LanceShot", "BurnerLaunch", "RaiderShot",
      "Dodge",           "Overheated",    "AttackWarning", "ShipHit",      "Impact",    "Explosion",    "Taken",
      "Recovered",       "Fitted",        "Generator",     "StationWakes", "Victory",   "HomeSafe",     "StationLights",
    };
    Neuron::SoundBank bank = Neuron::LoadSoundBank(_audioFile, NAMES);
    for (std::size_t i = 0; i < SOUND_COUNT; ++i)
    {
      // The code asks for a loop in every frame. The wrong kind would start sixty times a second, or never end.
      const bool mustLoop = i < static_cast<std::size_t>(SoundId::CannonShot);
      if (bank.sounds[i].isLooping != mustLoop)
      {
        throw std::runtime_error(std::format("Audio.json: {} must have \"loop\": {}", NAMES[i], mustLoop));
      }
    }
    return bank;
  }

} // namespace Game
