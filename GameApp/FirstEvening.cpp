#include "pch.h"

#include "FirstEvening.h"

#include "AbilityTexts.h"
#include "Controls.h"
#include "GameTextures.h"
#include "GameTexts.h"
#include "Salvage.h"
#include "SalvageTexts.h"
#include "StoryTexts.h"
#include "Warren.h"
#include "WorkshopView.h"

#include <ranges>
#include <utility>

using namespace DirectX;
using namespace Neuron;

namespace Game
{

  namespace
  {

    constexpr float NEAR_UNITS = 200.0F;

    float DistanceTo(const BattleSnapshot& _state, const XMFLOAT2& _place) noexcept
    {
      const XMFLOAT2 there = PlaceFromShip(_state, _place);
      return XMVectorGetX(XMVector2Length(XMVectorSubtract(XMLoadFloat2(&there), XMLoadFloat2(&_state.ship.flight.position))));
    }

    EveningText SaidByInes(std::string_view _line, std::string_view _action)
    {
      return {.speaker = NameOf(Person::Ines), .face = Person::Ines, .line = std::string(_line), .action = _action};
    }
    EveningText SaidByInes(std::string_view _line, TextId _action)
    {
      return SaidByInes(_line, TextOf(_action));
    }
    EveningText SaidByInes(TextId _line, std::string_view _action)
    {
      return SaidByInes(TextOf(_line), _action);
    }
    EveningText SaidByInes(TextId _line, TextId _action)
    {
      return SaidByInes(TextOf(_line), _action);
    }

    /// Keep the spoken line, and make its action reflect whether the crew can work.
    EveningText WorkingHere(const BattleSnapshot& _state, EveningText _text)
    {
      _text.action = WorkAdvice(_state, _text.action);
      return _text;
    }

    /// Fly there, or what to do when the ship has arrived.
    std::string_view AtHome(const BattleSnapshot& _state, TextId _whenThere) noexcept
    {
      return DistanceTo(_state, DOCK_PLACE) < DOCK_RADIUS_UNITS ? WorkAdvice(_state, TextOf(_whenThere)) : TextOf(TextId::EveningFlyHome);
    }

    EveningText ArrivalOf(const BattleSnapshot& _state)
    {
      const float distance = DistanceTo(_state, DOCK_PLACE);
      if (distance > NEAR_UNITS)
      {
        return {.speaker = TextOf(TextId::EveningFarshield),
                .line = std::string(TextOf(TextId::EveningOrder)),
                .action = TextOf(TextId::EveningFlyThere)};
      }
      EveningText text =
        SaidByInes(TextId::EveningDark, distance < DOCK_RADIUS_UNITS ? TextId::EveningStartGenerator : TextId::EveningStopInRing);
      text.speaker = TextOf(TextId::EveningInes); // The first time it also says who that is.
      return distance < DOCK_RADIUS_UNITS ? WorkingHere(_state, std::move(text)) : text;
    }

    bool IsSeen(const Contact& _contact) noexcept
    {
      return _contact.state == ContactState::Seen;
    }

    bool IsAround(const Contact& _contact) noexcept
    {
      return _contact.state != ContactState::Unknown && _contact.state != ContactState::Destroyed;
    }

    /// One Raider, one thing to do about it. What cannot wait comes first.
    EveningText FightOf(const BattleSnapshot& _state, const EveningFight& _fight, const EveningText& _otherwise)
    {
      if (!_state.marks.empty())
      {
        return SaidByInes(TextId::EveningCharge, TextId::EveningBurst);
      }
      bool isJamWaiting = false;
      for (std::uint8_t i = 0; i < RAIDER_COUNT; ++i)
      {
        const Contact& contact = _state.contacts[i];
        const bool isPreparing = IsSeen(contact) && contact.castFraction > 0.0F;
        if (isPreparing && _state.ship.abilities.jamSeconds <= 0.0F && CanUse(Ability::Jam, _state, i))
        {
          return SaidByInes(TextId::EveningAims, TextId::EveningJam);
        }
        isJamWaiting = isJamWaiting || (isPreparing && _state.ship.abilities.jamSeconds > 0.0F);
      }
      if (!_fight.isAttacking)
      {
        return _otherwise;
      }
      const bool isOpen = _fight.targetIndex < RAIDER_COUNT && _state.contacts[_fight.targetIndex].isOpen;
      const TextId waiting = isJamWaiting ? TextId::EveningJamWaits : TextId::EveningWatch;
      EveningText text = SaidByInes(isOpen ? TextId::EveningIsOpen : waiting, TextId::EveningKeepNose);
      if (!_fight.advice.empty())
      {
        text.action = _fight.advice;
        return text;
      }
      constexpr float HOT = 0.85F;
      if (IsKnown(Ability::Vent, _state) && _state.ship.HeatFraction() > HOT && WaitSeconds(_state.ship, Ability::Vent) <= 0.0F)
      {
        return SaidByInes(TextId::EveningHot, TextId::EveningVent);
      }
      if (IsKnown(Ability::Lance, _state) && IsMomentFor(Ability::Lance, _state, _fight.targetIndex) &&
          CanUse(Ability::Lance, _state, _fight.targetIndex))
      {
        return SaidByInes(TextId::EveningAimed, TextId::EveningLance);
      }
      return text;
    }

    EveningText FirstFightOf(const BattleSnapshot& _state, const EveningFight& _fight)
    {
      if (std::ranges::none_of(_state.contacts, IsSeen))
      {
        return SaidByInes(TextId::EveningComing, TextId::EveningWait);
      }
      return FightOf(_state, _fight, SaidByInes(TextId::EveningRaider, TextId::EveningAttack));
    }

    /// The evening is over, but nothing of the wreck is at home yet.
    bool IsFirstTrip(const BattleSnapshot& _state) noexcept
    {
      return StepOf(_state.story) == StoryStep::Open && !IsAnyAtHome(_state);
    }

    /// Before the Warren is found, what somebody takes from the wreck still goes home first. A loaded ship is too slow to run from there.
    bool IsOnSalvageTrip(const BattleSnapshot& _state) noexcept
    {
      const StoryStep step = StepOf(_state.story);
      const bool isReaching = _state.ship.holdCount > 0 || FindInReach(_state.ship.flight, _state.finds) < FIND_COUNT;
      const bool isFreeToGo = step == StoryStep::Open || step == StoryStep::FindWarren || step == StoryStep::FindCourier;
      return IsFirstTrip(_state) || ((isFreeToGo || HasWreckAtHome(_state.story)) && isReaching);
    }

