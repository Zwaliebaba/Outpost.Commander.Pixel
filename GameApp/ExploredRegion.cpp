#include "pch.h"

#include "ExploredRegion.h"

#include "Debug.h"
#include "Json.h"

#include <format>
#include <stdexcept>

using namespace DirectX;
using namespace Neuron;

namespace Game
{

  namespace
  {

    constexpr double TEXT_VERSION = 1.0;
    constexpr std::size_t BITS_PER_LETTER = 4;
    constexpr std::size_t LETTERS_PER_ROW = ExploredRegion::CELL_COUNT / BITS_PER_LETTER;
    constexpr std::string_view LETTERS = "0123456789abcdef";

    /// Throws when it is not there.
    const JsonValue& MemberOf(const JsonValue& _object, std::string_view _name)
    {
      if (const auto* members = _object.As<std::vector<JsonMember>>())
      {
        const auto member = std::ranges::find(*members, _name, &JsonMember::name);
        if (member != members->end())
        {
          return member->value;
        }
      }
      throw std::runtime_error(std::format("{} is missing.", _name));
    }

    ExploredRegion::Row RowOf(const JsonValue& _value)
    {
      const auto* text = _value.As<std::string>();
      if (text == nullptr || text->size() != LETTERS_PER_ROW)
      {
        throw std::runtime_error("A row has another length.");
      }
      ExploredRegion::Row row;
      for (std::size_t i = 0; i < LETTERS_PER_ROW; ++i)
      {
        const std::size_t bits = LETTERS.find((*text)[i]);
        if (bits == std::string_view::npos)
        {
          throw std::runtime_error("A row has a letter that means nothing.");
        }
        for (std::size_t bit = 0; bit < BITS_PER_LETTER; ++bit)
        {
          row[i * BITS_PER_LETTER + bit] = ((bits >> bit) & 1U) != 0;
        }
      }
      return row;
    }

    /// The middle of a cell, in pixels from the middle of the region.
    constexpr float MiddleOf(std::size_t _index, float _cellPixels) noexcept
    {
      return (static_cast<float>(_index) + 0.5F - static_cast<float>(ExploredRegion::CELL_COUNT) / 2.0F) * _cellPixels;
    }

  } // namespace

  XMFLOAT2 PictureOf(const XMFLOAT2& _place) noexcept
  {
    return {_place.x - _place.y, (_place.x + _place.y) / 2.0F};
  }

  XMFLOAT2 ShipInRegion(const BattleSnapshot& _state) noexcept
  {
    return PlaceSeenFrom(_state.region, _state.ship.sector, _state.ship.flight.position);
  }

  void ExploredRegion::Step(const BattleSnapshot& _state) noexcept
  {
    if (!HasSalvage(_state.scenario) || !IsInRegion(_state) || _state.isDocked)
    {
      return;
    }
    // Half the picture, and round, so that the edge of what is known looks flown and not stamped.
    constexpr float REACH_X_PIXELS = 330.0F;
    constexpr float REACH_Y_PIXELS = 190.0F;
    const XMFLOAT2 ship = PictureOf(ShipInRegion(_state));
    for (std::size_t y = 0; y < CELL_COUNT; ++y)
    {
      const float down = (MiddleOf(y, CELL_HEIGHT_PIXELS) - ship.y) / REACH_Y_PIXELS;
      if (std::abs(down) >= 1.0F)
      {
        continue;
      }
      for (std::size_t x = 0; x < CELL_COUNT; ++x)
      {
        const float right = (MiddleOf(x, CELL_WIDTH_PIXELS) - ship.x) / REACH_X_PIXELS;
        if (right * right + down * down < 1.0F)
        {
          m_rows[y].set(x);
        }
      }
    }
  }

  bool ExploredRegion::Has(const XMFLOAT2& _place) const noexcept
  {
    constexpr float HALF_COUNT = static_cast<float>(CELL_COUNT) / 2.0F;
    const XMFLOAT2 picture = PictureOf(_place);
    const float x = std::floor(picture.x / CELL_WIDTH_PIXELS + HALF_COUNT);
    const float y = std::floor(picture.y / CELL_HEIGHT_PIXELS + HALF_COUNT);
    constexpr auto COUNT = static_cast<float>(CELL_COUNT);
    return x >= 0.0F && y >= 0.0F && x < COUNT && y < COUNT && m_rows[static_cast<std::size_t>(y)][static_cast<std::size_t>(x)];
  }

  std::string ExploredRegion::ToText() const
  {
    std::string text = std::format("{{\n  \"version\": {},\n  \"rows\": [", TEXT_VERSION);
    for (std::size_t y = 0; y < CELL_COUNT; ++y)
    {
      text += y == 0 ? "\n    \"" : ",\n    \"";
      for (std::size_t i = 0; i < LETTERS_PER_ROW; ++i)
      {
        std::size_t bits = 0;
        for (std::size_t bit = 0; bit < BITS_PER_LETTER; ++bit)
        {
          bits |= static_cast<std::size_t>(m_rows[y][i * BITS_PER_LETTER + bit]) << bit;
        }
        text += LETTERS[bits];
      }
      text += '"';
    }
    return text + "\n  ]\n}\n";
  }

  std::optional<ExploredRegion> ExploredRegion::FromText(std::string_view _text)
  {
    try
    {
      const JsonValue whole = ParseJson(_text);
      const double* version = MemberOf(whole, "version").As<double>();
      const auto* rows = MemberOf(whole, "rows").As<std::vector<JsonValue>>();
      if (version == nullptr || *version != TEXT_VERSION || rows == nullptr || rows->size() != CELL_COUNT)
      {
        return std::nullopt;
      }
      ExploredRegion region;
      std::ranges::transform(*rows, region.m_rows.begin(), RowOf);
      return region;
    }
    catch (const std::runtime_error& error)
    {
      DebugTrace("map.json cannot be read: {}\n", error.what());
      return std::nullopt; // A person may have changed it, or the disk was full.
    }
  }

} // namespace Game
