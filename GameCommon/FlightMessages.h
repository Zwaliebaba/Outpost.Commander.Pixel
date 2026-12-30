#pragma once

#include "FlightModel.h"

#include <DirectXMath.h>

#include <array>
#include <cstddef>
#include <cstdint>

namespace Game
{

inline constexpr std::uint32_t TICKS_PER_SECOND = 120;
inline constexpr std::size_t BEACON_COUNT = 8;

/// Everything the client tells the server: what the player holds down, and whether they want to start again.
struct FlightCommand
{
  FlightInput input;
  bool restart = false;
};

/// Everything the server tells the client about one moment. The client draws this and decides nothing.
struct FlightSnapshot
{
  ShipState ship;
  std::array<DirectX::XMFLOAT2, BEACON_COUNT> beaconPositions{};
  std::uint32_t scannedCount = 0;
  std::uint32_t hitCount = 0;
  bool isScanning = false; // The current beacon is in range and in front of the nose.
  float scanFraction = 0.0F;
  float elapsedSeconds = 0.0F;
  float bestSeconds = 0.0F; // Zero until the course has been finished once.

  [[nodiscard]] bool IsFinished() const noexcept
  {
    return scannedCount == BEACON_COUNT;
  }
};

} // namespace Game