    /// The Raider that is on its way home, and shows where that is.
    const Contact* RunnerOf(const BattleSnapshot& _state) noexcept
    {
      const auto runner =
        std::ranges::find_if(_state.contacts, [](const Contact& _contact) { return IsAround(_contact) && _contact.isRunningHome; });
      return runner != _state.contacts.end() ? &*runner : nullptr;
    }

    WarrenPart PartOfWarren(const BattleSnapshot& _state, const XMFLOAT2& _place) noexcept
    {
      const XMFLOAT2 warren = PlaceFromShip(_state, WARREN_PLACE); // The ship may be in another sector.
      return WarrenPartAt({_place.x - warren.x + WARREN_PLACE.x, _place.y - warren.y + WARREN_PLACE.y});
    }
    WarrenPart PartOfWarren(const BattleSnapshot& _state) noexcept
    {
      return PartOfWarren(_state, _state.ship.flight.position);
    }

    /// From here both ways into the Warren are in the picture, or nearly so.
    bool IsBeforeWarren(const BattleSnapshot& _state) noexcept
    {
      constexpr float CHOOSING_UNITS = WARREN_SEEN_UNITS + 120.0F;
      return DistanceTo(_state, WARREN_PLACE) < CHOOSING_UNITS && PartOfWarren(_state) == WarrenPart::Outside;
    }

    /// The two that fly their rounds are destroyed, and the next two are on their way.
    bool IsPatrolGone(const BattleSnapshot& _state) noexcept
    {
      constexpr std::ptrdiff_t PATROL_COUNT = 2;
      return std::ranges::count(_state.contacts, ContactState::Destroyed, &Contact::state) >= PATROL_COUNT &&
             std::ranges::none_of(_state.contacts, IsAround);
    }

    /// On the trail the automatic attack may still be on for somebody who is far away or gone. Then the way matters more.
    EveningText FightOnTrailOf(const BattleSnapshot& _state, const EveningFight& _fight, const EveningText& _otherwise)
    {
      constexpr float FIGHT_UNITS = 300.0F; // A little further than the cannon reaches.
      const auto isNear = [&](const Contact& _contact)
      {
        const XMVECTOR apart = XMVectorSubtract(XMLoadFloat2(&_contact.position), XMLoadFloat2(&_state.ship.flight.position));
        return XMVectorGetX(XMVector2Length(apart)) < FIGHT_UNITS;
      };
      EveningFight fight = _fight;
      fight.isAttacking = _fight.isAttacking && _fight.targetIndex < RAIDER_COUNT && IsSeen(_state.contacts[_fight.targetIndex]) &&
                          isNear(_state.contacts[_fight.targetIndex]);
      return FightOf(_state, fight, _otherwise);
    }

    EveningText ShowUsOf(const BattleSnapshot& _state, const EveningFight& _fight)
    {
      if (const Contact* runner = RunnerOf(_state); runner != nullptr)
      {
        if (runner->state == ContactState::LastKnown)
        {
          return SaidByInes(TextId::TrailWentThere, TextId::TrailFollowArrow);
        }
        return SaidByInes(TextId::TrailRuns, _fight.isAttacking ? TextId::TrailStopAndFollow : TextId::TrailFollow);
      }
      if (std::ranges::any_of(_state.contacts, IsSeen))
      {
        return FightOf(_state, _fight, SaidByInes(TextId::TrailTwoOfThem, TextId::TrailAttackOne));
      }
      return IsPatrolGone(_state) ? SaidByInes(TextId::TrailNoneLeft, TextId::TrailWaitHere)
                                  : SaidByInes(TextId::TrailShowUs, TextId::TrailFlyToRaiders);
    }

    /// On the way in. The guard of this way is the only Raider that matters.
    EveningText WayInOf(const BattleSnapshot& _state, const EveningFight& _fight)
    {
      const WarrenPart part = PartOfWarren(_state);
      if (part != WarrenPart::Outside && StepOf(_state.story) == StoryStep::TakeKey && DistanceTo(_state, KEY_PLACE) > WORK_REACH_UNITS)
      {
        return FightOnTrailOf(_state, _fight, SaidByInes(TextId::TrailWallOpen, TextId::TrailFlyToKey));
      }
      if (part == WarrenPart::Hoard)
      {
        const bool isThere = DistanceTo(_state, KEY_PLACE) < WORK_REACH_UNITS;
        const EveningText text = isThere ? WorkingHere(_state, SaidByInes(TextId::TrailKey, TextId::TrailTakeKey))
                                         : SaidByInes(TextId::TrailKey, TextId::TrailStopAtKey);
        return FightOnTrailOf(_state, _fight, text);
      }
      if (part == WarrenPart::Outside)
      {
        return FightOnTrailOf(_state, _fight,
                              IsBeforeWarren(_state) ? SaidByInes(TextId::TrailTwoWays, TextId::TrailChoose)
                                                     : SaidByInes(TextId::TrailBackThere, TextId::TrailFollowArrow));
      }
      const bool isLeft = part == WarrenPart::LeftWay;
      const RaiderKind guard = isLeft ? RaiderKind::Ram : RaiderKind::Lurker;
      const auto isBeaten = [&](const Contact& _contact)
      {
        return _contact.state == ContactState::Destroyed && _contact.kind == guard &&
               PartOfWarren(_state, _contact.position) != WarrenPart::Outside;
      };
      if (std::ranges::any_of(_state.contacts, isBeaten))
      {
        return FightOnTrailOf(_state, _fight, SaidByInes(TextId::TrailIsFree, TextId::TrailFlyToKey));
      }
      return FightOnTrailOf(_state, _fight,
                            isLeft ? SaidByInes(TextId::TrailInLeft, TextId::TrailFightOrWait)
                                   : SaidByInes(TextId::TrailInRight, TextId::TrailSlowly));
    }

    /// In the heavy ship, to the wall that stopped the other one.
    EveningText ToWallOf(const BattleSnapshot& _state, const EveningFight& _fight)
    {
      const bool isFooling =
        _state.ship.IsDisguised() && std::ranges::any_of(_state.contacts, [](const Contact& _contact) { return _contact.isFooled; });
      if (isFooling && _fight.isAttacking)
      {
        return FightOnTrailOf(_state, _fight, SaidByInes(TextId::RepairCannonIsOn, TextId::RepairHoldFire));
      }
      if (PartOfWarren(_state) != WarrenPart::Outside)
      {
        return FightOnTrailOf(_state, _fight, SaidByInes(TextId::TrailPushThrough, TextId::TrailIntoWall));
      }
      return FightOnTrailOf(_state, _fight,
                            SaidByInes(isFooling ? TextId::RepairNobodyLooks : TextId::TrailHeavyEnough,
                                       IsBeforeWarren(_state) ? TextId::TrailChoose : TextId::TrailFollowArrow));
    }

