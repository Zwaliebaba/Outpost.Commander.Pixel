#pragma once

#include "BattleMessages.h"
#include "FlightModel.h"
#include "Raider.h"
#include "RockField.h"

#include <DirectXMath.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace Game
{

/// The fight of the first test: one commander and three Raiders between the rocks.
class Battle
{
public:
  static constexpr float SHIP_RADIUS_UNITS = 13.0F;

  Battle();

  /// Plays one tick.
  void Step(const BattleCommand& _command);
  /// What this commander may know. A Raider that is hidden is not in it.
  [[nodiscard]] BattleSnapshot Snapshot() const;

private:
  /// What the commander remembers of one Raider.
  struct Track
  {
    ContactState state = ContactState::Unknown;
    DirectX::XMFLOAT2 position{};
    bool isIdentified = false;
    bool hasPosition = false;
  };

  /// A shot and what only the server knows about it.
  struct LiveShot
  {
    Shot shot;
    std::size_t targetIndex = RAIDER_COUNT; // For a missile. RAIDER_COUNT when it follows nothing.
  };

  void Restart();
  void FlyShip(const FlightInput& _input);
  void UpdateLock(const BattleCommand& _command) noexcept;
  void StepGuns(const BattleCommand& _command);
  void Fire(Weapon _weapon);
  void StepRaider(Raider& _raider);
  void UpdateTracks();
  void StepShots();
  void GuideMissile(LiveShot& _missile) const noexcept;
  [[nodiscard]] bool Hit(const Shot& _shot);
  void StepMines();
  void HurtRaider(Raider& _raider, float _damage);
  void HurtShip(float _damage) noexcept;
  void StepBursts();
  [[nodiscard]] RaiderSenses SensesOf(const Raider& _raider) const noexcept;
  [[nodiscard]] HeatState Heat() const noexcept;
  [[nodiscard]] LockState Lock() const noexcept;
  [[nodiscard]] bool IsSeen(std::size_t _index) const noexcept
  {
    return m_tracks[_index].state == ContactState::Seen;
  }

  std::vector<Rock> m_rocks;
  std::vector<Raider> m_raiders;
  std::array<Track, RAIDER_COUNT> m_tracks{};
  std::vector<LiveShot> m_shots;
  std::vector<Mine> m_mines;
  std::vector<Burst> m_bursts;

  Outcome m_outcome = Outcome::Waiting;
  float m_elapsedSeconds = 0.0F;
  ShipState m_ship;
  float m_hull = 0.0F;
  float m_shield = 0.0F;
  float m_heat = 0.0F;
  float m_sinceHurtSeconds = 0.0F;
  bool m_isSeen = false;
  std::size_t m_lockedIndex = RAIDER_COUNT;
  std::array<float, WEAPON_COUNT> m_cooldownSeconds{};
  float m_sinceShotSeconds = 0.0F;
};

} // namespace Game
