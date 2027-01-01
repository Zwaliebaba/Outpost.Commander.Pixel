#pragma once

#include "BattleMessages.h"
#include "GameSounds.h"
#include "SoundEngine.h"

#include <DirectXMath.h>

#include <optional>
#include <span>
#include <vector>

namespace Game
{

  /// Turns what the server last told into what there is to hear, as BattleView does for what there is to see.
  ///
  /// The server sends no sounds. What happened is found by comparing a picture with the one before it.
  class BattleSounds
  {
  public:
    /// Call once per frame, with the same picture that is drawn.
    [[nodiscard]] std::span<const Neuron::SoundCue> Listen(const BattleSnapshot& _state, float _frameSeconds);
    /// The ears are on the ship and look up the screen, so what is on the right of the picture is heard on the right.
    [[nodiscard]] static Neuron::SoundListener ListenerOf(const BattleSnapshot& _state) noexcept;

  private:
    void Add(SoundId _sound, const DirectX::XMFLOAT2& _place, float _volume = 1.0F, float _pitch = 1.0F, std::uint32_t _sourceKey = 0);
    void AddLoops(const BattleSnapshot& _state);
    void AddOwnShip(const BattleSnapshot& _state, const BattleSnapshot& _before, float _frameSeconds);
    void AddRecovered(const DirectX::XMFLOAT2& _place);
    void AddShotsOfOthers(const BattleSnapshot& _state, const BattleSnapshot& _before, float _frameSeconds);
    void AddStation(const BattleSnapshot& _state, const BattleSnapshot& _before);
    void AddVictory(const BattleSnapshot& _state, const BattleSnapshot& _before);
    void AddMarks(const BattleSnapshot& _state, const BattleSnapshot& _before);
    void AddBursts(const BattleSnapshot& _state, const BattleSnapshot& _before, float _frameSeconds);

    std::vector<Neuron::SoundCue> m_cues;
    std::optional<BattleSnapshot> m_before; // Empty until the first frame.
  };

} // namespace Game