    EveningText WayHomeOf(const BattleSnapshot& _state, const EveningFight& _fight)
    {
      if (PartOfWarren(_state) != WarrenPart::Outside)
      {
        return FightOnTrailOf(_state, _fight, SaidByInes(TextId::TrailHaveKey, TextId::TrailWayOut));
      }
      return FightOnTrailOf(_state, _fight, SaidByInes(TextId::TrailCarryKey, AtHome(_state, TextId::EveningGoInside)));
    }

    /// A find that floats away from its place in the wreck, where a ship was lost or where it was dropped.
    std::optional<XMFLOAT2> PlaceOfLost(const BattleSnapshot& _state) noexcept
    {
      for (std::size_t i = 0; i < FIND_COUNT; ++i)
      {
        if (_state.finds[i].state == FindState::Floating && !IsInWreck(_state.finds[i], i))
        {
          return _state.finds[i].position;
        }
      }
      return std::nullopt;
    }

    /// The first time out with the hold: one thing to take, what it costs, and then home.
    EveningText TripOf(const BattleSnapshot& _state, const EveningFight& _fight)
    {
      const int holdCount = _state.ship.holdCount;
      const bool isNearHome = DistanceTo(_state, DOCK_PLACE) < NEAR_UNITS;
      const auto raider = std::ranges::find_if(_state.contacts, IsSeen);
      if (raider != _state.contacts.end() && !isNearHome)
      {
        constexpr int FAR_ABOVE = 3; // Levels.
        const bool isFarAbove = raider->level >= _state.ship.progress.level + FAR_ABOVE;
        const TextId meets = holdCount > 0 ? TextId::EveningTripRaider : TextId::EveningRaider;
        return FightOnTrailOf(_state, _fight,
                              isFarAbove ? SaidByInes(TextId::EveningFarAbove, TextId::EveningFlyHome)
                                         : SaidByInes(meets, holdCount > 0 ? TextId::EveningAttackOrHome : TextId::EveningAttack));
      }
      if (holdCount > 0 && isNearHome)
      {
        const bool isInRing = DistanceTo(_state, DOCK_PLACE) < DOCK_RADIUS_UNITS;
        EveningText text = SaidByInes(TextId::EveningCarrying, isInRing ? TextId::EveningUnload : TextId::EveningStopInRing);
        return isInRing ? WorkingHere(_state, std::move(text)) : text;
      }
      if (holdCount < HOLD_SIZE && FindToExplain(_state).has_value() && FindInReach(_state.ship.flight, _state.finds) < FIND_COUNT)
      {
        return WorkingHere(_state, holdCount == 0 ? SaidByInes(TextId::EveningTakeFirst, TextId::EveningTake)
                                                  : SaidByInes(TextId::EveningTakeMore, TextId::EveningTakeOrHome));
      }
      if (holdCount > 0)
      {
        const bool isHeard = std::ranges::any_of(_state.contacts, IsAround);
        return SaidByInes(isHeard ? TextId::EveningHeard : TextId::EveningCarrying, TextId::EveningFlyHome);
      }
      if (PlaceOfLost(_state).has_value())
      {
        return SaidByInes(TextId::EveningLost, TextId::EveningFlyToLost);
      }
      return DistanceTo(_state, WRECK_PLACE) < NEAR_UNITS ? SaidByInes(TextId::EveningSixThings, TextId::EveningStopBesideOne)
                                                          : SaidByInes(TextId::EveningNext, TextId::EveningFlyToWreck);
    }

    float DistanceToCourier(const BattleSnapshot& _state) noexcept
    {
      return DistanceTo(_state, _state.courier.position);
    }

    EveningText SearchOf(const BattleSnapshot& _state, const EveningFight& _fight)
    {
      constexpr unsigned ALL = (1U << DRIFTING_WRECK_COUNT) - 1U;
      constexpr float BESIDE_UNITS = 70.0F;
      constexpr float BEFORE_MAP_UNITS = 500.0F; // Further out somebody has found the direction without it.
      if (IsAtWrecks(_state))
      {
        if (DistanceToCourier(_state) < WORK_REACH_UNITS)
        {
          return WorkingHere(_state, SaidByInes(TextId::CourierThereYouAre, TextId::CourierLookInside));
        }
        for (const XMFLOAT2& place : std::span(DRIFTING_WRECK_PLACES).subspan(1))
        {
          if (DistanceTo(_state, place) < BESIDE_UNITS && _state.ship.IsStill())
          {
            return SaidByInes(TextId::CourierNotThisOne, TextId::CourierLookAtEach);
          }
        }
        return SaidByInes(TextId::CourierThreeWrecks, _fight.wrecksLookedAt == ALL ? TextId::CourierStopBeside : TextId::CourierLookAtEach);
      }
      return !_fight.hasSeenMap && DistanceTo(_state, DOCK_PLACE) < BEFORE_MAP_UNITS
               ? SaidByInes(TextId::CourierToEarth, TextId::CourierOpenMap)
               : SaidByInes(TextId::CourierDark, TextId::TrailFollowArrow);
    }

