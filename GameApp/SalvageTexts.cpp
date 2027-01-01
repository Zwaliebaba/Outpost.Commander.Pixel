#include "pch.h"

#include "SalvageTexts.h"

#include "GameTexts.h"

using namespace DirectX;

namespace Game
{

  namespace
  {

    float DistanceBetween(const XMFLOAT2& _a, const XMFLOAT2& _b) noexcept
    {
      return XMVectorGetX(XMVector2Length(XMVectorSubtract(XMLoadFloat2(&_a), XMLoadFloat2(&_b))));
    }

    bool IsOutside(const Find& _find) noexcept
    {
      return _find.state == FindState::Unknown || _find.state == FindState::Floating;
    }

  } // namespace

  const FindText& TextOf(FindKind _kind) noexcept
  {
    return TextsInUse().finds[static_cast<std::size_t>(_kind)];
  }

  const FitPlaceText& TextOf(FitPlace _place) noexcept
  {
    return TextsInUse().fitPlaces[static_cast<std::size_t>(_place)];
  }

  std::string QuestText(const BattleSnapshot& _state)
  {
    const auto outsideCount = std::ranges::count_if(_state.finds, IsOutside);
    if (HasSalvage(_state.scenario) && _state.ship.holdCount > 0)
    {
      const bool hasRoom = _state.ship.holdCount < HOLD_SIZE && outsideCount > 0;
      return std::string(TextOf(hasRoom ? TextId::QuestTakeAnother : TextId::QuestBringHome));
    }
    if (!HasSalvage(_state.scenario) || outsideCount == 0)
    {
      const auto destroyedCount = std::ranges::count(_state.contacts, ContactState::Destroyed, &Contact::state);
      return Neuron::FillText(TextOf(TextId::QuestDestroy),
                              {{"done", std::to_string(destroyedCount)}, {"all", std::to_string(RAIDER_COUNT)}});
    }
    std::size_t lostCount = 0; // Floats somewhere else: where a ship was lost, or where it was dropped.
    for (std::size_t i = 0; i < FIND_COUNT; ++i)
    {
      const Find& find = _state.finds[i];
      lostCount += find.state == FindState::Floating && DistanceBetween(find.position, FIND_PLACES[i]) > 1.0F ? 1 : 0;
    }
    if (lostCount > 0)
    {
      return Neuron::FillText(TextOf(TextId::QuestFetchLost), {{"count", std::to_string(lostCount)}});
    }
    const bool isWreckKnown = std::ranges::any_of(_state.finds, [](const Find& _find) { return _find.state != FindState::Unknown; });
    return isWreckKnown ? Neuron::FillText(TextOf(TextId::QuestSearchWreck), {{"count", std::to_string(outsideCount)}})
                        : std::string(TextOf(TextId::QuestFindSignal));
  }

  std::string_view WorkPrompt(const BattleSnapshot& _state) noexcept
  {
    if (!HasSalvage(_state.scenario) || !IsPlaying(_state) || !IsInRegion(_state))
    {
      return {};
    }
    if (DistanceBetween(_state.ship.flight.position, DOCK_PLACE) < DOCK_RADIUS_UNITS)
    {
      return _state.ship.holdCount > 0 && _state.story.power != Power::Dark ? TextOf(TextId::PromptUnload)
                                                                            : std::string_view{}; // Going inside belongs to the station.
    }
    if (const std::size_t inReach = FindInReach(_state.ship.flight, _state.finds); inReach < FIND_COUNT)
    {
      if (_state.story.power != Power::Full && IsInWreck(_state.finds[inReach], inReach))
      {
        return TextOf(TextId::PromptNeedsLight);
      }
      return _state.ship.holdCount < HOLD_SIZE ? TextOf(TextId::PromptTake) : TextOf(TextId::PromptHoldFull);
    }
    return {};
  }

  std::optional<FindKind> FindToExplain(const BattleSnapshot& _state) noexcept
  {
    constexpr float CLOSE_UNITS = 75.0F;
    std::optional<FindKind> best;
    if (_state.story.power != Power::Full)
    {
      return best; // It cannot be taken yet, so nobody has to choose.
    }
    float bestDistance = CLOSE_UNITS;
    for (std::size_t i = 0; i < FIND_COUNT; ++i)
    {
      const float distance = DistanceBetween(PlaceFromShip(_state, _state.finds[i].position), _state.ship.flight.position);
      if (_state.finds[i].state == FindState::Floating && distance < bestDistance)
      {
        best = static_cast<FindKind>(i);
        bestDistance = distance;
      }
    }
    return best;
  }

  std::string_view SalvageCallout(const BattleSnapshot& _state) noexcept
  {
    constexpr float NEAR_HOME_UNITS = 320.0F;
    constexpr float START_SECONDS = 6.0F;
    if (!HasSalvage(_state.scenario))
    {
      return {};
    }
    const std::uint8_t holdCount = _state.ship.holdCount;
    const StoryStep step = StepOf(_state.story);
    const bool isAtWreck = DistanceBetween(_state.ship.flight.position, PlaceFromShip(_state, WRECK_PLACE)) < NEAR_HOME_UNITS;
    if (holdCount > 0)
    {
      if (DistanceBetween(_state.ship.flight.position, PlaceFromShip(_state, DOCK_PLACE)) < NEAR_HOME_UNITS)
      {
        return TextOf(TextId::CalloutUnload);
      }
      if (holdCount == HOLD_SIZE)
      {
        return TextOf(TextId::CalloutHoldFull);
      }
      const auto destroyedCount = std::ranges::count(_state.contacts, ContactState::Destroyed, &Contact::state);
      if (destroyedCount >= std::min<std::ptrdiff_t>(holdCount, RAIDER_COUNT) || !isAtWreck)
      {
        return isAtWreck ? TextOf(TextId::CalloutQuietAgain) : std::string_view{};
      }
      constexpr std::array<TextId, HOLD_SIZE - 1> WARNINGS{TextId::CalloutFirstRaider, TextId::CalloutSecondRaider,
                                                           TextId::CalloutThirdRaider};
      return TextOf(WARNINGS[holdCount - 1U]);
    }
    const bool isUntouched = std::ranges::all_of(_state.finds, [](const Find& _find) { return _find.state == FindState::Floating; });
    if (isAtWreck && step == StoryStep::BringBreaker)
    {
      return TextOf(TextId::CalloutLightFirst);
    }
    if (isUntouched && isAtWreck && (step == StoryStep::LookAround || step == StoryStep::FirstRaider))
    {
      return TextOf(TextId::CalloutTouchCallsRaider);
    }
    if (isUntouched && isAtWreck)
    {
      return TextOf(TextId::CalloutSixThings);
    }
    return _state.elapsedSeconds < START_SECONDS && std::ranges::any_of(_state.finds, IsOutside) ? TextOf(TextId::CalloutSignal)
                                                                                                 : std::string_view{};
  }

} // namespace Game
