#include "pch.h"

#include "ConnectionView.h"

#include "BattleWire.h"
#include "Controls.h"
#include "GameTextures.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <string_view>

using namespace Neuron;
using namespace DirectX;

namespace Game
{

  namespace
  {

    constexpr Tint DARKENED{6, 8, 18, 190}; // Over the game that nobody plays any more.
    constexpr Tint SPACE_COLOR{6, 8, 18, 255};
    constexpr Tint PLANET_TINT{150, 150, 165, 255};
    constexpr Tint NO_SIGNAL_COLOR{60, 66, 90, 255};
    constexpr Tint SIGNAL_COLOR{52, 110, 136, 255};
    constexpr Tint PANEL_FILL{10, 13, 26, 240};

    constexpr std::int32_t SIGNAL_Y = 104;
    constexpr std::int32_t COMPUTER_X = 128;
    constexpr std::int32_t SERVER_X = 500;
    constexpr std::int32_t SIGNAL_LEFT = COMPUTER_X + 44;
    constexpr std::int32_t SIGNAL_RIGHT = SERVER_X - 30;
    constexpr std::int32_t DOT_STEP = 6;

    constexpr std::int32_t PANEL_WIDTH = 468;
    constexpr std::int32_t PANEL_LEFT = CENTER_X - PANEL_WIDTH / 2;
    constexpr std::int32_t PANEL_TOP = 176;
    constexpr std::int32_t INSET = 12;
    constexpr std::int32_t TEXT_WIDTH = PANEL_WIDTH - 2 * INSET;
    constexpr std::int32_t TEXT_LINE = 13;
    constexpr std::int32_t CHECK_INSET = 17;
    constexpr std::int32_t CHECK_GAP = 2; // Between two of them.
    constexpr std::int32_t HEAD_HEIGHT = 30;
    constexpr std::int32_t FOOT_HEIGHT = 34;
    constexpr std::int32_t KEY_HEIGHT = 14;

    constexpr std::uint32_t FACING_RIGHT = 14; // On the screen.

    std::int32_t HeightOf(const Alphabet& _alphabet, std::string_view _text, std::int32_t _width)
    {
      return static_cast<std::int32_t>(WrapText(_alphabet, _text, _width).size()) * TEXT_LINE;
    }

  } // namespace

  /// What the picture and the panel say about one kind of trouble.
  struct ConnectionView::Report
  {
    enum class Signal : std::uint8_t
    {
      Calling, // On its way.
      Broken,  // Nothing comes back.
      Refused, // The server is there, and says no.
      Full,
      Strange, // Somebody else is there.
      Silent,  // None is sent.
      Elsewhere
    };

    TextId title;
    TextId note;
    TextId gap; // Said where the signal stops. Not while it is on its way.
    Signal signal;
    bool hasLog = false; // The log knows more.
    bool hasChecks = false;
    TextId enter = TextId::LinkTryNow;
  };

  ConnectionView::ConnectionView(const GameTextures& _textures)
    : GameCanvas(_textures)
  {
  }

  const ConnectionView::Report& ConnectionView::ReportOf(const ConnectionState& _state) noexcept
  {
    using Signal = Report::Signal;
    static constexpr Report CONNECTING{TextId::LinkConnecting, TextId::LinkConnectingNote, TextId::LinkConnecting, Signal::Calling};
    static constexpr Report NO_ANSWER{TextId::LinkNoAnswer, TextId::LinkNoAnswerNote, TextId::LinkGapNoAnswer, Signal::Broken, true, true};
    static constexpr Report NO_ANSWER_HERE{TextId::LinkNoAnswer, TextId::LinkNoAnswerHere, TextId::LinkGapNoAnswer, Signal::Broken, true};
    static constexpr Report ENDED{TextId::LinkEnded, TextId::LinkEndedNote, TextId::LinkGapEnded, Signal::Broken, true};
    static constexpr Report LOST{TextId::LinkLost, TextId::LinkLostNote, TextId::LinkGapLost, Signal::Broken, true};
    static constexpr Report NOT_STARTED{TextId::LinkNotStarted, TextId::LinkNotStartedNote, TextId::LinkGapNotStarted, Signal::Silent,
                                        true};
    static constexpr Report NO_NAME{TextId::LinkNoName, TextId::LinkNoNameNote, TextId::LinkGapNoName, Signal::Silent, true};
    static constexpr Report FULL{TextId::LinkFull, TextId::LinkFullNote, TextId::LinkGapFull, Signal::Full};
    static constexpr Report OTHER_VERSION{TextId::LinkOtherVersion, TextId::LinkOtherVersionNote, TextId::LinkGapOtherVersion,
                                          Signal::Refused};
    static constexpr Report WRONG_SERVER{TextId::LinkWrongServer, TextId::LinkWrongServerNote, TextId::LinkGapWrongServer, Signal::Strange,
                                         true};
    static constexpr Report ELSEWHERE{
      TextId::LinkElsewhere, TextId::LinkElsewhereNote, TextId::LinkGapElsewhere, Signal::Elsewhere, false, false, TextId::LinkPlayHere};
    switch (_state.trouble)
    {
    case TextId::LinkNoAnswer:
      return _state.isHere ? NO_ANSWER_HERE : NO_ANSWER;
    case TextId::LinkEnded:
      return _state.wasPlaying ? LOST : ENDED;
    case TextId::LinkNotStarted:
      return NOT_STARTED;
    case TextId::LinkNoName:
      return NO_NAME;
    case TextId::LinkFull:
      return FULL;
    case TextId::LinkOtherVersion:
      return OTHER_VERSION;
    case TextId::LinkWrongServer:
      return WRONG_SERVER;
    case TextId::LinkElsewhere:
      return ELSEWHERE;
    default:
      return CONNECTING;
    }
  }