    EveningText TowingOf(const BattleSnapshot& _state, const EveningFight& _fight)
    {
      if (_state.courier.state == CourierState::Towed)
      {
        if (std::ranges::none_of(_state.contacts, IsSeen) || DistanceTo(_state, DOCK_PLACE) < HARBOR_UNITS)
        {
          return SaidByInes(TextId::CourierHeavy, AtHome(_state, TextId::EveningGoInside));
        }
        const auto hasNoticed = [](const Contact& _contact) { return IsSeen(_contact) && _contact.noticeFraction >= 1.0F; };
        if (std::ranges::any_of(_state.contacts, hasNoticed))
        {
          return SaidByInes(_state.ship.fitted.Has(FindKind::HeatStore) ? TextId::CourierTooClose : TextId::CourierStopped,
                            TextId::CourierLetGo);
        }
        return _state.ship.ShownHeat() == HeatState::Cold ? SaidByInes(TextId::CourierUnseen, TextId::CourierKeepOutside)
                                                          : SaidByInes(TextId::CourierStopped, TextId::CourierLetGo);
      }
      const bool isThere = DistanceToCourier(_state) < WORK_REACH_UNITS;
      const bool hasTowed = StepOf(_state.story) == StoryStep::BringCourier;
      if (!hasTowed)
      {
        if (isThere)
        {
          const TextId glows = _state.ship.fitted.Has(FindKind::HeatStore) ? TextId::CourierWillHide : TextId::CourierWillGlow;
          return FightOnTrailOf(
            _state, _fight,
            WorkingHere(_state, SaidByInes(glows, _fight.fetchesHeatStore ? TextId::CourierFetchOrTow : TextId::CourierTow)));
        }
        return FightOnTrailOf(_state, _fight,
                              _fight.fetchesHeatStore ? SaidByInes(TextId::CourierFetch, AtHome(_state, TextId::EveningGoInside))
                                                      : SaidByInes(TextId::CourierGoBack, TextId::TrailFollowArrow));
      }
      if (std::ranges::any_of(_state.contacts, IsSeen))
      {
        return FightOnTrailOf(_state, _fight, SaidByInes(TextId::CourierWaits, TextId::TrailAttackOne)); // Nobody lets go to fly on.
      }
      return FightOnTrailOf(_state, _fight,
                            isThere ? WorkingHere(_state, SaidByInes(TextId::CourierBeside, TextId::CourierTow))
                                    : SaidByInes(TextId::CourierWaits, TextId::TrailFollowArrow));
    }

    /// The nearest pile with something that the Ram needs.
    const PartPile* PileToTake(const BattleSnapshot& _state) noexcept
    {
      const PartPile* nearest = nullptr;
      for (const PartPile& pile : _state.piles)
      {
        const bool isNearer = nearest == nullptr || DistanceTo(_state, pile.position) < DistanceTo(_state, nearest->position);
        nearest = IsAnyOf(pile.parts, PartsToFind(_state)) && isNearer ? &pile : nearest;
      }
      return nearest;
    }

    bool NeedsPart(const BattleSnapshot& _state, PartKind _kind) noexcept
    {
      return PartsToFind(_state).Of(_kind) > 0;
    }

    /// Who keeps watch there is destroyed, and the next ones come while nobody is outside.
    bool IsWarrenUnguarded(const BattleSnapshot& _state) noexcept
    {
      const auto isGuardGone = [&](const Contact& _contact)
      { return _contact.state == ContactState::Destroyed && PartOfWarren(_state, _contact.position) != WarrenPart::Outside; };
      const auto isSomebodyThere = [&](const Contact& _contact)
      { return IsAround(_contact) && PartOfWarren(_state, _contact.position) != WarrenPart::Outside; };
      return std::ranges::count_if(_state.contacts, isGuardGone) >= static_cast<std::ptrdiff_t>(WARREN_WAY_COUNT) &&
             std::ranges::none_of(_state.contacts, isSomebodyThere);
    }

    /// What Ines says about the Raiders that are in sight, and carry what she needs. Nothing when none of them does.
    std::optional<EveningText> CarriersOf(const BattleSnapshot& _state)
    {
      const auto isSeenWith = [&](PartKind _kind)
      {
        return NeedsPart(_state, _kind) && std::ranges::any_of(_state.contacts, [&](const Contact& _contact)
                                                               { return IsSeen(_contact) && _contact.cargo.Of(_kind) > 0; });
      };
      if (isSeenWith(PartKind::Lens))
      {
        return SaidByInes(TextId::RepairGuard, TextId::RepairChooseGuard);
      }
      const bool isQuickOne = isSeenWith(PartKind::Coil);
      const bool isHeavyOne = isSeenWith(PartKind::Servo);
      if (!isQuickOne && !isHeavyOne)
      {
        return std::nullopt;
      }
      const TextId one = isQuickOne ? TextId::RepairQuick : TextId::RepairHeavy;
      return SaidByInes(isQuickOne && isHeavyOne ? TextId::RepairBoth : one, TextId::RepairChooseOne);
    }

    /// Everything that the Ram needs is out here, in any order. What is near comes first.
    EveningText CollectingOf(const BattleSnapshot& _state)
    {
      if (const PartPile* pile = PileToTake(_state); pile != nullptr)
      {
        return DistanceTo(_state, pile->position) < CALLER_REACH_UNITS
                 ? WorkingHere(_state, SaidByInes(TextId::RepairPile, TextId::RepairTakePile))
                 : SaidByInes(TextId::RepairPile, TextId::RepairFlyToPile);
      }
      if (IsAtIce(_state))
      {
        return DistanceTo(_state, ICE_PLACE) < ICE_REACH_UNITS ? WorkingHere(_state, SaidByInes(TextId::RepairPale, TextId::RepairCutIce))
                                                               : SaidByInes(TextId::RepairPale, TextId::RepairStopAtIce);
      }
      if (std::optional<EveningText> carriers = CarriersOf(_state); carriers.has_value())
      {
        return *std::move(carriers);
      }
      const bool isInWarren = PartOfWarren(_state) != WarrenPart::Outside;
      if (NeedsPart(_state, PartKind::Lens) && (isInWarren || IsBeforeWarren(_state)))
      {
        return IsWarrenUnguarded(_state) ? SaidByInes(TextId::RepairNoGuard, TextId::EveningFlyHome)
                                         : SaidByInes(TextId::RepairGuard, isInWarren ? TextId::RepairFindGuard : TextId::RepairChooseWay);
      }
      if (IsRepairAboard(_state))
      {
        return SaidByInes(TextId::RepairAboard, AtHome(_state, TextId::EveningGoInside));
      }
      const bool needsRaiders = NeedsPart(_state, PartKind::Coil) || NeedsPart(_state, PartKind::Servo);
      if (needsRaiders && IsPatrolGone(_state))
      {
        return SaidByInes(TextId::RepairNoneLeft, AtHome(_state, TextId::EveningGoInside));
      }
      const SecondShip& ram = _state.story.secondShip;
      return SaidByInes(std::ranges::contains(ram.isDone, true) ? TextId::RepairNotYet : TextId::RepairTakeYourPick,
                        NextFor(ram, TextId::RepairFollowAny));
    }

