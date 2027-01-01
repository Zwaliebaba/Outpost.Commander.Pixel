#include "pch.h"

#include "PartsTexts.h"

#include "GameTexts.h"

namespace Game
{

  using DirectX::XMLoadFloat2;
  using DirectX::XMVector2Length;
  using DirectX::XMVectorGetX;
  using DirectX::XMVectorSubtract;

  std::string TextOf(const Parts& _parts)
  {
    std::string text;
    for (std::size_t i = 0; i < PART_COUNT; ++i)
    {
      const auto kind = static_cast<PartKind>(i);
      const int count = _parts.Of(kind);
      if (count > 0)
      {
        const PartText& part = TextsInUse().parts[i];
        text += text.empty() ? "" : ", ";
        text += Neuron::FillText(count == 1 ? part.one : part.many, {{"count", std::to_string(count)}});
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
    return std::ranges::any_of(_state.piles, isInReach) ? TextOf(TextId::PromptTake) : std::string_view{};
  }

} // namespace Game
