#include "pch.h"

#include "SalvageTexts.h"

#include <format>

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
    static constexpr std::array<FindText, FIND_COUNT> TEXTS{{
      {"Focused scanner", "Finds cold ships far ahead of the nose, even behind rocks",
       "Takes the nose: the cannon moves aside and loads a quarter slower", "Seeing whom to avoid", "A long fight",
       "It sees them first. It will not beat them for you."},
      {"Prow plate", "Hits from the front do less damage", "The ship turns a quarter slower", "Facing whoever attacks you",
       "Whoever is attacked from all sides", "Keep your nose to them and it earns its weight."},
      {"Short cannon", "The cannon does 40% more damage", "The cannon reaches only half as far", "Fighting close to them",
       "Whoever keeps a distance", "Get close. Closer than you like."},
      {"Heat radiator", "Everything cools much faster, and the cannon loads faster",
       "Glows on your back: Raiders see you from further away", "Firing all the time", "Hiding, and a big Vent",
       "Runs like a dream. Shines like a lamp."},
      {"Deep shield", "The shield holds 40 more", "It no longer fills by itself. Only Vent (4) fills it", "Whoever vents on time",
       "Whoever only lets the cannon fire", "Your choice. But do press 4, Commander."},
      {"Afterburner", "The ship is a quarter faster", "Flying forward makes heat", "The long way home", "A ship that is already hot",
       "Fast. Mind the heat, it cooks the guns too."},
    }};
    return TEXTS[static_cast<std::size_t>(_kind)];
  }

  std::string_view NameOf(FitPlace _place) noexcept
  {
    constexpr std::array<std::string_view, FIT_PLACE_COUNT> NAMES{"nose", "spine", "stern"};
    return NAMES[static_cast<std::size_t>(_place)];
  }

  std::string QuestText(const BattleSnapshot& _state)
  {
    const auto outsideCount = std::ranges::count_if(_state.finds, IsOutside);
    if (HasSalvage(_state.scenario) && _state.ship.holdCount > 0)
    {
      const bool hasRoom = _state.ship.holdCount < HOLD_SIZE && outsideCount > 0;
      return hasRoom ? "Take another, or bring them home" : "Bring them home";
    }
    if (!HasSalvage(_state.scenario) || outsideCount == 0)
    {
      const auto destroyedCount = std::ranges::count(_state.contacts, ContactState::Destroyed, &Contact::state);
      return std::format("Destroy the Raiders  {}/{}", destroyedCount, RAIDER_COUNT);
    }
    std::size_t lostCount = 0; // Floats somewhere else: where a ship was lost, or where it was dropped.
    for (std::size_t i = 0; i < FIND_COUNT; ++i)
    {
      const Find& find = _state.finds[i];
      lostCount += find.state == FindState::Floating && DistanceBetween(find.position, FIND_PLACES[i]) > 1.0F ? 1 : 0;
    }
    if (lostCount > 0)
    {
      return std::format("Fetch what you left behind  {}", lostCount);
    }
    const bool isWreckKnown = std::ranges::any_of(_state.finds, [](const Find& _find) { return _find.state != FindState::Unknown; });
    return isWreckKnown ? std::format("Search the wreck  {} left", outsideCount) : "Find the source of the signal";
  }

  std::string_view WorkPrompt(const BattleSnapshot& _state) noexcept
  {
    if (!HasSalvage(_state.scenario) || !IsPlaying(_state) || !IsInRegion(_state))
    {
      return {};
    }
    if (DistanceBetween(_state.ship.flight.position, DOCK_PLACE) < DOCK_RADIUS_UNITS)
    {
      return _state.ship.holdCount > 0 && _state.story.power != Power::Dark ? "Hold F: unload"
                                                                            : std::string_view{}; // Going inside belongs to the station.
    }
    if (const std::size_t inReach = FindInReach(_state.ship.flight, _state.finds); inReach < FIND_COUNT)
    {
      if (_state.story.power != Power::Full && IsInWreck(_state.finds[inReach], inReach))
      {
        return "This can wait. The station needs its light first";
      }
      return _state.ship.holdCount < HOLD_SIZE ? "Hold F: take it" : "The hold is full. G drops the last one";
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
        return "Ines: Into the lights and stop. I will unload it";
      }
      if (holdCount == HOLD_SIZE)
      {
        return "Ines: Full, and no shield left. Straight home, Commander";
      }
      const auto destroyedCount = std::ranges::count(_state.contacts, ContactState::Destroyed, &Contact::state);
      if (destroyedCount >= std::min<std::ptrdiff_t>(holdCount, RAIDER_COUNT) || !isAtWreck)
      {
        return isAtWreck ? "Ines: Quiet again. Another one, or home?" : std::string_view{};
      }
      constexpr std::array<std::string_view, HOLD_SIZE> WARNINGS{"", "Suri: Something heard us, and it is coming here",
                                                                 "Suri: Another one, and stronger. The hold eats our shield",
                                                                 "Suri: This one is far above us. Drop it all with G and fight, or go"};
      return WARNINGS[holdCount];
    }
    const bool isUntouched = std::ranges::all_of(_state.finds, [](const Find& _find) { return _find.state == FindState::Floating; });
    if (isAtWreck && step == StoryStep::BringBreaker)
    {
      return "Ines: More here that still works. But light first, Commander";
    }
    if (isUntouched && isAtWreck && (step == StoryStep::LookAround || step == StoryStep::FirstRaider))
    {
      return "Renn: Touch one of those, and a Raider comes to look";
    }
    if (isUntouched && isAtWreck)
    {
      return "Ines: One of ours. Six things still work, and we can carry four";
    }
    return _state.elapsedSeconds < START_SECONDS && std::ranges::any_of(_state.finds, IsOutside) ? "Suri: A signal. Metallic, cold, still"
                                                                                                 : std::string_view{};
  }

} // namespace Game