  std::span<const Sprite> ConnectionView::Build(const ConnectionState& _state, std::span<const Sprite> _behind, const XMINT2& _mousePixel,
                                                float _frameSeconds)
  {
    constexpr XMINT2 STARS_FROM{300, 120};
    constexpr XMINT2 PLANET_PLACE{424, 232};
    m_elapsedSeconds += _frameSeconds;
    m_keys.clear();
    Clear();
    AddBar({0, 0}, SCREEN_WIDTH, SCREEN_HEIGHT, SPACE_COLOR);
    if (_behind.empty())
    {
      m_stars.AddTo(*this, STARS_FROM, true, 0.0F);
      AddPicture(TextureId::Planet, 0, PLANET_PLACE, PLANET_TINT);
    }
    else
    {
      AddSprites(_behind);
      AddBar({0, 0}, SCREEN_WIDTH, SCREEN_HEIGHT, DARKENED);
    }
    const Report& report = ReportOf(_state);
    AddSignal(_state, report);
    AddPanelOf(_state, report, _mousePixel);
    AddArrow(_mousePixel, TEXT_COLOR);
    return Sprites();
  }

  std::span<const Sprite> ConnectionView::BuildWarning(std::span<const Sprite> _game, float _silentFraction)
  {
    constexpr ScreenArea AREA{{474, 6}, {160, 30}};
    constexpr std::int32_t BAR_WIDTH = 146;
    constexpr std::int32_t LEFT = AREA.topLeft.x + 7;
    Clear();
    AddSprites(_game);
    AddPanel(*this, AREA, {.fill = PANEL_FILL, .frame = FRAME_COLOR});
    for (std::int32_t i = 0; i < 5; ++i)
    {
      const bool isOn = i < 2;
      AddBar({LEFT + i * DOT_STEP, isOn ? 16 : 17}, isOn ? 4 : 3, isOn ? 3 : 1, isOn ? SCANNER_COLOR : NO_SIGNAL_COLOR);
    }
    AddCross({LEFT + 36, 17}, ENEMY_COLOR);
    AddText(Small(), TextOf(TextId::LinkSilent), {LEFT + 46, 14}, TEXT_COLOR);
    AddBar({LEFT, 28}, BAR_WIDTH, 2, EMPTY_BAR_COLOR);
    AddBar({LEFT, 28}, static_cast<std::int32_t>(static_cast<float>(BAR_WIDTH) * std::clamp(_silentFraction, 0.0F, 1.0F)), 2,
           SCANNER_COLOR);
    return Sprites();
  }

  std::optional<ConnectionKey> ConnectionView::KeyAt(const XMINT2& _pixel) const noexcept
  {
    const auto found = std::ranges::find_if(m_keys, [&](const KeyPlace& _key) { return _key.area.Contains(_pixel); });
    return found == m_keys.end() ? std::nullopt : std::optional(found->key);
  }

