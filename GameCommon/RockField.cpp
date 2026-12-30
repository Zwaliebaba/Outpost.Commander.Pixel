#include "pch.h"

#include "RockField.h"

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

std::vector<Rock> BuildRockField()
{
  constexpr std::uint32_t SEED = 20261230U;
  constexpr std::uint32_t ATTEMPTS = 900;
  constexpr std::size_t ROCK_COUNT = 110;
  constexpr float FIELD_UNITS = 900.0F;
  constexpr float GAP_UNITS = 34.0F; // Wide enough for the Wren, narrow enough to notice.
  constexpr float START_CLEAR_UNITS = 90.0F;

  constexpr std::array<Clearing, 1> CLEARINGS{{{{0.0F, 0.0F}, START_CLEAR_UNITS}}};
  std::vector<Rock> rocks;
  Neuron::RandomSequence random(SEED);
  for (std::uint32_t attempt = 0; attempt < ATTEMPTS && rocks.size() < ROCK_COUNT; ++attempt)
  {
    const float x = random.Between(-FIELD_UNITS, FIELD_UNITS);
    const float y = random.Between(-FIELD_UNITS, FIELD_UNITS);
    const std::uint32_t shape = random.Below(ROCK_SHAPE_COUNT);
    const Rock rock{{x, y}, ROCK_RADIUS_UNITS[shape / ROCK_VARIANTS_PER_SIZE], shape};

    const bool isBlocked =
      std::ranges::any_of(CLEARINGS, [&](const Clearing& _clearing)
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
