#include "pch.h"

#include "Scanner.h"

#include "GameCanvas.h"
#include "Salvage.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <optional>

namespace Game
{

  using DirectX::XMFLOAT2;
  using DirectX::XMINT2;
  using Neuron::Tint;

  namespace
  {

    constexpr Tint GROUND{8, 18, 30, 215};
    constexpr Tint RIM{44, 104, 124, 255};
    constexpr Tint RANGE_MARK{30, 66, 84, 255};
    constexpr Tint ROCK{78, 90, 108, 255};
    constexpr XMINT2 MIDDLE = SCANNER_AREA.Middle();
    constexpr XMINT2 HALF{SCANNER_AREA.size.x / 2, SCANNER_AREA.size.y / 2};

    /// Rows of up to five pixels, the first one on the left.
    struct Shape
    {
      std::int32_t width;
      std::int32_t height;
      std::array<std::uint8_t, 5> rows;
    };
    constexpr Shape RAIDER{3, 3, {0b101, 0b010, 0b101}};
    constexpr Shape LOST{3, 3, {0b101, 0b000, 0b101}}; // It was here, or something warm is.
    constexpr Shape HOME{5, 4, {0b00100, 0b01110, 0b11111, 0b10101}};
    constexpr Shape FRIEND{3, 3, {0b010, 0b111, 0b010}};
    constexpr Shape FIND{2, 2, {0b11, 0b11}};
    constexpr Shape DOT{1, 1, {0b1}};
    constexpr Shape OWN{3, 2, {0b010, 0b111}};

    /// Half the width of the ellipse in a row, from its middle.
    std::int32_t HalfWidthAt(std::int32_t _row) noexcept
    {
      const float down = (static_cast<float>(_row) + 0.5F) / static_cast<float>(HALF.y);
      return static_cast<std::int32_t>(std::lround(static_cast<float>(HALF.x) * std::sqrt(std::max(0.0F, 1.0F - down * down))));
    }

    /// Nothing when it is out of reach. The scanner lies as the region does, so what is up on the screen is up here.
    std::optional<XMINT2> PixelOf(const XMFLOAT2& _ship, const XMFLOAT2& _place) noexcept
    {
      const float x = _place.x - _ship.x;
      const float y = _place.y - _ship.y;
      constexpr float EDGE = 0.92F;
      const float across = (x - y) / (std::numbers::sqrt2_v<float> * SCANNER_REACH_UNITS);
      const float down = (x + y) / (std::numbers::sqrt2_v<float> * SCANNER_REACH_UNITS);
      if (across * across + down * down > EDGE * EDGE)
      {
        return std::nullopt;
      }
      return XMINT2{MIDDLE.x + static_cast<std::int32_t>(std::lround(across * static_cast<float>(HALF.x))),
                    MIDDLE.y + static_cast<std::int32_t>(std::lround(down * static_cast<float>(HALF.y)))};
    }

    void AddShape(GameCanvas& _canvas, const XMINT2& _center, const Shape& _shape, Tint _tint)
    {
      for (std::int32_t row = 0; row < _shape.height; ++row)
      {
        for (std::int32_t column = 0; column < _shape.width; ++column)
        {
          if (((_shape.rows[static_cast<std::size_t>(row)] >> (_shape.width - 1 - column)) & 1) != 0)
          {
            _canvas.AddBar({_center.x - _shape.width / 2 + column, _center.y - _shape.height / 2 + row}, 1, 1, _tint);
          }
        }
      }
    }

  } // namespace

  bool ShowsScanner(const BattleSnapshot& _state, bool _isLed) noexcept
  {
    if (_state.ship.isPod || _state.outcome != Outcome::Fighting)
    {
      return false;
    }
    const auto isThere = [](const Contact& _contact)
    { return _contact.state != ContactState::Unknown && _contact.state != ContactState::Destroyed; };
    return !_isLed || std::ranges::any_of(_state.contacts, isThere);
  }

  void AddScanner(GameCanvas& _canvas, const BattleSnapshot& _state, std::span<const Rock> _rocks)
  {
    for (std::int32_t row = -HALF.y; row < HALF.y; ++row)
    {
      const std::int32_t half = HalfWidthAt(row);
      const std::int32_t outer = row < 0 ? (row == -HALF.y ? 0 : HalfWidthAt(row - 1)) : (row == HALF.y - 1 ? 0 : HalfWidthAt(row + 1));
      const std::int32_t rim = std::max(1, half - outer);
      const std::int32_t y = MIDDLE.y + row;
      _canvas.AddBar({MIDDLE.x - half, y}, 2 * half, 1, GROUND);
      _canvas.AddBar({MIDDLE.x - half, y}, rim, 1, RIM);
      _canvas.AddBar({MIDDLE.x + half - rim, y}, rim, 1, RIM);
    }
    // Half of its reach, as four marks. A second ring would be one more thing to look past.
    _canvas.AddBar({MIDDLE.x - HALF.x / 2 - 1, MIDDLE.y}, 3, 1, RANGE_MARK);
    _canvas.AddBar({MIDDLE.x + HALF.x / 2 - 1, MIDDLE.y}, 3, 1, RANGE_MARK);
    _canvas.AddBar({MIDDLE.x, MIDDLE.y - HALF.y / 2 - 1}, 1, 3, RANGE_MARK);
    _canvas.AddBar({MIDDLE.x, MIDDLE.y + HALF.y / 2 - 1}, 1, 3, RANGE_MARK);

    const XMFLOAT2& ship = _state.ship.flight.position;
    const auto mark = [&](const XMFLOAT2& _place, const Shape& _shape, Tint _tint)
    {
      if (const std::optional<XMINT2> pixel = PixelOf(ship, _place); pixel.has_value())
      {
        AddShape(_canvas, *pixel, _shape, _tint);
      }
    };
    if (IsInRegion(_state))
    {
      constexpr float LARGE_UNITS = 20.0F;
      for (const Rock& rock : _rocks)
      {
        mark(rock.position, rock.radiusUnits > LARGE_UNITS ? FIND : DOT, rock.isIce ? SCANNER_COLOR : ROCK);
      }
      if (HasSalvage(_state.scenario))
      {
        mark(OUTPOST_PLACE, HOME, HULL_COLOR);
        for (const Find& find : _state.finds)
        {
          if (find.state == FindState::Floating)
          {
            mark(find.position, FIND, QUEST_COLOR);
          }
        }
      }
    }
    for (const Friend& other : _state.friends)
    {
      mark(other.position, FRIEND, FRIEND_COLOR);
    }
    for (const Contact& contact : _state.contacts)
    {
      if (contact.state == ContactState::Seen)
      {
        mark(contact.position, RAIDER, ENEMY_COLOR);
      }
      else if (contact.state == ContactState::LastKnown || contact.state == ContactState::Trace)
      {
        mark(contact.position, LOST, WARM_COLOR);
      }
    }
    AddShape(_canvas, MIDDLE, OWN, TEXT_COLOR);
  }

} // namespace Game
