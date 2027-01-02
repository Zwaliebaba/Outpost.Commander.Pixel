#include "pch.h"

#include "SalvageTexts.h"

#include "GameTexts.h"
#include "PartsTexts.h"
#include "Warren.h"

#include <format>

using namespace DirectX;
using namespace Neuron;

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

    bool CanShowWork(const BattleSnapshot& _state) noexcept
    {
      return HasSalvage(_state.scenario) && IsPlaying(_state) && IsInRegion(_state) && !_state.isDocked && !_state.ship.isPod;
    }

    bool IsInDockRing(const BattleSnapshot& _state) noexcept
    {
      return DistanceBetween(_state.ship.flight.position, DOCK_PLACE) < DOCK_RADIUS_UNITS;
    }

    bool CanDockOrStartGenerator(const BattleSnapshot& _state) noexcept
    {
      const StoryStep step = StepOf(_state.story);
      return step != StoryStep::FindBreaker && step != StoryStep::FirstRaider;
    }

    bool IsLooseFind(const BattleSnapshot& _state, std::size_t _index) noexcept
    {
      return _index < FIND_COUNT && _state.finds[_index].state == FindState::Floating &&
             (StepOf(_state.story) >= StoryStep::Open || !IsInWreck(_state.finds[_index], _index));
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

  std::span<const Find> FindsOfWreck(const BattleSnapshot& _state) noexcept
  {
    return std::span(_state.finds).first(WRECK_FIND_COUNT);
  }

  std::string QuestText(const BattleSnapshot& _state)
  {
    const auto outsideCount = std::ranges::count_if(FindsOfWreck(_state), IsOutside);
    std::size_t lostCount = 0; // Floats somewhere else: where a ship was lost, or where it was dropped.
    for (std::size_t i = 0; i < FIND_COUNT; ++i)
    {
      const Find& find = _state.finds[i];
      lostCount +=
        find.state == FindState::Floating && (i >= WRECK_FIND_COUNT || DistanceBetween(find.position, FIND_PLACES[i]) > 1.0F) ? 1 : 0;
    }
    if (HasSalvage(_state.scenario) && _state.ship.holdCount > 0)
    {
      const bool hasRoom = _state.ship.holdCount < HOLD_SIZE && (outsideCount > 0 || lostCount > 0);
      return std::string(TextOf(hasRoom ? TextId::QuestTakeAnother : TextId::QuestBringHome));
    }
    if (!HasSalvage(_state.scenario) || (outsideCount == 0 && lostCount == 0))
    {
      const auto destroyedCount = std::ranges::count(_state.contacts, ContactState::Destroyed, &Contact::state);
      return FillText(TextOf(TextId::QuestDestroy), {{"done", std::to_string(destroyedCount)}, {"all", std::to_string(RAIDER_COUNT)}});
    }
    if (lostCount > 0)
    {
      return FillText(TextOf(TextId::QuestFetchLost), {{"count", std::to_string(lostCount)}});
    }
    const bool isWreckKnown =
      std::ranges::any_of(FindsOfWreck(_state), [](const Find& _find) { return _find.state != FindState::Unknown; });
    return isWreckKnown ? FillText(TextOf(TextId::QuestSearchWreck), {{"count", std::to_string(outsideCount)}})
                        : std::string(TextOf(TextId::QuestFindSignal));
  }

  std::string_view WorkAdvice(const BattleSnapshot& _state, std::string_view _action) noexcept
  {
    if (_action.empty())
    {
      return {};
    }
    const float speed = XMVectorGetX(XMVector2Length(XMLoadFloat2(&_state.ship.flight.velocity)));
    if (speed >= WORK_SPEED_UNITS_PER_SECOND)
    {
      return TextOf(TextId::PromptStop);
    }
    constexpr float STARTLED_SECONDS = 0.5F; // The same wait after a hit in SalvageRun, PartsRun and StoryRun.
    if (_state.ship.sinceHurtSeconds <= STARTLED_SECONDS)
    {
      return TextOf(TextId::PromptRecover);
    }
    return _state.workFraction > 0.0F ? TextOf(TextId::PromptWorking) : _action;
  }

  std::string_view WorkPrompt(const BattleSnapshot& _state) noexcept
  {
    if (!CanShowWork(_state))
    {
      return {};
    }
    if (IsInDockRing(_state))
    {
      return _state.ship.holdCount > 0 && StepOf(_state.story) >= StoryStep::Open
               ? WorkAdvice(_state, TextOf(TextId::PromptUnload))
               : std::string_view{}; // Going inside also belongs to the story.
    }
    if (IsLooseFind(_state, FindInReach(_state.ship.flight, _state.finds)))
    {
      return _state.ship.holdCount < HOLD_SIZE ? WorkAdvice(_state, TextOf(TextId::PromptTake)) : TextOf(TextId::PromptHoldFull);
    }
    return {};
  }

  std::string RepairText(const BattleSnapshot& _state)
  {
    const CombatShip& ship = _state.ship;
    const bool isWhole = ship.hull >= ship.FullHull() && ship.shield >= ship.FullShield();
    if (!CanShowWork(_state) || !IsAtDock(ship.flight) || isWhole)
    {
      return {};
    }
    const float seconds = RepairWaitSeconds(ship);
    return seconds > 0.0F ? FillText(TextOf(TextId::PromptRepairWait), {{"seconds", std::format("{:.0f}", std::ceil(seconds))}})
                          : std::string(TextOf(TextId::PromptRepairing));
  }

  std::string_view InteractionPrompt(const BattleSnapshot& _state) noexcept
  {
    if (!CanShowWork(_state))
    {
      return {};
    }
    const bool isInRing = IsInDockRing(_state);
    const std::string_view work = WorkPrompt(_state);
    const StoryStep step = StepOf(_state.story);
    if (!isInRing && !work.empty() && _state.ship.holdCount < HOLD_SIZE)
    {
      return work; // The cable takes the find before the rest.
    }
    const XMFLOAT2& ship = _state.ship.flight.position;
    if (_state.story.caller == CallerState::Floating && DistanceBetween(ship, _state.callerPlace) < CALLER_REACH_UNITS)
    {
      return WorkAdvice(_state, TextOf(TextId::PromptTake));
    }
    if (_state.story.power == Power::Emergency && DistanceBetween(ship, BREAKER_PLACE) < WORK_REACH_UNITS)
    {
      return WorkAdvice(_state, TextOf(TextId::EveningTakeBreaker));
    }
    if (HasWreckAtHome(_state.story) && _state.story.secondShip.NeedsIce() && DistanceBetween(ship, ICE_PLACE) < ICE_REACH_UNITS)
    {
      return WorkAdvice(_state, TextOf(TextId::RepairCutIce));
    }
    if (_state.courier.state == CourierState::Towed && DistanceBetween(ship, DOCK_PLACE) > HARBOR_UNITS)
    {
      return TextOf(TextId::CourierLetGo); // This is a press of F, not a held interaction.
    }
    if (_state.courier.state == CourierState::Adrift && _state.story.trail >= Trail::ListRead && _state.story.trail < Trail::CourierHome &&
        DistanceBetween(ship, _state.courier.position) < WORK_REACH_UNITS)
    {
      return WorkAdvice(_state, TextOf(_state.story.trail == Trail::ListRead ? TextId::CourierLookInside : TextId::CourierTow));
    }
    if (step == StoryStep::TakeKey && DistanceBetween(ship, KEY_PLACE) < WORK_REACH_UNITS)
    {
      return WorkAdvice(_state, TextOf(TextId::TrailTakeKey));
    }
    if (isInRing && CanDockOrStartGenerator(_state))
    {
      if (step == StoryStep::Arrive || step == StoryStep::BringBreaker)
      {
        return WorkAdvice(_state, TextOf(step == StoryStep::Arrive ? TextId::EveningStartGenerator : TextId::EveningPutBreaker));
      }
      return !work.empty() ? work : WorkAdvice(_state, TextOf(TextId::PromptGoInside));
    }
    if (const std::string_view parts = PartsPrompt(_state); !parts.empty())
    {
      return WorkAdvice(_state, parts); // Even a full hold leaves room in the locker.
    }
    if (!work.empty())
    {
      return work; // The hold is full and nothing else can be taken.
    }
    if (FindToExplain(_state).has_value())
    {
      return TextOf(_state.ship.holdCount < HOLD_SIZE ? TextId::PromptApproachFind : TextId::PromptHoldFull);
    }
    constexpr float CLOSE_TO_DOCK_UNITS = 100.0F;
    return CanDockOrStartGenerator(_state) && DistanceBetween(ship, DOCK_PLACE) < CLOSE_TO_DOCK_UNITS ? TextOf(TextId::PromptApproachDock)
                                                                                                      : std::string_view{};
  }

  std::optional<FindKind> FindToExplain(const BattleSnapshot& _state) noexcept
  {
    if (!CanShowWork(_state) || IsInDockRing(_state))
    {
      return std::nullopt;
    }
    // If the cable is in reach, show the one it can actually take, even when two dropped finds are close together.
    const std::size_t inReach = FindInReach(_state.ship.flight, _state.finds);
    if (inReach < FIND_COUNT)
    {
      return IsLooseFind(_state, inReach) ? std::optional{static_cast<FindKind>(inReach)} : std::nullopt;
    }
    constexpr float CLOSE_UNITS = 75.0F;
    std::optional<FindKind> best;
    float bestDistance = CLOSE_UNITS;
    for (std::size_t i = 0; i < FIND_COUNT; ++i)
    {
      const float distance = DistanceBetween(_state.finds[i].position, _state.ship.flight.position);
      if (IsLooseFind(_state, i) && distance < bestDistance)
      {
        best = static_cast<FindKind>(i);
        bestDistance = distance;
      }
    }
    return best;
  }

  std::string FindPanelTitle(FindKind _kind)
  {
    return FillText(TextOf(TextId::HoldFindTitle),
                    {{"name", std::string(TextOf(_kind).name)}, {"slot", std::string(TextOf(FitPlaceOf(_kind)).name)}});
  }

  std::string PickupShieldPrice(const CombatShip& _ship)
  {
    if (_ship.holdCount >= HOLD_SIZE)
    {
      return std::string(TextOf(TextId::PromptHoldFull));
    }
    if (_ship.WholeShield() <= 0.0F)
    {
      return std::string(TextOf(TextId::HoldCostNoShield));
    }
    const float next = ShieldLeft(_ship.holdCount + 1);
    return FillText(TextOf(TextId::HoldCost), {{"now", std::format("{:.0f}", _ship.FullShield())},
                                               {"then", std::format("{:.0f}", _ship.WholeShield() * next)},
                                               {"percent", std::format("{:.0f}", next * 100.0F)}});
  }

  std::string_view SalvageCallout(const BattleSnapshot& _state) noexcept
  {
    constexpr float NEAR_HOME_UNITS = 320.0F;
    constexpr float CLOSE_UNITS = 150.0F;
    constexpr float START_SECONDS = 6.0F;
    if (!HasSalvage(_state.scenario))
    {
      return {};
    }
    const std::uint8_t holdCount = _state.ship.holdCount;
    const float toWreckUnits = DistanceBetween(_state.ship.flight.position, PlaceFromShip(_state, WRECK_PLACE));
    const bool isAtWreck = toWreckUnits < NEAR_HOME_UNITS;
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
      // Who was destroyed before this trip says nothing about who is on the way now.
      const auto isAround = [](const Contact& _contact)
      { return _contact.state != ContactState::Unknown && _contact.state != ContactState::Destroyed; };
      if (!isAtWreck || std::ranges::none_of(_state.contacts, isAround))
      {
        return isAtWreck ? TextOf(TextId::CalloutQuietAgain) : std::string_view{};
      }
      constexpr std::array<TextId, HOLD_SIZE - 1> WARNINGS{TextId::CalloutFirstRaider, TextId::CalloutSecondRaider,
                                                           TextId::CalloutThirdRaider};
      return TextOf(WARNINGS[holdCount - 1U]);
    }
    const bool isUntouched =
      std::ranges::all_of(FindsOfWreck(_state), [](const Find& _find) { return _find.state == FindState::Floating; });
    if (isUntouched && isAtWreck)
    {
      return TextOf(toWreckUnits < CLOSE_UNITS ? TextId::CalloutTouchCallsRaider : TextId::CalloutSixThings);
    }
    return _state.elapsedSeconds < START_SECONDS && std::ranges::any_of(FindsOfWreck(_state), IsOutside) ? TextOf(TextId::CalloutSignal)
                                                                                                         : std::string_view{};
  }

} // namespace Game
