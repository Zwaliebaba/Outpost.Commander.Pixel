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
    float damage = 0.0F;
    std::size_t targetIndex = RAIDER_COUNT; // For a missile. RAIDER_COUNT when it follows nothing.
  };

  void Restart();
  void FlyShip(const BattleCommand& _command);
  void StartBurst(const FlightInput& _input) noexcept;
  void StepGuns(const BattleCommand& _command);
  void AddHeat(float _heat) noexcept;
  void XM_CALLCONV Fire(ShotKind _kind, DirectX::FXMVECTOR _direction, float _damage);
  /// The nose, or the Raider that is almost in front of it.
  [[nodiscard]] DirectX::XMVECTOR AimAlongNose(float _unitsPerSecond) const noexcept;
  void LaunchMissile(const DirectX::XMFLOAT2& _aimPosition);
  void StepRaider(Raider& _raider);
  void UpdateTracks();
  void StepShots();
  void GuideMissile(LiveShot& _missile) const noexcept;
  [[nodiscard]] bool Hit(const LiveShot& _live);
  void HurtRaider(Raider& _raider, float _damage);
  void HurtShip(float _damage) noexcept;
  void StepBursts();
  [[nodiscard]] RaiderSenses SensesOf(const Raider& _raider) const noexcept;
  [[nodiscard]] HeatState Heat() const noexcept;
  [[nodiscard]] bool IsSeen(std::size_t _index) const noexcept
  {
    return m_tracks[_index].state == ContactState::Seen;
  }

  std::vector<Rock> m_rocks;
  std::vector<Raider> m_raiders;
  std::array<Track, RAIDER_COUNT> m_tracks{};
  std::vector<LiveShot> m_shots;
  std::vector<Burst> m_bursts;

  Outcome m_outcome = Outcome::Waiting;
  float m_elapsedSeconds = 0.0F;
  ShipState m_ship;
  float m_hull = 0.0F;
  float m_shield = 0.0F;
  float m_heat = 0.0F;
  float m_sinceHurtSeconds = 0.0F;
  bool m_isSeen = false;
  bool m_isOverheated = false;
  float m_cannonSeconds = 0.0F; // Until the next shot.
  float m_sinceShotSeconds = 0.0F;
  float m_lanceSeconds = 0.0F; // How long the lance has been charging.
  float m_slotSeconds = 0.0F;  // Until the special slot is ready.
  float m_burstSeconds = 0.0F; // How long the burst still lasts.
  float m_sinceBurstSeconds = 0.0F;
  DirectX::XMFLOAT2 m_burstVelocity{};
  float m_sinceAttackSeconds = 0.0F; // Since a Raider last began one.
};

} // namespace Game
