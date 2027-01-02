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
    TakenFromWreck // For the first time in this round. Fetching something again calls nobody.
  };

  /// The finds of one commander, from the wreck to the place on their ship. Whatever happens, none of them is ever lost and none exists twice.
  class SalvageRun
  {
  public:
    SalvageRun() noexcept = default;
    /// With what the commander brought along.
    explicit SalvageRun(const Belongings& _belongings) noexcept;

    /// Plays one tick outside: the cable, and dropping what was taken last. As long as the wreck is not open, everything in it stays there.
    SalvageEvent Step(CombatShip& _ship, const BattleCommand& _command, std::span<const Rock> _rocks, bool _isWreckOpen = true) noexcept;
    /// Plays one tick in the station: whatever is in the hold goes into storage, and the commander changes what is on the ship.
    /// Nothing is in reach any more.
    void LetGo() noexcept;
    void StepInHangar(CombatShip& _ship, const BattleCommand& _command) noexcept;
    /// What the Raiders left in the stores at home goes into storage. Only the first time.
    void FindInStores() noexcept;
    /// The ship is gone. Everything that was in it and on it floats where it was. What another ship in the hangar wears stays there.
    void LoseShip(const DirectX::XMFLOAT2& _place, const FindSet& _fitted) noexcept;
    /// What was in the hold is in storage, and whatever still floats lies in the wreck again.
    void BeginRound() noexcept;
    /// Tells the ship what is in its hold and what is fitted to it.
    void Load(CombatShip& _ship) const noexcept;

    [[nodiscard]] const FindList& Finds() const noexcept
    {
      return m_finds;
    }
    /// Whether something still lies in the wreck that nobody touched in this round.
    [[nodiscard]] bool HasMoreInWreck() const noexcept;
    /// Whether something is at home or on the ship.
    [[nodiscard]] bool OwnsAny() const noexcept;
    /// From zero to one, while the cable is at work.
    [[nodiscard]] float WorkFraction() const noexcept
    {
      return m_workFraction;
    }
    /// How often this ship brought something home. It starts over after 255.
    [[nodiscard]] std::uint8_t HangarVisits() const noexcept
    {
      return m_hangarVisits;
    }

  private:
    void LookForWreck(const CombatShip& _ship, std::span<const Rock> _rocks) noexcept;
    void DropLast(const DirectX::XMFLOAT2& _place) noexcept;
    void Unload() noexcept;
    /// From storage to its place on the ship, or back. What was at that place goes into storage.
    void Change(FindKind _kind) noexcept;
    [[nodiscard]] bool Work(float _seconds) noexcept;

    FindList m_finds{};
    FindSet m_taken; // In this round.
    float m_workFraction = 0.0F;
    std::uint8_t m_hangarVisits = 0;
  };

} // namespace Game
