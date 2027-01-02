#include "pch.h"

#include "Warren.h"

#include "RandomSequence.h"

using namespace DirectX;

namespace Game
{

  namespace
  {

    float DistanceBetween(const XMFLOAT2& _a, const XMFLOAT2& _b) noexcept
    {
      return XMVectorGetX(XMVector2Length(XMVectorSubtract(XMLoadFloat2(&_a), XMLoadFloat2(&_b))));
    }

    /// From the middle of a way, or of one of its parts.
    float DistanceToWay(const XMFLOAT2& _place, std::size_t _way) noexcept
    {
      const XMVECTOR place = XMLoadFloat2(&_place);
      const std::array<XMFLOAT2, 4>& way = WARREN_WAYS[_way];
      float nearest = std::numeric_limits<float>::max();
      for (std::size_t i = 0; i + 1 < way.size(); ++i)
      {
        const XMVECTOR from = XMLoadFloat2(&way[i]);
        const XMVECTOR along = XMVectorSubtract(XMLoadFloat2(&way[i + 1]), from);
        const XMVECTOR part =
          XMVectorSaturate(XMVectorDivide(XMVector2Dot(XMVectorSubtract(place, from), along), XMVector2LengthSq(along)));
        const XMVECTOR apart = XMVectorSubtract(XMVectorMultiplyAdd(along, part, from), place);
        nearest = std::min(nearest, XMVectorGetX(XMVector2Length(apart)));
      }
      return nearest;
    }

    /// Both ways as one line, from the left end to the right one, with the key in the middle.
    constexpr std::array<XMFLOAT2, 7> THROUGH{WARREN_WAYS[0][0], WARREN_WAYS[0][1], WARREN_WAYS[0][2], KEY_PLACE,
                                              WARREN_WAYS[1][2], WARREN_WAYS[1][1], WARREN_WAYS[1][0]};

    /// The nearest place on that line: after which of its points, and how far towards the next one.
    float AlongThrough(const XMFLOAT2& _place) noexcept
    {
      float nearest = std::numeric_limits<float>::max();
      float along = 0.0F;
      for (std::size_t i = 0; i + 1 < THROUGH.size(); ++i)
      {
        const XMVECTOR from = XMLoadFloat2(&THROUGH[i]);
        const XMVECTOR line = XMVectorSubtract(XMLoadFloat2(&THROUGH[i + 1]), from);
        const XMVECTOR there = XMVectorSubtract(XMLoadFloat2(&_place), from);
        const XMVECTOR part = XMVectorSaturate(XMVectorDivide(XMVector2Dot(there, line), XMVector2LengthSq(line)));
        const float distance = XMVectorGetX(XMVector2Length(XMVectorSubtract(there, XMVectorMultiply(line, part))));
        if (distance < nearest)
        {
          nearest = distance;
          along = static_cast<float>(i) + XMVectorGetX(part);
        }
      }
      return along;
    }

    /// Also for a ship that is pushed against the rocks beside a way.
    bool IsInside(const XMFLOAT2& _place) noexcept
    {
      constexpr float BESIDE_UNITS = 110.0F;
      constexpr float WITHIN_UNITS = WARREN_UNITS - 35.0F;
      const float nearest = std::min(DistanceToWay(_place, 0), DistanceToWay(_place, 1));
      return WarrenPartAt(_place) != WarrenPart::Outside || (nearest < BESIDE_UNITS && UnitsFromWarren(_place) < WITHIN_UNITS);
    }

    /// Around the outside of the rocks to where a way begins.
    XMFLOAT2 NextAround(const XMFLOAT2& _here, const XMFLOAT2& _mouth) noexcept
    {
      constexpr float STEP_RADIANS = XM_PI / 6.0F;
      constexpr float AWAY_UNITS = WARREN_UNITS + 70.0F;
      const float here = std::atan2(_here.y - WARREN_PLACE.y, _here.x - WARREN_PLACE.x);
      const float mouth = std::atan2(_mouth.y - WARREN_PLACE.y, _mouth.x - WARREN_PLACE.x);
      const float turn = XMScalarModAngle(mouth - here);
      if (std::abs(turn) < STEP_RADIANS)
      {
        return _mouth;
      }
      const float next = here + (turn > 0.0F ? STEP_RADIANS : -STEP_RADIANS);
      return {WARREN_PLACE.x + AWAY_UNITS * std::cos(next), WARREN_PLACE.y + AWAY_UNITS * std::sin(next)};
    }