  void ConnectionView::AddSignal(const ConnectionState& _state, const Report& _report)
  {
    using Signal = Report::Signal;
    constexpr float DOTS_PER_SECOND = 9.0F;
    constexpr std::int32_t BRIGHT_EVERY = 5;
    constexpr std::int32_t STOPS_BEFORE = 44;
    constexpr std::int32_t DOT_COUNT = (SIGNAL_RIGHT - SIGNAL_LEFT) / DOT_STEP + 1;
    const auto passed = static_cast<std::int32_t>(m_hasLessMotion ? 0.0F : std::fmod(m_elapsedSeconds * DOTS_PER_SECOND, 1000.0F));
    const Signal signal = _report.signal;
    std::int32_t stop = SIGNAL_RIGHT - STOPS_BEFORE;
    if (signal == Signal::Calling)
    {
      stop = SIGNAL_LEFT + (m_hasLessMotion ? DOT_COUNT / 2 : passed % DOT_COUNT) * DOT_STEP;
    }
    else if (signal == Signal::Silent || signal == Signal::Elsewhere)
    {
      stop = SIGNAL_LEFT - 1; // Not one dot.
    }
    for (std::int32_t i = 0; i < DOT_COUNT; ++i)
    {
      const std::int32_t x = SIGNAL_LEFT + i * DOT_STEP;
      const bool isOn = x <= stop;
      // They fly to the server.
      if (isOn && (i + BRIGHT_EVERY - passed % BRIGHT_EVERY) % BRIGHT_EVERY == 2)
      {
        AddBar({x - 1, SIGNAL_Y - 1}, 4, 3, SCANNER_COLOR);
      }
      else
      {
        AddBar({x, SIGNAL_Y}, 2, 1, isOn ? SIGNAL_COLOR : NO_SIGNAL_COLOR);
      }
    }
    if (signal == Signal::Calling)
    {
      // Waves that run ahead of it.
      for (const std::uint8_t radius : {std::uint8_t{6}, std::uint8_t{14}, std::uint8_t{22}})
      {
        constexpr float HALF_ANGLE = 0.7F;
        Tint tint = SCANNER_COLOR;
        tint.alpha = static_cast<std::uint8_t>(255 - radius * 8);
        AddArc({stop, SIGNAL_Y}, {static_cast<float>(radius), static_cast<float>(radius)}, HALF_ANGLE, tint);
      }
    }
    const bool hasGap = signal == Signal::Broken || signal == Signal::Refused || signal == Signal::Full || signal == Signal::Strange;
    if (hasGap)
    {
      const Tint tint = signal == Signal::Full ? QUEST_COLOR : ENEMY_COLOR;
      const XMINT2 gap{stop + 12, SIGNAL_Y};
      AddBar({gap.x - 9, gap.y - 7}, 19, 15, SPACE_COLOR);
      if (signal == Signal::Full)
      {
        AddBar({gap.x - 3, gap.y - 6}, 2, 13, tint);
        AddBar({gap.x + 2, gap.y - 6}, 2, 13, tint);
      }
      else
      {
        AddCross(gap, tint);
      }
      AddTextAround(TextOf(_report.gap), {gap.x, SIGNAL_Y - 20}, tint);
    }
    if (signal == Signal::Silent)
    {
      AddTextAround(TextOf(_report.gap), {SERVER_X, SIGNAL_Y - 46}, ENEMY_COLOR);
      AddCross({SERVER_X + 24, SIGNAL_Y - 24}, ENEMY_COLOR);
    }
    if (signal == Signal::Full)
    {
      struct Other
      {
        XMINT2 place; // From the server.
        std::uint32_t facing;
      };
      constexpr std::array<Other, 4> OTHERS{{{{-52, -38}, 0}, {{56, -30}, 6}, {{70, 14}, 8}, {{4, -64}, 3}}};
      for (const Other& other : OTHERS)
      {
        AddObject(TextureId::Courier, other.facing, {SERVER_X + other.place.x, SIGNAL_Y + other.place.y}, Look::Friend);
      }
    }
    if (signal == Signal::Elsewhere)
    {
      constexpr std::uint32_t FACING_DOWN = 2;
      AddObject(TextureId::Wren, FACING_DOWN, {SERVER_X - 76, SIGNAL_Y - 46});
      for (std::int32_t i = 0; i < 4; ++i)
      {
        AddBar({SERVER_X - 42 + i * DOT_STEP, SIGNAL_Y - 30 + i * 4}, 2, 1, SCANNER_COLOR);
      }
      AddTextAround(TextOf(_report.gap), {SERVER_X - 150, SIGNAL_Y - 50}, QUEST_COLOR);
    }

    const XMINT2 beacon{SERVER_X, SIGNAL_Y - 6};
    const bool isThere = signal == Signal::Refused || signal == Signal::Full || signal == Signal::Elsewhere;
    BeaconFrame frame = signal == Signal::Strange ? BeaconFrame::Damaged : BeaconFrame::Offline;
    if (isThere)
    {
      constexpr Tint RING{96, 210, 236, 150};
      frame = m_hasLessMotion ? BeaconFrame::ActivePulse : ActiveBeaconFrame(m_elapsedSeconds);
      AddArc(beacon, {26.0F, 13.0F}, XM_PI, RING);
    }
    AddObject(TextureId::Beacon, static_cast<std::uint32_t>(frame), beacon);
    AddObject(TextureId::Wren, FACING_RIGHT, {COMPUTER_X, SIGNAL_Y});

    constexpr std::int32_t LABEL_TOP = SIGNAL_Y + 38;
    constexpr std::int32_t ADDRESS_TOP = LABEL_TOP + 10;
    AddTextAround(TextOf(TextId::LinkComputerLabel), {COMPUTER_X, LABEL_TOP}, QUIET_TEXT_COLOR);
    AddTextAround(TextOf(TextId::LinkServerLabel), {SERVER_X, LABEL_TOP}, QUIET_TEXT_COLOR);
    // One address has room here. The check of the address names all of them.
    const std::string_view own = _state.ownAddresses;
    AddTextAround(_state.isHere ? std::string_view(_state.address) : own.substr(0, own.find(',')), {COMPUTER_X, ADDRESS_TOP}, TEXT_COLOR);
    AddTextAround(_state.isHere ? TextOf(TextId::LinkOnThisComputer) : std::string_view(_state.address), {SERVER_X, ADDRESS_TOP},
                  TEXT_COLOR);
  }

