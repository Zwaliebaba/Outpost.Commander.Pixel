#include "pch.h"

#include "ConnectionView.h"
#include "TestTexts.h"
#include "TestTextures.h"

#include <algorithm>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace DirectX;
using namespace Game;
using namespace Neuron;

namespace GameAppTests
{

  namespace
  {

    constexpr XMINT2 NOWHERE{2, 2};

    ConnectionState StateOf(TextId _trouble)
    {
      return {.trouble = _trouble,
              .address = "outpost.zwaliebaba.com",
              .foundAddress = "255.255.255.255",
              .ownAddresses = "192.168.100.100, 172.16.100.100, 169.254.100.100",
              .tryNumber = 888,
              .pauseSeconds = CONNECTION_PAUSE_SECONDS};
    }

    /// Where the mouse finds this key. Nothing when it is not there.
    std::optional<XMINT2> PlaceOf(const ConnectionView& _view, ConnectionKey _key)
    {
      for (std::int32_t y = 0; y < SCREEN_HEIGHT; y += 4)
      {
        for (std::int32_t x = 0; x < SCREEN_WIDTH; x += 4)
        {
          if (_view.KeyAt({x, y}) == _key)
          {
            return XMINT2{x, y};
          }
        }
      }
      return std::nullopt;
    }

    /// The lowest row of a bar that is neither a star nor the whole screen.
    std::int32_t LowestRow(std::span<const Sprite> _sprites)
    {
      std::int32_t lowest = 0;
      for (const Sprite& sprite : _sprites)
      {
        const bool isInterface = sprite.textureIndex == 0 && sprite.width < SCREEN_WIDTH && sprite.width > 3;
        lowest = isInterface ? std::max(lowest, sprite.y + sprite.height) : lowest;
      }
      return lowest;
    }

  } // namespace

  TEST_CLASS(ConnectionViewTests)
  {
  public:
    TEST_METHOD(EveryTroubleFitsOnTheScreenAndCanBeLeft)
    {
      ConnectionView view(LoadTextures());
      InEveryLanguage(
        [&]
        {
          for (auto text = static_cast<std::size_t>(TextId::LinkConnecting); text <= static_cast<std::size_t>(TextId::LinkElsewhere);
               ++text)
          {
            for (const bool isHere : {false, true})
            {
              for (const bool wasPlaying : {false, true})
              {
                ConnectionState state = StateOf(static_cast<TextId>(text));
                state.isHere = isHere;
                state.wasPlaying = wasPlaying;
                Assert::IsTrue(LowestRow(view.Build(state, {}, NOWHERE, 0.1F)) < SCREEN_HEIGHT);
                Assert::IsTrue(PlaceOf(view, ConnectionKey::Close).has_value());
                Assert::IsTrue(PlaceOf(view, ConnectionKey::TryNow).has_value() == (state.trouble != TextId::LinkConnecting));
              }
            }
          }
        });
    }

    TEST_METHOD(TheLogIsOfferedOnlyWhenItKnowsMore)
    {
      ConnectionView view(LoadTextures());
      Assert::IsFalse(view.KeyAt({320, 180}).has_value()); // Nothing was drawn yet.
      static_cast<void>(view.Build(StateOf(TextId::LinkNoAnswer), {}, NOWHERE, 0.1F));
      Assert::IsTrue(PlaceOf(view, ConnectionKey::ShowLog).has_value());
      static_cast<void>(view.Build(StateOf(TextId::LinkFull), {}, NOWHERE, 0.1F));
      Assert::IsFalse(PlaceOf(view, ConnectionKey::ShowLog).has_value());
    }

    TEST_METHOD(TheLastPictureOfTheGameStaysBehindIt)
    {
      ConnectionView view(LoadTextures());
      const std::vector<Sprite> game{{.x = 11, .y = 22, .width = 33, .height = 44, .source = {}, .tint = {}},
                                     {.x = 55, .y = 66, .width = 7, .height = 8, .source = {}, .tint = {}}};
      const auto isGame = [&](const Sprite& _sprite)
      { return std::ranges::any_of(game, [&](const Sprite& _mine) { return _mine.x == _sprite.x && _mine.width == _sprite.width; }); };
      const auto isPlanet = [](const Sprite& _sprite) { return _sprite.textureIndex == static_cast<std::uint32_t>(TextureId::Planet); };

      ConnectionState state = StateOf(TextId::LinkEnded);
      state.wasPlaying = true;
      const std::span<const Sprite> lost = view.Build(state, game, NOWHERE, 0.1F);
      Assert::IsTrue(isGame(lost[1]) && isGame(lost[2]) && std::ranges::none_of(lost, isPlanet));
      Assert::IsTrue(std::ranges::any_of(view.Build(state, {}, NOWHERE, 0.1F), isPlanet));

      // The game goes on below the warning, and the bar grows.
      const std::span<const Sprite> early = view.BuildWarning(game, 0.25F);
      Assert::IsTrue(isGame(early[0]) && isGame(early[1]));
      const std::int32_t before = early.back().width;
      Assert::IsTrue(view.BuildWarning(game, 0.75F).back().width > before);
    }
  };

} // namespace GameAppTests
