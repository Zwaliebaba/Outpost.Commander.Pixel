#include "pch.h"

#include "BattleClient.h"

#include "BattleWire.h"
#include "Prediction.h"

namespace Game
{

using DirectX::XMFLOAT2;
using DirectX::XMLoadFloat2;
using DirectX::XMStoreFloat2;
using DirectX::XMVECTOR;
using DirectX::XMVector2Length;
using DirectX::XMVectorAdd;
using DirectX::XMVectorGetX;
using DirectX::XMVectorScale;
using DirectX::XMVectorSubtract;
using DirectX::XMVectorZero;

BattleClient::BattleClient(const Progress& _progress, const Belongings& _belongings, const Story& _story)
  : m_rocks(BuildRockField()),
    m_progress(_progress),
    m_belongings(_belongings),
    m_story(_story)
{
}

void BattleClient::Step(const BattleCommand& _command, Neuron::Link& _link)
{
  constexpr std::size_t MAX_UNHEARD = std::size_t{2} * TICKS_PER_SECOND; // The server is gone, or as good as gone.
  if (!HasPicture())
  {
    return; // Nobody listens yet. What was sent now would only stand in the way later.
  }
  if (!m_isIntroduced)
  {
    // Again and again, because it can get lost. Whoever plays first is taken for a beginner, so the keys wait.
    constexpr std::uint32_t REPEAT_TICKS = TICKS_PER_SECOND / 10;
    if (m_untilIntroductionTicks == 0)
    {
      _link.Send(WriteIntroduction(m_progress, m_belongings, m_story));
      m_untilIntroductionTicks = REPEAT_TICKS;
    }
    --m_untilIntroductionTicks;
    return;
  }
  ++m_lastNumber;
  m_unheard.push_back(_command);
  if (m_unheard.size() > MAX_UNHEARD)
  {
    m_unheard.erase(m_unheard.begin());
  }
  if (m_lastNumber % TICKS_PER_COMMAND_PACKET == 0)
  {
    const std::size_t count = std::min(m_unheard.size(), MAX_COMMANDS_PER_PACKET);
    CommandPacket packet;
    packet.firstNumber = m_lastNumber - static_cast<std::uint32_t>(count) + 1;
    packet.commands.assign(m_unheard.end() - static_cast<std::ptrdiff_t>(count), m_unheard.end());
    _link.Send(WriteCommands(packet));
  }
}

void BattleClient::Listen(Neuron::Link& _link)
{
  std::vector<std::byte> message;
  SnapshotPacket packet;
  while (_link.Receive(message))
  {
    if (!ReadSnapshot(message, packet) || packet.tick <= m_tick || packet.lastCommand > m_lastNumber)
    {
      continue;
    }
    const BattleSnapshot predicted = Predict();
    const BattleSnapshot old = std::exchange(m_latest, std::move(packet.snapshot));
    const bool isFirst = std::exchange(m_tick, packet.tick) == 0;
    m_isIntroduced = m_isIntroduced || packet.isIntroduced;
    const std::size_t unheardCount = std::min<std::size_t>(m_lastNumber - packet.lastCommand, m_unheard.size());
    m_unheard.erase(m_unheard.begin(), m_unheard.end() - static_cast<std::ptrdiff_t>(unheardCount));

    // The server knows better. What is drawn slides to the right place instead of jumping there, unless it is something new.
    constexpr float JUMP_UNITS = 60.0F;
    const BattleSnapshot corrected = Predict();
    const std::array<XMFLOAT2, MOVER_COUNT> before = PlacesOf(predicted, corrected.ship.sector);
    const std::array<XMFLOAT2, MOVER_COUNT> after = PlacesOf(corrected, corrected.ship.sector);
    for (std::size_t i = 0; i < MOVER_COUNT; ++i)
    {
      const XMVECTOR error = XMVectorSubtract(XMLoadFloat2(&before[i]), XMLoadFloat2(&after[i]));
      const XMVECTOR offset = XMVectorAdd(XMLoadFloat2(&m_offsets[i]), error);
      const bool isNew = isFirst || (i > 0 && old.contacts[i - 1].state != m_latest.contacts[i - 1].state);
      const bool isFar = XMVectorGetX(XMVector2Length(offset)) > JUMP_UNITS;
      XMStoreFloat2(&m_offsets[i], isNew || isFar ? XMVectorZero() : offset);
    }
  }
}

std::array<XMFLOAT2, BattleClient::MOVER_COUNT> BattleClient::PlacesOf(const BattleSnapshot& _state, const Sector& _viewer) noexcept
{
  std::array<XMFLOAT2, MOVER_COUNT> places{_state.ship.flight.position};
  std::ranges::transform(_state.contacts, places.begin() + 1, &Contact::position);
  for (XMFLOAT2& place : places)
  {
    place = PlaceSeenFrom(_viewer, _state.ship.sector, place);
  }
  return places;
}

BattleSnapshot BattleClient::Predict() const
{
  BattleSnapshot state = m_latest;
  if (m_isPredicting)
  {
    PlayOn(state, m_unheard, m_rocks);
  }
  return state;
}

BattleSnapshot BattleClient::Picture(float _frameSeconds)
{
  constexpr float FADE_PER_SECOND = 12.0F;
  const float kept = std::exp(-FADE_PER_SECOND * _frameSeconds);
  BattleSnapshot state = Predict();
  if (!m_isIntroduced)
  {
    state.ship.progress = m_progress;
    state.ship.fitted = m_belongings.fitted;
    state.story = m_story;
    state.ship.hull = state.ship.FullHull();
    state.ship.shield = state.ship.FullShield();
  }
  for (std::size_t i = 0; i < MOVER_COUNT; ++i)
  {
    const XMVECTOR offset = XMVectorScale(XMLoadFloat2(&m_offsets[i]), kept);
    XMStoreFloat2(&m_offsets[i], offset);
    XMFLOAT2& place = i == 0 ? state.ship.flight.position : state.contacts[i - 1].position;
    XMStoreFloat2(&place, XMVectorAdd(XMLoadFloat2(&place), offset));
  }
  return state;
}

float BattleClient::AnswerSeconds() const noexcept
{
  return static_cast<float>(m_unheard.size()) * TICK_SECONDS;
}

void BattleClient::SetPrediction(bool _isOn) noexcept
{
  m_isPredicting = _isOn;
  m_offsets = {};
}

} // namespace Game