  void ConnectionView::AddPanelOf(const ConnectionState& _state, const Report& _report, const XMINT2& _mousePixel)
  {
    const std::string& found = _state.foundAddress.empty() ? _state.address : _state.foundAddress;
    const std::string both = found == _state.address ? found : _state.address + " (" + found + ")";
    const std::string note = FillText(TextOf(_report.note), {{"address", both}});
    std::vector<std::string> checks;
    if (_report.hasChecks)
    {
      checks = {std::string(TextOf(TextId::LinkCheckRuns)),
                FillText(TextOf(TextId::LinkCheckAddress), {{"address", found}, {"own", _state.ownAddresses}}),
                FillText(TextOf(TextId::LinkCheckFirewall), {{"port", std::to_string(SERVER_PORT)}})};
    }
    std::int32_t height = HEAD_HEIGHT + HeightOf(Large(), note, TEXT_WIDTH) + FOOT_HEIGHT;
    for (const std::string& check : checks)
    {
      height += HeightOf(Large(), check, TEXT_WIDTH - CHECK_INSET) + CHECK_GAP;
    }
    constexpr std::int32_t LEFT = PANEL_LEFT + INSET;
    const bool isAsked = !_state.triesAgain; // Nothing goes on before the player does something.
    AddPanel(*this, {{PANEL_LEFT, PANEL_TOP}, {PANEL_WIDTH, height}}, {.fill = PANEL_FILL, .frame = isAsked ? QUEST_COLOR : FRAME_COLOR});
    AddText(Large(), TextOf(_report.title), {LEFT, PANEL_TOP + 10}, QUEST_COLOR);
    AddBar({LEFT, PANEL_TOP + 23}, TEXT_WIDTH, 1, FRAME_COLOR);
    std::int32_t y = AddWrappedText(*this, Large(), note,
                                    {.topLeft = {LEFT, PANEL_TOP + HEAD_HEIGHT}, .widthPixels = TEXT_WIDTH, .lineHeightPixels = TEXT_LINE},
                                    checks.empty() ? TEXT_COLOR : QUIET_TEXT_COLOR);
    for (std::size_t i = 0; i < checks.size(); ++i)
    {
      constexpr std::int32_t NUMBER_SIZE = 11;
      y += CHECK_GAP;
      AddBar({LEFT, y}, NUMBER_SIZE, NUMBER_SIZE, CHOSEN_COLOR);
      AddText(Small(), std::to_string(i + 1), {LEFT + 4, y + 3}, QUEST_COLOR);
      y = AddWrappedText(*this, Large(), checks[i],
                         {.topLeft = {LEFT + CHECK_INSET, y}, .widthPixels = TEXT_WIDTH - CHECK_INSET, .lineHeightPixels = TEXT_LINE},
                         TEXT_COLOR);
    }
    const std::int32_t keysTop = PANEL_TOP + height - KEY_HEIGHT - 8;
    AddKeys(_report, {LEFT, keysTop}, _mousePixel);
    AddTry(_state, {PANEL_LEFT + PANEL_WIDTH - INSET, keysTop + 1});
  }