    /// A rock of the wall: so far to the side of the middle of its way, and so far towards the key.
    struct WallRock
    {
      WarrenWay way;
      float asideUnits;
      float towardsKeyUnits;
      std::uint32_t shapeIndex;
    };
    // They touch, so that nobody looks for a gap.
    constexpr std::array<WallRock, 7> WALL{{
      {WarrenWay::Left, -80.0F, 3.0F, 3},
      {WarrenWay::Left, -39.0F, -5.0F, 1},
      {WarrenWay::Left, 0.0F, 4.0F, 4},
      {WarrenWay::Left, 39.0F, -4.0F, 2},
      {WarrenWay::Left, 80.0F, 5.0F, 5},
      {WarrenWay::Right, -22.0F, 2.0F, 4},
      {WarrenWay::Right, 14.0F, -3.0F, 0},
    }};

    Rock RockOf(const WallRock& _rock) noexcept
    {
      const XMVECTOR middle = XMLoadFloat2(&WALL_PLACES[static_cast<std::size_t>(_rock.way)]);
      const XMVECTOR ahead = XMVector2Normalize(XMVectorSubtract(XMLoadFloat2(&KEY_PLACE), middle));
      const XMVECTOR along = XMVectorMultiplyAdd(ahead, XMVectorReplicate(_rock.towardsKeyUnits), middle);
      Rock rock{.radiusUnits = ROCK_RADIUS_UNITS[_rock.shapeIndex / ROCK_VARIANTS_PER_SIZE], .shapeIndex = _rock.shapeIndex};
      XMStoreFloat2(&rock.position, XMVectorMultiplyAdd(XMVector2Orthogonal(ahead), XMVectorReplicate(_rock.asideUnits), along));
      return rock;
    }

  } // namespace

  float UnitsFromWarren(const XMFLOAT2& _place) noexcept
  {
    return DistanceBetween(_place, WARREN_PLACE);
  }

  WarrenPart WarrenPartAt(const XMFLOAT2& _place) noexcept
  {
    if (DistanceBetween(_place, KEY_PLACE) < HOARD_UNITS)
    {
      return WarrenPart::Hoard;
    }
    for (std::size_t way = 0; way < WARREN_WAY_COUNT; ++way)
    {
      if (DistanceToWay(_place, way) < WARREN_WAY_UNITS[way])
      {
        return way == static_cast<std::size_t>(WarrenWay::Left) ? WarrenPart::LeftWay : WarrenPart::RightWay;
      }
    }
    return WarrenPart::Outside;
  }

  XMFLOAT2 NextOnWay(const XMFLOAT2& _here, const XMFLOAT2& _goal) noexcept
  {
    constexpr float END = static_cast<float>(THROUGH.size() - 1);
    constexpr float REACHED_UNITS = 30.0F;
    const bool isHereIn = IsInside(_here);
    const bool isGoalIn = WarrenPartAt(_goal) != WarrenPart::Outside;
    if (!isHereIn && !isGoalIn)
    {
      return _goal;
    }
    const auto unitsToEnd = [](const XMFLOAT2& _place, bool _isLeft)
    { return DistanceBetween(_place, _isLeft ? THROUGH.front() : THROUGH.back()); };
    if (!isHereIn)
    {
      const float goal = AlongThrough(_goal);
      const bool isLeft = goal < END / 2.0F || (goal == END / 2.0F && unitsToEnd(_here, true) < unitsToEnd(_here, false));
      return NextAround(_here, isLeft ? THROUGH.front() : THROUGH.back());
    }
    const float here = AlongThrough(_here);
    const float goal = isGoalIn ? AlongThrough(_goal) : (here < END / 2.0F ? 0.0F : END);
    if (!isGoalIn && here == goal)
    {
      return _goal; // Already out.
    }
    const float from = std::floor(here);
    if (isGoalIn && std::floor(goal) == from)
    {
      return _goal;
    }
    // The next corner. Whoever is already there goes on to the one after it.
    const float step = goal > here ? 1.0F : -1.0F;
    float corner = goal > here ? from + 1.0F : std::ceil(here) - 1.0F;
    corner = std::clamp(corner, 0.0F, END);
    if (DistanceBetween(_here, THROUGH[static_cast<std::size_t>(corner)]) < REACHED_UNITS)
    {
      if ((step > 0.0F && corner + 1.0F > goal) || (step < 0.0F && corner - 1.0F < goal) || corner == 0.0F || corner == END)
      {
        return _goal;
      }
      corner += step;
    }
    return THROUGH[static_cast<std::size_t>(corner)];
  }