    EveningText RepairOf(const BattleSnapshot& _state, const EveningFight& _fight)
    {
      const SecondShip& ram = _state.story.secondShip;
      if (!ram.isLookedAt)
      {
        return FightOnTrailOf(_state, _fight, SaidByInes(TextId::RepairComeAndSee, AtHome(_state, TextId::EveningGoInside)));
      }
      if (_state.ship.IsDisguised())
      {
        const bool isKnown =
          std::ranges::any_of(_state.contacts, [](const Contact& _contact) { return IsSeen(_contact) && !_contact.isFooled; });
        const bool isFooling = std::ranges::any_of(_state.contacts, IsSeen);
        if (!isKnown && _fight.isAttacking)
        {
          return FightOnTrailOf(_state, _fight, SaidByInes(TextId::RepairCannonIsOn, TextId::RepairHoldFire));
        }
        return isKnown ? FightOnTrailOf(_state, _fight, SaidByInes(TextId::RepairTheyKnow, TextId::EveningAttack))
                       : FightOnTrailOf(_state, _fight,
                                        isFooling ? SaidByInes(TextId::RepairNobodyLooks, TextId::RepairThenTheyKnow)
                                                  : SaidByInes(TextId::RepairQuietRide, TextId::RepairAnywhere));
      }
      if (ram.IsWhole())
      {
        return FightOnTrailOf(_state, _fight, SaidByInes(TextId::RepairIsWhole, AtHome(_state, TextId::EveningGoInside)));
      }
      return IsOnSalvageTrip(_state) ? TripOf(_state, _fight) : FightOnTrailOf(_state, _fight, CollectingOf(_state));
    }

    /// The wall stops us, and at home stands something that it does not stop.
    EveningText WallOf(const BattleSnapshot& _state, const EveningFight& _fight)
    {
      const SecondShip& ram = _state.story.secondShip;
      if (_state.ship.kind != OwnShip::Wren)
      {
        return ToWallOf(_state, _fight);
      }
      if (!ram.isLookedAt && (PartOfWarren(_state) != WarrenPart::Outside || IsBeforeWarren(_state)))
      {
        return FightOnTrailOf(_state, _fight, SaidByInes(TextId::TrailTooLight, TextId::EveningFlyHome));
      }
      if (ram.hasChosen)
      {
        return FightOnTrailOf(_state, _fight, SaidByInes(TextId::TrailTakeHeavy, AtHome(_state, TextId::EveningGoInside)));
      }
      return RepairOf(_state, _fight);
    }

  } // namespace

  bool IsAtIce(const BattleSnapshot& _state) noexcept
  {
    constexpr float ICE_SEEN_UNITS = 260.0F;
    return HasWreckAtHome(_state.story) && _state.story.secondShip.NeedsIce() && DistanceTo(_state, ICE_PLACE) < ICE_SEEN_UNITS;
  }

  std::vector<EveningGoal> RepairGoalsOf(const BattleSnapshot& _state)
  {
    const bool isCollecting = HasWreckAtHome(_state.story) && _state.story.secondShip.IsInWork();
    if (!HasSalvage(_state.scenario) || _state.ship.isPod || !isCollecting || _state.ship.holdCount > 0)
    {
      return {};
    }
    if (const PartPile* pile = PileToTake(_state); pile != nullptr)
    {
      return {{.place = PlaceFromShip(_state, pile->position), .name = TextOf(TextId::RepairParts)}};
    }
    std::vector<EveningGoal> goals;
    if (_state.story.secondShip.NeedsIce())
    {
      goals.push_back({.place = PlaceFromShip(_state, ICE_PLACE), .name = TextOf(TextId::RepairIce)});
    }
    // Whoever is known out there has an arrow already.
    const bool needsRaiders = NeedsPart(_state, PartKind::Coil) || NeedsPart(_state, PartKind::Servo);
    if (needsRaiders && std::ranges::none_of(_state.contacts, IsAround) && !IsPatrolGone(_state))
    {
      goals.push_back({.place = PlaceFromShip(_state, FAR_PATROL_PLACE), .name = TextOf(TextId::RepairRaiders)});
    }
    if (NeedsPart(_state, PartKind::Lens) && !IsBeforeWarren(_state) && PartOfWarren(_state) == WarrenPart::Outside &&
        !IsWarrenUnguarded(_state))
    {
      goals.push_back({.place = PlaceFromShip(_state, WARREN_PLACE), .name = TextOf(TextId::RepairWarren)});
    }
    return goals;
  }

  bool IsAtWrecks(const BattleSnapshot& _state) noexcept
  {
    return HasSalvage(_state.scenario) && StepOf(_state.story) == StoryStep::FindCourier && !_state.ship.isPod &&
           DistanceTo(_state, WRECKS_PLACE) < WRECKS_SEEN_UNITS;
  }

  bool IsLetterShown(const BattleSnapshot& _state) noexcept
  {
    return HasSalvage(_state.scenario) && StepOf(_state.story) == StoryStep::ReadLetter && !_state.ship.isPod &&
           DistanceToCourier(_state) < WORK_REACH_UNITS && std::ranges::none_of(_state.contacts, IsSeen);
  }

  bool IsBesideCourier(const BattleSnapshot& _state) noexcept
  {
    return !_state.ship.isPod && _state.courier.state == CourierState::Adrift && DistanceToCourier(_state) < WORK_REACH_UNITS;
  }

  std::optional<XMFLOAT2> CourierOnMap(const BattleSnapshot& _state) noexcept
  {
    const StoryStep step = StepOf(_state.story);
    if (step == StoryStep::FindCourier)
    {
      return WRECKS_PLACE;
    }
    const bool isWaiting = _state.courier.state == CourierState::Adrift;
    return isWaiting && (step == StoryStep::ReadLetter || step == StoryStep::BringCourier) ? std::optional{_state.courier.position}
                                                                                           : std::nullopt;
  }

  std::optional<EveningText> EveningOnMap(const BattleSnapshot& _state)
  {
    return StepOf(_state.story) == StoryStep::FindCourier ? std::optional{SaidByInes(TextId::CourierDark, TextId::CourierCloseMap)}
                                                          : std::nullopt;
  }

  std::optional<XMFLOAT2> EarthToShow(const BattleSnapshot& _state, bool _hasSeenMap) noexcept
  {
    constexpr float FAR_UNITS = 6000.0F;
    const bool isSearching = StepOf(_state.story) == StoryStep::FindCourier && !_hasSeenMap && !IsOnSalvageTrip(_state);
    if (!isSearching && _state.courier.state != CourierState::Leaving)
    {
      return std::nullopt;
    }
    return PlaceFromShip(_state, {DOCK_PLACE.x + EARTH_DIRECTION.x * FAR_UNITS, DOCK_PLACE.y + EARTH_DIRECTION.y * FAR_UNITS});
  }

