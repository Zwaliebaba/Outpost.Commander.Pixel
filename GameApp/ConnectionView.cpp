#include "pch.h"

#include "ConnectionView.h"

#include "Controls.h"
#include "BattleWire.h"

using namespace Neuron;

namespace Game
{

  ConnectionView::ConnectionView(const GameTextures& _textures)
    : GameCanvas(_textures)
  {
  }

  std::span<const Sprite> ConnectionView::Build(TextId _trouble, std::string_view _address, std::string_view _ownAddresses)
  {
    constexpr Tint SPACE_COLOR{7, 7, 16, 255};
    constexpr std::int32_t TEXT_WIDTH = 400;
    constexpr std::int32_t TEXT_TOP = 150;
    constexpr std::int32_t TEXT_LINE = 14;
    constexpr std::int32_t HELP_TOP = 210;
    constexpr std::int32_t CHECK_TOP = 234;
    constexpr std::int32_t CHECK_LINE = 10;
    Clear();
    AddBar({0, 0}, SCREEN_WIDTH, SCREEN_HEIGHT, SPACE_COLOR);
    const std::string text = FillText(TextOf(_trouble), {{"address", std::string(_address)}});
    static_cast<void>(AddWrappedText(
      *this, Large(), text, {.topLeft = {CENTER_X - TEXT_WIDTH / 2, TEXT_TOP}, .widthPixels = TEXT_WIDTH, .lineHeightPixels = TEXT_LINE},
      TEXT_COLOR));
    AddText(Small(), TextOf(TextId::LinkHelp), {CENTER_X - TEXT_WIDTH / 2, HELP_TOP}, QUIET_TEXT_COLOR);
    if (_trouble == TextId::LinkNoAnswer)
    {
      const std::string check =
        FillText(TextOf(TextId::LinkCheck),
                 {{"own", std::string(_ownAddresses)}, {"address", std::string(_address)}, {"port", std::to_string(SERVER_PORT)}});
      static_cast<void>(AddWrappedText(
        *this, Small(), check,
        {.topLeft = {CENTER_X - TEXT_WIDTH / 2, CHECK_TOP}, .widthPixels = TEXT_WIDTH, .lineHeightPixels = CHECK_LINE}, QUIET_TEXT_COLOR));
    }
    return Sprites();
  }

} // namespace Game