  void AddWarren(std::vector<Rock>& _rocks)
  {
    constexpr std::uint32_t SEED = 52U;
    constexpr std::uint32_t ATTEMPTS = 4000;
    constexpr float GAP_UNITS = 4.0F;
    constexpr float AROUND_UNITS = 60.0F; // Free, so that it stands apart from every other rock.
    constexpr std::uint32_t SMALLEST_SHAPE = ROCK_SHAPE_COUNT - ROCK_VARIANTS_PER_SIZE;
    std::erase_if(_rocks,
                  [](const Rock& _rock) { return UnitsFromWarren(_rock.position) < WARREN_UNITS + AROUND_UNITS + _rock.radiusUnits; });
    const auto isInWay = [](const Rock& _rock)
    {
      return DistanceBetween(_rock.position, KEY_PLACE) < HOARD_UNITS + _rock.radiusUnits ||
             DistanceToWay(_rock.position, 0) < WARREN_WAY_UNITS[0] + _rock.radiusUnits ||
             DistanceToWay(_rock.position, 1) < WARREN_WAY_UNITS[1] + _rock.radiusUnits;
    };
    const auto isFree = [&](const Rock& _rock, float _gapUnits)
    {
      return std::ranges::none_of(
        _rocks, [&](const Rock& _other)
        { return DistanceBetween(_rock.position, _other.position) < _other.radiusUnits + _rock.radiusUnits + _gapUnits; });
    };
    Neuron::RandomSequence random(SEED);
    for (std::uint32_t attempt = 0; attempt < ATTEMPTS; ++attempt)
    {
      const float x = WARREN_PLACE.x + random.Between(-WARREN_UNITS, WARREN_UNITS);
      const float y = WARREN_PLACE.y + random.Between(-WARREN_UNITS, WARREN_UNITS);
      // The large ones first. What is left between them is for the small ones.
      const std::uint32_t size = attempt * static_cast<std::uint32_t>(ROCK_RADIUS_UNITS.size()) / ATTEMPTS;
      const std::uint32_t shape = size * ROCK_VARIANTS_PER_SIZE + random.Below(ROCK_VARIANTS_PER_SIZE);
      const Rock rock{{x, y}, ROCK_RADIUS_UNITS[size], shape};
      if (UnitsFromWarren(rock.position) < WARREN_UNITS && !isInWay(rock) && isFree(rock, GAP_UNITS))
      {
        _rocks.push_back(rock);
      }
    }
    // Wherever a ship would still fit in between, one more. Nobody gets stuck where no way leads.
    constexpr float FITS_UNITS = 11.4F; // A little less than a ship, which can squeeze through a narrow gap.
    constexpr float STEP_UNITS = 3.0F;
    constexpr int STEP_COUNT = static_cast<int>(2.0F * WARREN_UNITS / STEP_UNITS);
    for (int i = 0; i < STEP_COUNT * STEP_COUNT; ++i)
    {
      const auto shape = SMALLEST_SHAPE + static_cast<std::uint32_t>(i) % ROCK_VARIANTS_PER_SIZE;
      const int row = i / STEP_COUNT;
      const Rock rock{{WARREN_PLACE.x - WARREN_UNITS + static_cast<float>(i % STEP_COUNT) * STEP_UNITS,
                       WARREN_PLACE.y - WARREN_UNITS + static_cast<float>(row) * STEP_UNITS},
                      ROCK_RADIUS_UNITS.back(),
                      shape};
      const float extraUnits = FITS_UNITS - rock.radiusUnits;
      if (UnitsFromWarren(rock.position) < WARREN_UNITS - FITS_UNITS && !isInWay(rock) && isFree(rock, extraUnits))
      {
        _rocks.push_back(rock);
      }
    }
  }

  std::vector<Rock> BuildWall()
  {
    std::vector<Rock> rocks(WALL.size());
    std::ranges::transform(WALL, rocks.begin(), RockOf);
    return rocks;
  }

  bool IsAtWall(const XMFLOAT2& _place, float _radiusUnits) noexcept
  {
    constexpr float TOUCH_UNITS = 2.0F;
    return std::ranges::any_of(WALL,
                               [&](const WallRock& _wallRock)
                               {
                                 const Rock rock = RockOf(_wallRock);
                                 return DistanceBetween(_place, rock.position) < rock.radiusUnits + _radiusUnits + TOUCH_UNITS;
                               });
  }

} // namespace Game
