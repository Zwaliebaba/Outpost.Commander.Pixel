#pragma once

#include "CombatShip.h"
#include "Salvage.h"

#include <DirectXMath.h>

#include <cstdint>
#include <span>

namespace Game
{

/// What happened in one tick, for whoever has to react to it.
enum class SalvageEvent : std::uint8_t
{
  None,
  Taken,
  FittedOne
};

/// The two finds of one commander, from the wreck to the hull of their ship. Whatever happens, neither of them is ever lost.
class SalvageRun
{
public:
  /// Plays one tick: the cable, the bench and dropping what is on board.
  SalvageEvent Step(CombatShip& _ship, const BattleCommand& _command, std::span<const Rock> _rocks) noexcept;
  /// The ship is gone. Everything that was in it floats where it was.
  void LoseShip(const DirectX::XMFLOAT2& _place) noexcept;

  [[nodiscard]] const FindList& Finds() const noexcept
  {
    return m_finds;
  }
  /// From zero to one, while the cable or the bench is at work.
  [[nodiscard]] float WorkFraction() const noexcept
  {
    return m_workFraction;
  }

private:
  void LookForWreck(const CombatShip& _ship, std::span<const Rock> _rocks) noexcept;
  void Drop(CombatShip& _ship, const DirectX::XMFLOAT2& _place) noexcept;
  [[nodiscard]] bool Work(float _seconds) noexcept;

  FindList m_finds{};
  float m_workFraction = 0.0F;
};

} // namespace Game