  bool IsLedByTheHand(const BattleSnapshot& _state) noexcept
  {
    const bool isAboutRam = HasWreckAtHome(_state.story) && (!_state.story.secondShip.hasChosen || _state.ship.IsDisguised());
    return HasSalvage(_state.scenario) && (_state.ship.isPod || StepOf(_state.story) <= StoryStep::SendCourier || isAboutRam ||
                                           _state.courier.state == CourierState::Leaving);
  }

  EveningText EveningOutside(const BattleSnapshot& _state, const EveningFight& _fight)
  {
    if (_state.ship.isPod)
    {
      return SaidByInes(PlaceOfLost(_state).has_value() || !_state.piles.empty() ? TextId::EveningPodLeftThings : TextId::EveningPod,
                        TextId::EveningPodSteer);
    }
    if (_state.courier.state == CourierState::Leaving)
    {
      return FightOnTrailOf(_state, _fight, SaidByInes(TextId::CourierOnItsWay, TextId::CourierFindForty));
    }
    switch (StepOf(_state.story))
    {
    case StoryStep::Arrive:
      return ArrivalOf(_state);
    case StoryStep::FindBreaker:
    {
      const float distance = DistanceTo(_state, BREAKER_PLACE);
      if (distance > NEAR_UNITS)
      {
        return SaidByInes(TextId::EveningRed, TextId::EveningFlyToWreck);
      }
      return distance < WORK_REACH_UNITS ? WorkingHere(_state, SaidByInes(TextId::EveningBreaker, TextId::EveningTakeBreaker))
                                         : SaidByInes(TextId::EveningBreaker, TextId::EveningStopBeside);
    }
    case StoryStep::BringBreaker:
      return SaidByInes(TextId::EveningHaveBreaker, AtHome(_state, TextId::EveningPutBreaker));
    case StoryStep::SeeBeds:
      return SaidByInes(TextId::EveningLampsOn, AtHome(_state, TextId::EveningGoInside));
    case StoryStep::FirstRaider:
      return FirstFightOf(_state, _fight);
    case StoryStep::ComeHome:
      return SaidByInes(TextId::EveningGone, AtHome(_state, TextId::EveningGoInside));
    case StoryStep::FindWarren:
    {
      const Contact* runner = RunnerOf(_state);
      return IsOnSalvageTrip(_state) ? TripOf(_state, _fight)
             : runner != nullptr     ? ShowUsOf(_state, _fight)
                                     : FightOnTrailOf(_state, _fight, SaidByInes(TextId::TrailWentThere, TextId::TrailFollowArrow));
    }
    case StoryStep::FindWall:
    case StoryStep::TakeKey:
      return WayInOf(_state, _fight);
    case StoryStep::BreakWall:
      return WallOf(_state, _fight);
    case StoryStep::BringKey:
    case StoryStep::ReadList:
      return WayHomeOf(_state, _fight);
    case StoryStep::FindCourier:
      return IsOnSalvageTrip(_state) ? TripOf(_state, _fight) : FightOnTrailOf(_state, _fight, SearchOf(_state, _fight));
    case StoryStep::ReadLetter:
      return IsLetterShown(_state) && !_fight.hasReadLetter ? SaidByInes(TextId::CourierLetter, TextId::CourierPutAway)
                                                            : TowingOf(_state, _fight);
    case StoryStep::BringCourier:
      return TowingOf(_state, _fight);
    case StoryStep::SendCourier:
      return SaidByInes(TextId::CourierFliesAgain, AtHome(_state, TextId::EveningGoInside));
    case StoryStep::FindForty:
      return RepairOf(_state, _fight);
    default:
      return IsOnSalvageTrip(_state) ? TripOf(_state, _fight) : ShowUsOf(_state, _fight);
    }
  }

  EveningText EveningVictory()
  {
    EveningText text = SaidByInes(TextId::EveningWon, TextId::EveningGoInside);
    text.action = {};
    return text;
  }

  EveningPage FirstPageOf(const Story& _story) noexcept
  {
    return StepOf(_story) == StoryStep::SeeBeds ? EveningPage::Silence : EveningPage::Look;
  }

  ScreenArea AreaToRead(const Story& _story) noexcept
  {
    // In the pictures that whole_screens in Tools/BakeRooms.py makes.
    switch (StepOf(_story))
    {
    case StoryStep::SeeBeds:
      return {{8, 132}, {62, 108}};
    case StoryStep::ReadList:
      return {{145, 133}, {72, 111}};
    case StoryStep::SendCourier:
      return {{222, 130}, {196, 112}};
    case StoryStep::BreakWall: // The wreck of the Ram.
    case StoryStep::FindForty:
      return {{202, 110}, {236, 152}};
    default:
      return {{258, 234}, {94, 22}};
    }
  }

  std::optional<EveningText> EveningInside(const Story& _story, EveningPage _page)
  {
    const bool isAtBeds = StepOf(_story) == StoryStep::SeeBeds;
    if (StepOf(_story) == StoryStep::SendCourier)
    {
      return SaidByInes(TextId::CourierFliesAgain, TextId::CourierSendOff);
    }
    if (StepOf(_story) == StoryStep::BreakWall)
    {
      return SaidByInes(TextId::RepairForWall, TextId::RepairClickShip);
    }
    if (StepOf(_story) == StoryStep::FindForty)
    {
      return SaidByInes(TextId::RepairDontBeAngry, TextId::RepairClickShip);
    }
    if (StepOf(_story) == StoryStep::ReadList)
    {
      switch (_page)
      {
      case EveningPage::Look:
        return SaidByInes(TextId::TrailStores, TextId::TrailReadList);
      case EveningPage::Talk:
        return SaidByInes(TextId::TrailCourier, TextId::TrailNext);
      default:
        return std::nullopt;
      }
    }
    switch (_page)
    {
    case EveningPage::Look:
      return isAtBeds ? SaidByInes(TextId::EveningHello, TextId::EveningReadList) : SaidByInes(TextId::EveningDesk, TextId::EveningReadLog);
    case EveningPage::Talk:
      return isAtBeds ? SaidByInes(TextId::EveningBeds, TextId::EveningLookOutside)
                      : SaidByInes(TextId::EveningTaken, TextId::EveningFlyOut);
    default:
      return std::nullopt;
    }
  }

