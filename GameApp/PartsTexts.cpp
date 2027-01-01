#include "pch.h"

#include "PartsTexts.h"

#include <format>

namespace Game
{

  using DirectX::XMLoadFloat2;
  using DirectX::XMVector2Length;
  using DirectX::XMVectorGetX;
  using DirectX::XMVectorSubtract;

  std::string_view NameOf(PartKind _kind) noexcept
  {
    constexpr std::array<std::string_view, PART_COUNT> NAMES{"coil", "servo", "lens"};
    return NAMES[static_cast<std::size_t>(_kind)];
  }

  std::string TextOf(const Parts& _parts)
  {
    std::string text;
    for (std::size_t i = 0; i < PART_COUNT; ++i)
    {
      const auto kind = static_cast<PartKind>(i);
      const int count = _parts.Of(kind);
      if (count > 0)
      {
        const std::string_view ending = count == 1 ? "" : (kind == PartKind::Lens ? "es" : "s");
        text += std::format("{}{} {}{}", text.empty() ? "" : ", ", count, NameOf(kind), ending);
      }
    }
    return text;
  }

  std::string_view PartsPrompt(const BattleSnapshot& _state) noexcept
  {
    if (!IsPlaying(_state) || !IsInRegion(_state))
    {
      return {};
    }
    const auto isInReach = [&](const PartPile& _pile)
    {
      const auto apart = XMVectorSubtract(XMLoadFloat2(&_pile.position), XMLoadFloat2(&_state.ship.flight.position));
      return XMVectorGetX(XMVector2Length(apart)) < CALLER_REACH_UNITS;
    };
    return std::ranges::any_of(_state.piles, isInReach) ? "Hold F: take it" : std::string_view{};
  }

} // namespace Game
