#pragma once

#include "BattleMessages.h"
#include "FlightModel.h"
#include "Raider.h"
#include "RockField.h"

#include <DirectXMath.h>

#include <array>
#include <cstddef>
#include <vector>

namespace Game
{

/// The fight of the first test: one commander and two Raiders between the rocks. Nothing here ever stands still for an order.
class Battle
{
public:
  static constexpr float SHIP_RADIUS_UNITS = 13.0F;
  static constexpr float CANNON_RANGE_UNITS = 190.0F;
  static constexpr float CANNON_HALF_ARC_RADIANS = 0.56F; // 32 degrees to either side, as in the pause study.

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

  void Restart();
  void FlyShip(const FlightInput& _input);
  void StepOrders(const BattleCommand& _command);
  void FinishOrder(Station _station);
  void StepRaider(Raider& _raider);
  void UpdateTracks();
  void MarkTarget(bool _wantsNext);
  void StepCannon();
  void StepBolts();
  void StepBursts();
  [[nodiscard]] RaiderSenses SensesOf(const Raider& _raider) const noexcept;
  [[nodiscard]] DirectX::XMVECTOR CannonDirection(const Raider& _target) const noexcept;
  [[nodiscard]] AimState Aim() const noexcept;
  [[nodiscard]] HeatState Heat() const noexcept;
  void HurtShip(float _damage, const DirectX::XMFLOAT2& _from) noexcept;
  [[nodiscard]] bool HitWithBolt(const Bolt& _bolt);

  std::vector<Rock> m_rocks;
  std::vector<Raider> m_raiders;
  std::array<Track, RAIDER_COUNT> m_tracks{};
  std::vector<Bolt> m_bolts;
  std::vector<Burst> m_bursts;

  Outcome m_outcome = Outcome::Waiting;
  float m_elapsedSeconds = 0.0F;
  ShipState m_ship;
  float m_hull = 0.0F;
  float m_shield = 0.0F;
  float m_heat = 0.0F;
  float m_cannonHealth = 0.0F;
  float m_engineHealth = 0.0F;
  float m_overheatedSeconds = 0.0F;
  float m_sinceHurtSeconds = 0.0F;
  float m_reloadSeconds = 0.0F;
  bool m_isHoldingFire = false;
  bool m_isHeavyShotReady = false;
  bool m_isSeen = false;
  std::size_t m_markedIndex = RAIDER_COUNT;

  std::array<float, STATION_COUNT> m_orderSeconds{}; // How long an order is running. Below zero: none.
  float m_focusSeconds = 0.0F;
  std::uint32_t m_decoyCount = 0;
  float m_decoySeconds = 0.0F; // How long the decoy still burns.
  DirectX::XMFLOAT2 m_decoyPosition{};
};

} // namespace Game