  void AddPaper(GameCanvas& _canvas, const Story& _story, bool _isTalkedAbout)
  {
    const bool isListOfShips = StepOf(_story) == StoryStep::ReadList;
    // Lower down stands the box of whoever talks about it.
    const bool isLetter = StepOf(_story) == StoryStep::ReadLetter;
    const ScreenArea paper{{(SCREEN_WIDTH - 340) / 2, isListOfShips || isLetter ? 46 : 62}, {340, 236}};
    constexpr Tint PAPER_COLOR{232, 224, 196, 255};
    constexpr Tint RULE_COLOR{206, 196, 166, 255};
    constexpr Tint INK_COLOR{34, 36, 64, 255};
    constexpr Tint BEHIND{0, 0, 0, 150};
    constexpr std::int32_t INSET = 26;
    constexpr std::int32_t LINE_HEIGHT = 18;
    _canvas.AddBar({0, 0}, SCREEN_WIDTH, SCREEN_HEIGHT, isLetter ? Tint{4, 5, 14, 236} : BEHIND);
    _canvas.AddBar({paper.topLeft.x + 4, paper.topLeft.y + 4}, paper.size.x, paper.size.y, BEHIND);
    AddPanel(_canvas, paper, {.fill = PAPER_COLOR, .frame = RULE_COLOR});
    for (std::int32_t y = paper.topLeft.y + INSET + 12; y < paper.Bottom() - 8; y += LINE_HEIGHT)
    {
      _canvas.AddBar({paper.topLeft.x + INSET - 8, y}, paper.size.x - 2 * (INSET - 8), 1, RULE_COLOR);
    }
    const XMINT2 first{paper.topLeft.x + INSET, paper.topLeft.y + INSET};
    if (StepOf(_story) == StoryStep::SeeBeds)
    {
      constexpr std::int32_t COLUMN_WIDTH = 74;
      constexpr std::int32_t ROWS = 10;
      _canvas.AddInk(_canvas.Large(), TextOf(TextId::EveningListTitle), {first.x, first.y - 14}, INK_COLOR);
      std::int32_t index = 0;
      for (const auto name : std::views::split(TextOf(TextId::EveningListNames), '/'))
      {
        _canvas.AddInk(_canvas.Large(), std::string_view(name),
                       {first.x + index / ROWS * COLUMN_WIDTH, first.y + 1 + index % ROWS * LINE_HEIGHT}, INK_COLOR);
        ++index;
      }
      _canvas.AddInk(_canvas.Large(), TextOf(TextId::EveningListNote), {first.x, first.y + 1 + ROWS * LINE_HEIGHT}, INK_COLOR);
    }
    else if (isListOfShips)
    {
      constexpr std::array<std::int32_t, 3> COLUMNS{0, 104, 196};
      constexpr std::int32_t ROW_LINES = 2; // Every second line of the paper.
      constexpr Tint RED{170, 30, 40, 255};
      _canvas.AddInk(_canvas.Large(), TextOf(TextId::TrailShips), {first.x, first.y - 14}, INK_COLOR);
      std::int32_t y = first.y + 1 + LINE_HEIGHT;
      for (const auto row : std::views::split(TextOf(TextId::TrailShipList), '/'))
      {
        std::size_t column = 0;
        bool hasComeBack = true;
        for (const auto cell : std::views::split(std::string_view(row), ','))
        {
          const std::string_view text(cell);
          _canvas.AddInk(_canvas.Large(), text, {first.x + COLUMNS[std::min(column, COLUMNS.size() - 1)], y}, INK_COLOR);
          hasComeBack = !text.empty();
          ++column;
        }
        if (!hasComeBack)
        {
          // Somebody put a red pencil around it.
          const ScreenArea box{{first.x - 8, y - 7}, {paper.size.x - 2 * (INSET - 8), 23}};
          _canvas.AddBar(box.topLeft, box.size.x, 1, RED);
          _canvas.AddBar({box.topLeft.x, box.Bottom()}, box.size.x, 1, RED);
          _canvas.AddBar(box.topLeft, 1, box.size.y, RED);
          _canvas.AddBar({box.topLeft.x + box.size.x - 1, box.topLeft.y}, 1, box.size.y + 1, RED);
        }
        y += ROW_LINES * LINE_HEIGHT;
      }
    }
    else
    {
      XMINT2 place{first.x, first.y + 1};
      for (const auto line : std::views::split(TextOf(isLetter ? TextId::CourierPage : TextId::EveningHalden), '/'))
      {
        _canvas.AddInk(_canvas.Large(), std::string_view(line), place, INK_COLOR);
        place.y += LINE_HEIGHT;
      }
      if (isLetter)
      {
        const std::string_view name = TextOf(TextId::CourierSigned);
        _canvas.AddInk(_canvas.Large(), name, {paper.topLeft.x + paper.size.x - INSET - TextWidth(_canvas.Large(), name), place.y},
                       INK_COLOR);
      }
    }
    if (!_isTalkedAbout)
    {
      _canvas.AddTextCentered(_canvas.Large(), TextOf(TextId::EveningPutBack), paper.Bottom() + 12, QUEST_COLOR);
    }
  }

