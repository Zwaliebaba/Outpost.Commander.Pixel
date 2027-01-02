#include "pch.h"

#include "BattleClient.h"

#include "Prediction.h"
#include "Solids.h"

using namespace DirectX;

namespace Game
{

  BattleClient::BattleClient(const Progress& _progress, const Belongings& _belongings, const Story& _story)
    : m_rocks(BuildRockField()),
      m_solids(BuildSolids(m_rocks)),
      m_solidsWithWall(BuildSolidsWithWall(m_rocks)),
      m_progress(_progress),
      m_belongings(_belongings),
      m_story(_story)
  {
  }

  void BattleClient::Step(const BattleCommand& _command, Neuron::Link& _link)
  {
    constexpr std::size_t MAX_UNHEARD = std::size_t{2} * TICKS_PER_SECOND; // The server is gone, or as good as gone.
    if (!std::exchange(m_hasSaidHello, true))
    {
      _link.SendSurely(WriteHello({.isSameVersion = true,
                                   .key = m_key,
                                   .startsOver = m_startsOver,
                                   .progress = m_progress,
                                   .belongings = m_belongings,
                                   .story = m_story}));
    }
    if (!HasPicture())
    {
      return; // Nobody plays yet. What was sent now would only stand in the way later.
    }
    ++m_silentTicks;
    ++m_lastNumber;
    if (HasDeed(_command))
    {
      _link.SendSurely(WriteDeed({.command = m_lastNumber, .changedFind = _command.changedFind, .story = _command.story}));
    }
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

  void BattleClient::ListenSurely(Neuron::Link& _link)
  {
    std::vector<std::byte> message;
    AnswerPacket answer;
    RecordPacket record;
    AccountReply reply;
    while (_link.ReceiveSure(message))
    {
      if (ReadAnswer(message, answer))
      {
        // Between other rocks nothing would be where it is drawn.
        const bool hasOtherRocks = answer.answer == Answer::Welcome && !AreSame(answer.rocks, MarkOf(m_solids));
        m_answer = hasOtherRocks ? Answer::OtherVersion : answer.answer;
      }
      else if (ReadRecord(message, record))
      {
        if (!m_records.empty() && m_records.back().number == record.number)
        {
          m_records.pop_back(); // Only the practice is newer.
        }
        m_records.push_back(record);
      }
      else if (ReadAccountReply(message, reply))
      {
        m_accountReplies.push_back(std::move(reply));
        reply = {};
      }
    }
  }

  const RecordPacket* BattleClient::RecordFor(const SnapshotPacket& _packet) const noexcept
  {
    const auto found = std::ranges::find(m_records, _packet.recordNumber, &RecordPacket::number);
    return found == m_records.end() ? nullptr : &*found;
  }

  void BattleClient::Listen(Neuron::Link& _link)
  {
    constexpr std::size_t MAX_UNMATCHED = 64; // More than a second. The newest ones are those that matter.
    ListenSurely(_link);
    std::vector<std::byte> message;
    SnapshotPacket packet;
    while (_link.Receive(message))
    {
      if (ReadSnapshot(message, packet) && packet.tick > m_tick && packet.lastCommand <= m_lastNumber)
      {
        m_unmatched.push_back(std::move(packet));
        packet = {};
      }
    }
    if (m_answer != Answer::Welcome)
    {
      m_unmatched.clear();
      return;
    }
    // A picture and its record travel apart. A picture without its record would show a find in two places, or in none.
    std::ranges::sort(m_unmatched, {}, &SnapshotPacket::tick);
    for (SnapshotPacket& waiting : m_unmatched)
    {
      const RecordPacket* record = RecordFor(waiting);
      if (waiting.tick > m_tick && record != nullptr)
      {
        Show(waiting, *record);
      }
    }
    std::erase_if(m_unmatched, [this](const SnapshotPacket& _waiting) { return _waiting.tick <= m_tick; });
    if (m_unmatched.size() > MAX_UNMATCHED)
    {
      m_unmatched.erase(m_unmatched.begin(), m_unmatched.end() - static_cast<std::ptrdiff_t>(MAX_UNMATCHED));
    }
  }

  void BattleClient::Show(SnapshotPacket& _packet, const RecordPacket& _record)
  {
    m_silentTicks = 0;
    PutInto(_packet.snapshot, _record);
    std::erase_if(m_records, [number = _record.number](const RecordPacket& _older) { return _older.number < number; });
    const BattleSnapshot predicted = Predict();
    const BattleSnapshot old = std::exchange(m_latest, std::move(_packet.snapshot));
    const bool isFirst = std::exchange(m_tick, _packet.tick) == 0;
    const std::size_t unheardCount = std::min<std::size_t>(m_lastNumber - _packet.lastCommand, m_unheard.size());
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
      const std::vector<Rock>& inStory = IsStoppedByWall(state.story, state.ship) ? m_solidsWithWall : m_solids;
      PlayOn(state, m_unheard, m_rocks, HasSalvage(state.scenario) ? inStory : m_rocks);
    }
    return state;
  }

  BattleSnapshot BattleClient::Picture(float _frameSeconds)
  {
    constexpr float FADE_PER_SECOND = 12.0F;
    const float kept = std::exp(-FADE_PER_SECOND * _frameSeconds);
    BattleSnapshot state = Predict();
    if (!HasPicture())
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
