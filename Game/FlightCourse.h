#pragma once

#include "FlightModel.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace Game
{

struct Rock
{
  Vector2 position;
  float radiusUnits = 0.0F;
  std::uint32_t spriteIndex = 0;
};

/// A beacon stands still or circles around its anchor.
struct Beacon
{
  Vector2 anchor;
  float orbitUnits = 0.0F;
};

/// The task both ways of steering are tried on: fly between the rocks to each beacon in turn, and keep the nose on it until it is scanned.
/// That is what a fight will ask as well, because weapons fire only along their arc.
class FlightCourse
{
public:
  static constexpr std::size_t BEACON_COUNT = 8;
  static constexpr float SCAN_RANGE_UNITS = 150.0F;
  /// 32 degrees to either side, the weapon arc of the pause study. Much narrower and steering by screen cannot do it: eight directions
  /// on a 2:1 screen lie up to 63 degrees apart in the world.
  static constexpr float SCAN_HALF_ARC_RADIANS = 0.56F;
  static constexpr float SCAN_SECONDS = 1.0F;
  static constexpr float SHIP_RADIUS_UNITS = 13.0F;

  FlightCourse();

  /// Back to the start, with the same steering.
  void Restart() noexcept;
  /// The other way of steering, from the start.
  void SwitchSteering() noexcept;
  void Step(const FlightInput& _input, float _stepSeconds) noexcept;

  [[nodiscard]] const ShipState& Ship() const noexcept
  {
    return m_ship;
  }
  [[nodiscard]] SteeringMode Steering() const noexcept
  {
    return m_steering;
  }
  [[nodiscard]] std::span<const Rock> Rocks() const noexcept
  {
    return m_rocks;
  }
  [[nodiscard]] std::size_t ScannedCount() const noexcept
  {
    return m_scannedCount;
  }
  [[nodiscard]] bool IsFinished() const noexcept
  {
    return m_scannedCount == BEACON_COUNT;
  }
  [[nodiscard]] Vector2 BeaconPosition(std::size_t _index) const noexcept;
  /// True while the current beacon is in range and in front of the nose.
  [[nodiscard]] bool IsScanning() const noexcept
  {
    return m_isScanning;
  }
  [[nodiscard]] float ScanFraction() const noexcept
  {
    return m_scanSeconds / SCAN_SECONDS;
  }
  [[nodiscard]] float ElapsedSeconds() const noexcept
  {
    return m_elapsedSeconds;
  }
  [[nodiscard]] std::uint32_t HitCount() const noexcept
  {
    return m_hitCount;
  }
  /// The best finished run with this way of steering, or zero.
  [[nodiscard]] float BestSeconds(SteeringMode _mode) const noexcept
  {
    return m_bestSeconds[static_cast<std::size_t>(_mode)];
  }

private:
  void PlaceRocks();
  void Collide() noexcept;
  void Scan(float _stepSeconds) noexcept;

  FlightTuning m_tuning;
  ShipState m_ship;
  SteeringMode m_steering = SteeringMode::Ship;
  std::vector<Rock> m_rocks;
  std::size_t m_scannedCount = 0;
  bool m_isScanning = false;
  bool m_isTouchingRock = false;
  float m_scanSeconds = 0.0F;
  float m_elapsedSeconds = 0.0F;
  float m_orbitSeconds = 0.0F;
  std::uint32_t m_hitCount = 0;
  std::array<float, 2> m_bestSeconds{};
};

} // namespace Game