  std::optional<EveningGoal> EveningGoalOf(const BattleSnapshot& _state, bool _fetchesHeatStore)
  {
    if (_state.ship.isPod)
    {
      return std::nullopt; // It finds the way by itself.
    }
    const EveningGoal warren{.place = PlaceFromShip(_state, WARREN_PLACE), .name = TextOf(TextId::PlaceRaiders)};
    const EveningGoal outpost{.place = PlaceFromShip(_state, DOCK_PLACE), .name = TextOf(TextId::PlaceOutpost), .isHome = true};
    const auto toShipAtHome = [&]
    {
      // What is still to be found has arrows of its own.
      const SecondShip& ram = _state.story.secondShip;
      const bool isNoneLeft = RepairGoalsOf(_state).empty() && std::ranges::none_of(_state.contacts, IsAround);
      const bool goesHome = !ram.IsInWork() || IsRepairAboard(_state) || _state.ship.holdCount > 0 || isNoneLeft;
      return goesHome && PileToTake(_state) == nullptr ? std::optional{outpost} : std::nullopt;
    };
    switch (StepOf(_state.story))
    {
    case StoryStep::FindBreaker:
    {
      const bool isNear = DistanceTo(_state, BREAKER_PLACE) < NEAR_UNITS;
      return EveningGoal{.place = PlaceFromShip(_state, BREAKER_PLACE), .name = TextOf(isNear ? TextId::PlaceBreaker : TextId::PlaceWreck)};
    }
    case StoryStep::FirstRaider:
      return std::nullopt;
    case StoryStep::BreakWall:
      if (_state.ship.kind == OwnShip::Wren)
      {
        return toShipAtHome();
      }
      [[fallthrough]];
    case StoryStep::FindWall:
    case StoryStep::TakeKey:
      if (PartOfWarren(_state) != WarrenPart::Outside)
      {
        return EveningGoal{.place = PlaceFromShip(_state, KEY_PLACE), .name = TextOf(TextId::PlaceKey)};
      }
      return IsBeforeWarren(_state) ? std::nullopt : std::optional{warren}; // Before it, both ways in have a mark.
    case StoryStep::ReadLetter:
    case StoryStep::BringCourier:
      if (_fetchesHeatStore)
      {
        return outpost;
      }
      if (_state.courier.state == CourierState::Adrift && DistanceToCourier(_state) > WORK_REACH_UNITS)
      {
        return EveningGoal{.place = PlaceFromShip(_state, _state.courier.position), .name = TextOf(TextId::CourierName)};
      }
      return _state.courier.state == CourierState::Towed ? std::optional{outpost} : std::nullopt;
    case StoryStep::FindForty:
      // Nothing to do while the courier leaves, and nobody to find when everything is repaired.
      return _state.courier.state == CourierState::Leaving || !IsLedByTheHand(_state) || _state.ship.IsDisguised() ? std::nullopt
                                                                                                                   : toShipAtHome();
    case StoryStep::Open:
    case StoryStep::FindWarren:
    case StoryStep::FindCourier:
      if (StepOf(_state.story) == StoryStep::FindCourier && !IsOnSalvageTrip(_state))
      {
        // Among the wrecks each has its own mark, and no arrow says which one it is.
        return IsAtWrecks(_state)
                 ? std::nullopt
                 : std::optional{EveningGoal{.place = PlaceFromShip(_state, WRECKS_PLACE), .name = TextOf(TextId::CourierName)}};
      }
      if (const Contact* runner = RunnerOf(_state); runner != nullptr && !IsOnSalvageTrip(_state))
      {
        return runner->state == ContactState::LastKnown ? std::optional{warren} : std::nullopt; // It has its own arrow.
      }
      if (!IsOnSalvageTrip(_state))
      {
        if (StepOf(_state.story) == StoryStep::FindWarren)
        {
          return warren;
        }
        if (std::ranges::any_of(_state.contacts, IsAround) || IsPatrolGone(_state))
        {
          return std::nullopt;
        }
        return EveningGoal{.place = PlaceFromShip(_state, PATROL_PLACE), .name = TextOf(TextId::PlaceRaiders)};
      }
      if (_state.ship.holdCount > 0)
      {
        return outpost;
      }
      if (const std::optional<XMFLOAT2> lost = PlaceOfLost(_state); lost.has_value())
      {
        return EveningGoal{.place = PlaceFromShip(_state, *lost), .name = TextOf(TextId::PlaceLeftBehind)};
      }
      if (const std::optional<FindKind> close = FindToExplain(_state); close.has_value())
      {
        // Which one of the six it is about.
        return EveningGoal{.place = PlaceFromShip(_state, _state.finds[static_cast<std::size_t>(*close)].position),
                           .name = TextOf(*close).name};
      }
      return EveningGoal{.place = PlaceFromShip(_state, WRECK_PLACE), .name = TextOf(TextId::PlaceWreck)};
    default:
      return outpost;
    }
  }

  std::vector<WayToChoose> WaysToChoose(const BattleSnapshot& _state)
  {
    const StoryStep step = StepOf(_state.story);
    const bool isAfterKey =
      step == StoryStep::FindWall || step == StoryStep::TakeKey || (step == StoryStep::BreakWall && _state.ship.kind != OwnShip::Wren);
    const bool wantsIn = isAfterKey || (HasWreckAtHome(_state.story) && NeedsPart(_state, PartKind::Lens) && !IsWarrenUnguarded(_state) &&
                                        PileToTake(_state) == nullptr);
    if (!HasSalvage(_state.scenario) || _state.ship.isPod || !wantsIn || !IsBeforeWarren(_state))
    {
      return {};
    }
    const auto startOf = [&](WarrenWay _way) { return PlaceFromShip(_state, WARREN_WAYS[static_cast<std::size_t>(_way)].front()); };
    return {{.place = startOf(WarrenWay::Left), .name = TextOf(TextId::TrailLeft), .what = TextOf(TextId::TrailLeftIs)},
            {.place = startOf(WarrenWay::Right), .name = TextOf(TextId::TrailRight), .what = TextOf(TextId::TrailRightIs)}};
  }

  void AddEveningBox(GameCanvas& _canvas, const EveningText& _text)
  {
    constexpr std::int32_t PORTRAIT_PIXELS = 48;
    constexpr std::int32_t MARGIN = 8;
    constexpr std::int32_t LINE_HEIGHT = 12;
    constexpr Tint FILL{10, 13, 26, 255};
    const XMINT2& corner = EVENING_BOX.topLeft;
    AddPanel(_canvas, EVENING_BOX, {.fill = FILL, .frame = _text.action.empty() ? FRAME_COLOR : QUEST_COLOR});
    std::int32_t left = corner.x + MARGIN;
    if (_text.face.has_value())
    {
      _canvas.AddPart(TextureId::CrewPortraits, 0,
                      {static_cast<std::int32_t>(*_text.face) * PORTRAIT_PIXELS, 0, PORTRAIT_PIXELS, PORTRAIT_PIXELS},
                      {corner.x + 5, corner.y + 5});
      left = corner.x + EVENING_BOX.size.x - MARGIN - EVENING_TEXT_WIDTH;
    }
    _canvas.AddText(_canvas.Small(), _text.speaker, {left, corner.y + 5}, QUIET_TEXT_COLOR);
    AddWrappedText(_canvas, _canvas.Large(), _text.line,
                   {.topLeft = {left, corner.y + 15}, .widthPixels = EVENING_TEXT_WIDTH, .lineHeightPixels = LINE_HEIGHT}, TEXT_COLOR);
    _canvas.AddText(_canvas.Large(), _text.action, {left, corner.y + 43}, QUEST_COLOR);
  }

} // namespace Game