  void ConnectionView::AddKeys(const Report& _report, const XMINT2& _topLeft, const XMINT2& _mousePixel)
  {
    constexpr std::int32_t PADDING = 5;
    constexpr std::int32_t BETWEEN = 6;
    std::int32_t x = _topLeft.x;
    const auto add = [&](ConnectionKey _key, TextId _keyName, TextId _text)
    {
      const std::string_view name = TextOf(_keyName);
      const std::int32_t nameWidth = TextWidth(Small(), name);
      const ScreenArea area{{x, _topLeft.y}, {nameWidth + TextWidth(Small(), TextOf(_text)) + 2 * PADDING + BETWEEN, KEY_HEIGHT}};
      AddPanel(*this, area, {.fill = CHOSEN_COLOR, .frame = area.Contains(_mousePixel) ? QUEST_COLOR : FRAME_COLOR});
      AddText(Small(), name, {x + PADDING, _topLeft.y + 5}, QUEST_COLOR);
      AddText(Small(), TextOf(_text), {x + PADDING + nameWidth + BETWEEN, _topLeft.y + 5}, TEXT_COLOR);
      m_keys.push_back({.key = _key, .area = area});
      x = area.Right() + BETWEEN;
    };
    if (_report.signal != Report::Signal::Calling)
    {
      add(ConnectionKey::TryNow, TextId::LinkEnterKey, _report.enter);
    }
    if (_report.hasLog)
    {
      add(ConnectionKey::ShowLog, TextId::LinkLogKey, TextId::LinkShowLog);
    }
    add(ConnectionKey::Close, TextId::LinkEscKey, TextId::LinkCloseGame);
  }

  void ConnectionView::AddTry(const ConnectionState& _state, const XMINT2& _topRight)
  {
    constexpr std::int32_t BAR_WIDTH = 80;
    if (!_state.triesAgain)
    {
      return;
    }
    const std::string number = std::to_string(_state.tryNumber);
    if (_state.pauseSeconds <= 0.0F)
    {
      AddTextRight(Small(), FillText(TextOf(TextId::LinkThisTry), {{"number", number}}), _topRight, QUIET_TEXT_COLOR);
      return;
    }
    const std::string seconds = std::to_string(static_cast<int>(std::ceil(_state.pauseSeconds)));
    AddTextRight(Small(), FillText(TextOf(TextId::LinkNextTry), {{"number", number}, {"seconds", seconds}}), _topRight, QUIET_TEXT_COLOR);
    const float waited = 1.0F - std::min(_state.pauseSeconds / CONNECTION_PAUSE_SECONDS, 1.0F);
    AddBar({_topRight.x - BAR_WIDTH, _topRight.y + 10}, BAR_WIDTH, 2, EMPTY_BAR_COLOR);
    AddBar({_topRight.x - BAR_WIDTH, _topRight.y + 10}, static_cast<std::int32_t>(static_cast<float>(BAR_WIDTH) * waited), 2,
           SCANNER_COLOR);
  }

  void ConnectionView::AddArc(const XMINT2& _center, const XMFLOAT2& _radii, float _halfAngle, Tint _tint)
  {
    const auto count = static_cast<std::int32_t>(_halfAngle * _radii.x * 0.5F);
    for (std::int32_t i = -count; i <= count; ++i)
    {
      const float angle = _halfAngle * static_cast<float>(i) / static_cast<float>(count);
      const XMINT2 offset{static_cast<std::int32_t>(std::lround(std::cos(angle) * _radii.x)),
                          static_cast<std::int32_t>(std::lround(std::sin(angle) * _radii.y))};
      AddBar({_center.x + offset.x, _center.y + offset.y}, 1, 1, _tint);
    }
  }

  void ConnectionView::AddCross(const XMINT2& _center, Tint _tint)
  {
    constexpr std::int32_t REACH = 3;
    for (std::int32_t i = -REACH; i <= REACH; ++i)
    {
      AddBar({_center.x + i, _center.y + i}, 2, 1, _tint);
      AddBar({_center.x + i, _center.y - i}, 2, 1, _tint);
    }
  }

  void ConnectionView::AddTextAround(std::string_view _text, const XMINT2& _topMiddle, Tint _tint)
  {
    AddText(Small(), _text, {_topMiddle.x - TextWidth(Small(), _text) / 2, _topMiddle.y}, _tint);
  }

  void ConnectionView::AddObject(TextureId _texture, std::uint32_t _slice, const XMINT2& _center, Look _look)
  {
    const XMINT2& size = PictureSize(_texture);
    AddPicture(_texture, _slice, {_center.x - size.x / 2, _center.y - size.y / 2}, _look);
  }

} // namespace Game
