#include "pch.h"

#include "SalvageTexts.h"

#include <format>

namespace Game
{

using DirectX::XMFLOAT2;
using DirectX::XMLoadFloat2;
using DirectX::XMVector2Length;
using DirectX::XMVectorGetX;
using DirectX::XMVectorSubtract;

namespace
{

float DistanceBetween(const XMFLOAT2& _a, const XMFLOAT2& _b) noexcept
{
  return XMVectorGetX(XMVector2Length(XMVectorSubtract(XMLoadFloat2(&_a), XMLoadFloat2(&_b))));
}

bool HasFitted(const BattleSnapshot& _state) noexcept
{
  return _state.ship.hasScanner || _state.ship.hasRadiator;
}

} // namespace

const FindText& TextOf(FindKind _kind) noexcept
{
  static constexpr std::array<FindText, FIND_COUNT> TEXTS{{
    {"FOCUSED SCANNER", "FINDS COLD SHIPS FAR AHEAD OF THE NOSE, EVEN BEHIND ROCKS",
     "TAKES THE NOSE: THE CANNON MOVES ASIDE AND FIRES SLOWER"},
    {"HEAT RADIATOR", "THE GUNS COOL MUCH FASTER, ALSO WHILE THEY FIRE", "GLOWS ON YOUR BACK: RAIDERS SEE YOU FROM FURTHER AWAY"},
  }};
  return TEXTS[static_cast<std::size_t>(_kind)];
}

std::string QuestText(const BattleSnapshot& _state)
{
  if (_state.scenario == Scenario::FightOnly || HasFitted(_state))
  {
    const auto destroyedCount = std::ranges::count(_state.contacts, ContactState::Destroyed, &Contact::state);
    return std::format("DESTROY THE RAIDERS  {}/{}", destroyedCount, RAIDER_COUNT);
  }
  if (_state.ship.isLoaded)
  {
    return "BRING IT HOME";
  }
  const bool isFound = std::ranges::any_of(_state.finds, [](const Find& _find) { return _find.state != FindState::Unknown; });
  return isFound ? "TAKE ONE OF THE FINDS" : "FIND THE SOURCE OF THE SIGNAL";
}

std::string_view WorkPrompt(const BattleSnapshot& _state) noexcept
{
  if (_state.scenario == Scenario::FightOnly || _state.outcome != Outcome::Fighting)
  {
    return {};
  }
  const bool isNearDock = DistanceBetween(_state.ship.flight.position, DOCK_PLACE) < DOCK_RADIUS_UNITS;
  if (_state.ship.isLoaded && isNearDock)
  {
    return "HOLD F: FIT IT";
  }
  if (FindInReach(_state.ship.flight, _state.finds) < FIND_COUNT)
  {
    return _state.ship.isLoaded ? "HOLD F: SWAP" : "HOLD F: TAKE IT";
  }
  return {};
}

std::optional<FindKind> FindToExplain(const BattleSnapshot& _state) noexcept
{
  constexpr float CLOSE_UNITS = 75.0F;
  std::optional<FindKind> best;
  float bestDistance = CLOSE_UNITS;
  for (std::size_t i = 0; i < FIND_COUNT; ++i)
  {
    const float distance = DistanceBetween(_state.finds[i].position, _state.ship.flight.position);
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
  if (_state.scenario == Scenario::FightOnly)
  {
    return {};
  }
  const float toDock = DistanceBetween(_state.ship.flight.position, DOCK_PLACE);
  if (_state.ship.isLoaded)
  {
    if (toDock < NEAR_HOME_UNITS)
    {
      return "INES: INTO THE LIGHTS AND STOP. I WILL FIT IT";
    }
    return _state.contacts[0].state == ContactState::Destroyed ? "INES: SHE FLIES LIKE A BRICK WITH THAT ON BOARD"
                                                               : "SURI: SOMETHING HEARD US. IT IS COMING. Q DROPS THE LOAD";
  }
  if (HasFitted(_state))
  {
    // Said once, at the dock. After that the rocks have to speak for themselves.
    return toDock < DOCK_RADIUS_UNITS ? "SURI: TWO MORE, COLD, BETWEEN THE ROCKS" : std::string_view{};
  }
  const bool areBothThere = std::ranges::all_of(_state.finds, [](const Find& _find) { return _find.state == FindState::Floating; });
  if (areBothThere && DistanceBetween(_state.ship.flight.position, WRECK_PLACE) < NEAR_HOME_UNITS)
  {
    return "INES: ONE OF OURS. TWO THINGS STILL WORK, WE CAN CARRY ONE";
  }
  return _state.elapsedSeconds < START_SECONDS ? "SURI: A SIGNAL. METALLIC, COLD, STILL" : std::string_view{};
}

} // namespace Game
