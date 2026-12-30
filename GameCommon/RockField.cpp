#include "pch.h"

#include "RockField.h"

#include "FlightMessages.h"
#include "RandomSequence.h"

namespace Game
{

using DirectX::XMFLOAT2;
using DirectX::XMLoadFloat2;
using DirectX::XMVECTOR;
using DirectX::XMVector2LengthSq;
using DirectX::XMVectorGetX;
using DirectX::XMVectorSubtract;

namespace
{

constexpr std::array<BeaconOrbit, BEACON_COUNT> BEACON_ORBITS{{
  {{260.0F, -230.0F}, 0.0F},
  {{560.0F, -120.0F}, 0.0F},
  {{640.0F, 260.0F}, 45.0F},
  {{330.0F, 420.0F}, 0.0F},
  {{-60.0F, 610.0F}, 60.0F},
  {{-420.0F, 380.0F}, 0.0F},
  {{-470.0F, -90.0F}, 60.0F},
  {{-120.0F, -330.0F}, 75.0F},
}};

/// A circle that has to stay free of rocks.
struct Clearing
{
  XMFLOAT2 center{};
  float radiusUnits = 0.0F;
};

bool AreCloserThan(const XMFLOAT2& _a, const XMFLOAT2& _b, float _distanceUnits) noexcept
{
  const XMVECTOR apart = XMVectorSubtract(XMLoadFloat2(&_a), XMLoadFloat2(&_b));
  return XMVectorGetX(XMVector2LengthSq(apart)) < _distanceUnits * _distanceUnits;
}

} // namespace

std::span<const BeaconOrbit> BeaconOrbits() noexcept
{
  return BEACON_ORBITS;
}

std::vector<Rock> BuildRockField()
{
  constexpr std::uint32_t SEED = 20261230U;
  constexpr std::uint32_t ATTEMPTS = 900;
  constexpr std::size_t ROCK_COUNT = 110;
  constexpr float FIELD_UNITS = 900.0F;
  constexpr float GAP_UNITS = 34.0F; // Wide enough for the Wren, narrow enough to notice.
  constexpr float START_CLEAR_UNITS = 90.0F;
  constexpr float BEACON_CLEAR_UNITS = 40.0F;

  std::vector<Clearing> clearings{{{0.0F, 0.0F}, START_CLEAR_UNITS}};
  for (const BeaconOrbit& orbit : BEACON_ORBITS)
  {
    clearings.push_back({orbit.center, orbit.radiusUnits + BEACON_CLEAR_UNITS});
  }

  std::vector<Rock> rocks;
  Neuron::RandomSequence random(SEED);
  for (std::uint32_t attempt = 0; attempt < ATTEMPTS && rocks.size() < ROCK_COUNT; ++attempt)
  {
    const float x = random.Between(-FIELD_UNITS, FIELD_UNITS);
    const float y = random.Between(-FIELD_UNITS, FIELD_UNITS);
    const std::uint32_t shape = random.Below(ROCK_SHAPE_COUNT);
    const Rock rock{{x, y}, ROCK_RADIUS_UNITS[shape / ROCK_VARIANTS_PER_SIZE], shape};

    const bool isBlocked =
      std::ranges::any_of(clearings, [&](const Clearing& _clearing)
                          { return AreCloserThan(rock.position, _clearing.center, _clearing.radiusUnits + rock.radiusUnits); }) ||
      std::ranges::any_of(rocks, [&](const Rock& _other)
                          { return AreCloserThan(rock.position, _other.position, _other.radiusUnits + rock.radiusUnits + GAP_UNITS); });
    if (!isBlocked)
    {
      rocks.push_back(rock);
    }
  }
  return rocks;
}

} // namespace Game
