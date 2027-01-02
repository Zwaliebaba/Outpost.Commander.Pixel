#pragma once

#include "CombatShip.h"
#include "Parts.h"

#include <DirectXMath.h>

#include <span>
#include <vector>

namespace Game
{

  /// The small parts of one commander: what floats for them, what is in the locker, and what is at home.
  class PartsRun
  {
  public:
    PartsRun() noexcept = default;
    /// With what the commander brought along.
    explicit PartsRun(const Parts& _stored) noexcept;

    /// A Raider that this commander hit is destroyed, or a ship with a full locker is lost.
    void Leave(const DirectX::XMFLOAT2& _place, const Parts& _parts);
    /// Plays one tick outside. One pull of the cable takes everything in reach. While the crew is busy with a find, it waits.
    void Step(const CombatShip& _ship, const BattleCommand& _command, bool _isCrewBusy) noexcept;
    /// What floats at the door comes inside with the ship. The dock uses the same key, so nobody could take it there.
    void TakeAt(const DirectX::XMFLOAT2& _door) noexcept;
    /// In the station the locker empties by itself.
    void Unload() noexcept;
    /// The ship is gone, and everything in the locker floats there.
    void LoseShip(const DirectX::XMFLOAT2& _place);
    /// From what is at home. Returns false, and takes nothing, when something is missing or nothing is asked for.
    [[nodiscard]] bool Pay(const Parts& _price) noexcept;
    /// The ship is where nothing of this can be reached.
    void LetGo() noexcept
    {
      m_workFraction = 0.0F;
    }

    [[nodiscard]] const Parts& Locker() const noexcept
    {
      return m_locker;
    }
    [[nodiscard]] const Parts& Stored() const noexcept
    {
      return m_stored;
    }
    /// The oldest first.
    [[nodiscard]] std::span<const PartPile> Piles() const noexcept
    {
      return m_piles;
    }
    /// From zero to one, while the cable is at work.
    [[nodiscard]] float WorkFraction() const noexcept
    {
      return m_workFraction;
    }

  private:
    Parts m_locker;
    Parts m_stored;
    std::vector<PartPile> m_piles;
    float m_workFraction = 0.0F;
  };

} // namespace Game
