#include "pch.h"

#include "RockField.h"

#include "Courier.h"
#include "RandomSequence.h"
#include "Salvage.h"
#include "SecondShip.h"
#include "Warren.h"

using namespace DirectX;

namespace Game
{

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
      std::erase_if(_rocks, [&](const Rock& _rock)
                    { return AreCloserThan(_rock.position, opening.center, opening.radiusUnits + _rock.radiusUnits); });
      Neuron::RandomSequence random(SEED);
      for (std::uint32_t attempt = 0; attempt < ATTEMPTS; ++attempt)
      {
        const float x = WRECK_PLACE.x + random.Between(-FURTHEST_UNITS, FURTHEST_UNITS);
        const float y = WRECK_PLACE.y + random.Between(-FURTHEST_UNITS, FURTHEST_UNITS);
        const std::uint32_t shape = random.Below(ROCK_SHAPE_COUNT);
        const Rock rock{{x, y}, ROCK_RADIUS_UNITS[shape / ROCK_VARIANTS_PER_SIZE], shape};
        const bool isInRing = AreCloserThan(rock.position, WRECK_PLACE, FURTHEST_UNITS) &&
                              !AreCloserThan(rock.position, opening.center, opening.radiusUnits + rock.radiusUnits);
        if (isInRing && std::ranges::none_of(
                          _rocks, [&](const Rock& _other)
                          { return AreCloserThan(rock.position, _other.position, _other.radiusUnits + rock.radiusUnits + GAP_UNITS); }))
        {
          _rocks.push_back(rock);
        }
      }
    }

    /// Most rocks were only in the way. What stays is the cover around the places that Raiders keep to, and elsewhere a rock here and there.
    void ThinOut(std::vector<Rock>& _rocks)
    {
      constexpr std::array<XMFLOAT2, 5> POSTS{
        {{360.0F, -240.0F}, {-190.0F, 330.0F}, {-420.0F, -300.0F}, {-60.0F, 430.0F}, {470.0F, 230.0F}}};
      constexpr float COVER_UNITS = 170.0F;
      constexpr float LOOSE_GAP_UNITS = 110.0F;
      constexpr float SMALLEST_COVER_UNITS = 15.0F; // Smaller ones hide nothing.
      std::vector<Rock> kept;
      const auto isCover = [&](const Rock& _rock)
      {
        return _rock.radiusUnits > SMALLEST_COVER_UNITS &&
               std::ranges::any_of(POSTS, [&](const XMFLOAT2& _post) { return AreCloserThan(_rock.position, _post, COVER_UNITS); });
      };
      std::ranges::copy_if(_rocks, std::back_inserter(kept), isCover);
      for (const Rock& rock : _rocks)
      {
        if (std::ranges::none_of(
              kept, [&](const Rock& _other)
              { return AreCloserThan(rock.position, _other.position, _other.radiusUnits + rock.radiusUnits + LOOSE_GAP_UNITS); }))
        {
          kept.push_back(rock);
        }
      }
      _rocks = std::move(kept);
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

    // The first field is the one in which the fight was tuned. It is thinned out at the end, so what is left stays where it was.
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
    ThinOut(rocks);
    AddWarren(rocks);
    ClearWrecks(rocks);
    AddIce(rocks);
    return rocks;
  }

} // namespace Game
