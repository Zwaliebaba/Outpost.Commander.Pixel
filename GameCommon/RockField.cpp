#include "pch.h"

#include "RockField.h"

#include "RandomSequence.h"
#include "Salvage.h"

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

/// The wreck lies in a small opening, and the way in is between rocks that ask for a slow ship.
void AddRocksAroundWreck(std::vector<Rock>& _rocks)
{
  constexpr std::uint32_t SEED = 7U;
  constexpr std::uint32_t ATTEMPTS = 700;
  constexpr float NEAREST_UNITS = 125.0F;
  constexpr float FURTHEST_UNITS = 420.0F;
  constexpr float GAP_UNITS = 38.0F;
  const Clearing opening{WRECK_PLACE, NEAREST_UNITS};
  std::erase_if(_rocks,
                [&](const Rock& _rock) { return AreCloserThan(_rock.position, opening.center, opening.radiusUnits + _rock.radiusUnits); });
  Neuron::RandomSequence random(SEED);
  for (std::uint32_t attempt = 0; attempt < ATTEMPTS; ++attempt)
  {
    const float x = WRECK_PLACE.x + random.Between(-FURTHEST_UNITS, FURTHEST_UNITS);
    const float y = WRECK_PLACE.y + random.Between(-FURTHEST_UNITS, FURTHEST_UNITS);
    const std::uint32_t shape = random.Below(ROCK_SHAPE_COUNT);
    const Rock rock{{x, y}, ROCK_RADIUS_UNITS[shape / ROCK_VARIANTS_PER_SIZE], shape};
    const bool isInRing = AreCloserThan(rock.position, WRECK_PLACE, FURTHEST_UNITS) &&
                          !AreCloserThan(rock.position, opening.center, opening.radiusUnits + rock.radiusUnits);
    if (isInRing &&
        std::ranges::none_of(_rocks, [&](const Rock& _other)
                             { return AreCloserThan(rock.position, _other.position, _other.radiusUnits + rock.radiusUnits + GAP_UNITS); }))
    {
      _rocks.push_back(rock);
    }
  }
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

  // The first field is the one in which the fight was tuned, so nothing here changes it.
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
  AddRocksAroundWreck(rocks);
  return rocks;
}

} // namespace Game
