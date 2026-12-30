#pragma once

#include "FlightMessages.h"
#include "FlightModel.h"
#include "RockField.h"

#include <DirectXMath.h>

#include <cstddef>
#include <vector>

namespace Game
{

/// The task the flying is tried on: fly between the rocks to each beacon in turn, and keep the nose on it until it is scanned.
/// That is what a fight will ask as well, because weapons fire only along their arc.
class FlightCourse
{
public:
  static constexpr float SCAN_RANGE_UNITS = 150.0F;
  static constexpr float SCAN_HALF_ARC_RADIANS = 0.56F; // 32 degrees to either side, the weapon arc of the pause study.
  static constexpr float SCAN_SECONDS = 1.0F;
  static constexpr float SHIP_RADIUS_UNITS = 13.0F;

  FlightCourse();

  /// Plays one tick.
  void Step(const FlightCommand& _command) noexcept;
  [[nodiscard]] FlightSnapshot Snapshot() const noexcept;

private:
  void Restart() noexcept;
  void Collide() noexcept;
  void Scan() noexcept;
  [[nodiscard]] DirectX::XMVECTOR BeaconPosition(std::size_t _index) const noexcept;
  [[nodiscard]] bool IsFinished() const noexcept
  {
    return m_scannedCount == BEACON_COUNT;
  }

  FlightTuning m_tuning;
  ShipState m_ship;
  std::vector<Rock> m_rocks;
  std::uint32_t m_scannedCount = 0;
  std::uint32_t m_hitCount = 0;
  bool m_isScanning = false;
  bool m_isTouchingRock = false;
  float m_scanSeconds = 0.0F;
  float m_elapsedSeconds = 0.0F;
  float m_orbitSeconds = 0.0F;
  float m_bestSeconds = 0.0F;
};

} // namespace Game
