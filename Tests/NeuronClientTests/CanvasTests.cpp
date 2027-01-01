#include "pch.h"

#include "Canvas.h"
#include "Controls.h"

#include <string_view>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Neuron;
using namespace DirectX;

namespace NeuronClientTests
{

  namespace
  {

    constexpr Tint PAPER{200, 0, 0, 255};
    constexpr Tint LIT{0, 200, 0, 255};
    constexpr Tint MARK{0, 0, 200, 255};
    constexpr Tint INK{255, 255, 255, 255};
    constexpr Tint SHADOW{1, 2, 3, 255};
    constexpr GlyphRows ROWS{.ascii = {0, 0, 4, 6}, .accented = {0, 6, 4, 8}, .risePixels = 2};

    /// Letters that are blocks: each fills its cell up to a width of one to three pixels, and all rows but the last.
    Alphabet Blocks()
    {
      Image picture;
      picture.widthPixels = static_cast<std::uint32_t>(ROWS.accented.width) * static_cast<std::uint32_t>(ACCENTED_GLYPH_COUNT);
      picture.heightPixels = static_cast<std::uint32_t>(ROWS.ascii.height + ROWS.accented.height);
      picture.bytes.resize(std::size_t{4} * picture.widthPixels * picture.heightPixels);
      for (std::size_t glyph = 1; glyph < GLYPH_COUNT; ++glyph)
      {
        const SpriteRect cell = CellOf(ROWS, glyph);
        for (std::int32_t y = cell.y; y < cell.y + cell.height - 1; ++y)
        {
          for (std::int32_t x = cell.x; x <= cell.x + static_cast<std::int32_t>(glyph % 3); ++x)
          {
            picture.bytes[(static_cast<std::size_t>(y) * picture.widthPixels + static_cast<std::size_t>(x)) * 4 + 3] = std::byte{255};
          }
        }
      }
      return MeasureAlphabet(picture, ROWS, 2);
    }

    Canvas MakeCanvas()
    {
      return Canvas({.textures = {{{384, 14}, false}, {{20, 10}, true}},
                     .white = {1, 1, 1, 1},
                     .largeLetters = Blocks(),
                     .smallLetters = Blocks(),
                     .shadow = SHADOW});
    }

    bool Is(const Sprite& _sprite, const ScreenArea& _area, Tint _tint) noexcept
    {
      return _sprite.x == _area.topLeft.x && _sprite.y == _area.topLeft.y && _sprite.width == _area.size.x &&
             _sprite.height == _area.size.y && _sprite.tint.red == _tint.red && _sprite.tint.green == _tint.green &&
             _sprite.tint.blue == _tint.blue;
    }

  } // namespace

  TEST_CLASS(CanvasTests)
  {
  public:
    TEST_METHOD(LettersAreMeasuredFromThePicture)
    {
      const Alphabet blocks = Blocks();
      Assert::AreEqual(5, blocks.capitalPixels);
      Assert::AreEqual(1, TextWidth(blocks, "#")); // The third glyph after the space.
      Assert::AreEqual(1 + 1 + 2, TextWidth(blocks, "#!"));
      Assert::AreEqual(1 + 1 + 2 + 1, TextWidth(blocks, "# #"));
      Assert::AreEqual(0, TextWidth(blocks, ""));
    }

    TEST_METHOD(ALetterWithAnAccentIsOneLetter)
    {
      const Alphabet blocks = Blocks();
      std::string_view text = "\xC3\xA9"
                              "A";
      Assert::AreEqual(ASCII_GLYPH_COUNT + 0xE9 - 0xA0, TakeGlyph(text)); // e with an acute accent.
      Assert::AreEqual(std::size_t{'A' - ' '}, TakeGlyph(text));
      Assert::IsTrue(text.empty());
      Assert::AreEqual(blocks.widthPixels[ASCII_GLYPH_COUNT + 0xE9 - 0xA0], TextWidth(blocks, "\xC3\xA9"));
      Assert::IsTrue(CanWrite(blocks, "A \xC3\xA9") && !CanWrite(blocks, "\xE2\x82\xAC")); // The euro is not among them.
      Assert::IsFalse(CanWrite(blocks, "\xC3"));                                           // Half a character.

      Canvas canvas = MakeCanvas();
      canvas.AddText(canvas.Large(), "\xC3\xA9", {10, 20}, INK);
      const Sprite& letter = canvas.Sprites().back();
      Assert::IsTrue(letter.y == 20 - ROWS.risePixels && letter.height == ROWS.accented.height); // The mark is above the line.
    }

    TEST_METHOD(ATextBreaksBetweenItsWords)
    {
      const Alphabet blocks = Blocks();
      const std::vector<std::string_view> lines = WrapText(blocks, "## ## ##", TextWidth(blocks, "## ##"));
      Assert::AreEqual(std::size_t{2}, lines.size());
      Assert::IsTrue(lines[0] == "## ##" && lines[1] == "##");
      Assert::AreEqual(std::size_t{1}, WrapText(blocks, "#########", 3).size()); // One word has to go somewhere.
    }

    TEST_METHOD(APictureKnowsItsTextureAndWhetherItTakesLight)
    {
      Canvas canvas = MakeCanvas();
      canvas.AddPicture(1, 7, {5, 6});
      canvas.AddPicture(1, 0, {-20, 0}); // Just outside.
      canvas.AddPicture(1, 0, {0, 360});
      Assert::AreEqual(std::size_t{1}, canvas.Sprites().size());
      const Sprite& sprite = canvas.Sprites().front();
      Assert::IsTrue(sprite.textureIndex == 1 && sprite.slice == 7 && sprite.isSurface == 1 && sprite.width == 20 && sprite.height == 10);
    }

    TEST_METHOD(NothingIsDrawnOutsideTheClip)
    {
      constexpr ScreenArea LIST{{10, 10}, {20, 20}};
      Canvas canvas = MakeCanvas();
      canvas.ClipTo(LIST);
      canvas.AddBar({0, 0}, 100, 15, PAPER);
      canvas.AddBar({0, 30}, 100, 5, PAPER); // Just below.
      canvas.AddPicture(1, 0, {5, 25});
      Assert::AreEqual(std::size_t{2}, canvas.Sprites().size());
      Assert::IsTrue(Is(canvas.Sprites()[0], {{10, 10}, {20, 5}}, PAPER));
      const Sprite& picture = canvas.Sprites()[1];
      Assert::IsTrue(picture.x == 10 && picture.y == 25 && picture.width == 15 && picture.height == 5);
      Assert::IsTrue(picture.source.x == 5 && picture.source.y == 0 && picture.source.width == 15 && picture.source.height == 5);

      canvas.StopClipping();
      canvas.AddBar({0, 30}, 100, 5, PAPER);
      Assert::AreEqual(100, canvas.Sprites().back().width);
    }

    TEST_METHOD(AnEnlargedPictureIsCutBetweenItsOwnPixels)
    {
      constexpr ScreenArea LIST{{10, 0}, {23, 100}};
      Canvas canvas = MakeCanvas();
      canvas.ClipTo(LIST);
      canvas.AddPart(1, 0, {2, 3, 10, 5}, {5, 0}, 3); // From 5 to 35. What remains is whole threes, from 11 to 32.
      const Sprite& sprite = canvas.Sprites().front();
      Assert::IsTrue(sprite.x == 11 && sprite.width == 21 && sprite.source.x == 4 && sprite.source.width == 7);
      Assert::IsTrue(sprite.y == 0 && sprite.height == 15 && sprite.source.y == 3 && sprite.source.height == 5);
    }

    TEST_METHOD(ANewFrameIsNotClipped)
    {
      Canvas canvas = MakeCanvas();
      canvas.ClipTo({{0, 0}, {1, 1}});
      canvas.Clear();
      canvas.AddBar({50, 50}, 9, 9, PAPER);
      Assert::AreEqual(std::size_t{1}, canvas.Sprites().size());
    }

    TEST_METHOD(APanelHasItsFrameInsideItsArea)
    {
      constexpr ScreenArea AREA{{10, 20}, {30, 40}};
      Canvas canvas = MakeCanvas();
      AddPanel(canvas, AREA, {.fill = PAPER});
      AddPanel(canvas, AREA, {.fill = PAPER, .frame = MARK});
      Assert::AreEqual(std::size_t{3}, canvas.Sprites().size());
      Assert::IsTrue(Is(canvas.Sprites()[0], AREA, PAPER));
      Assert::IsTrue(Is(canvas.Sprites()[1], AREA, MARK));
      Assert::IsTrue(Is(canvas.Sprites()[2], {{11, 21}, {28, 38}}, PAPER));
    }

    TEST_METHOD(ARowShowsThatItCanBeClickedAndThatItIsChosen)
    {
      constexpr ScreenArea AREA{{10, 20}, {60, 15}};
      constexpr RowStyle STYLE{.fill = PAPER, .litFill = LIT, .mark = MARK};
      Canvas canvas = MakeCanvas();
      const auto draw = [&](bool _isBelowMouse, bool _isChosen, const RowStyle& _style)
      {
        canvas.Clear();
        AddRow(canvas, canvas.Large(), {.area = AREA, .text = "#", .tint = INK, .isBelowMouse = _isBelowMouse, .isChosen = _isChosen},
               _style);
        return canvas.Sprites();
      };
      Assert::IsTrue(Is(draw(false, false, STYLE).front(), AREA, PAPER));
      Assert::IsTrue(Is(draw(true, false, STYLE).front(), AREA, LIT));
      const std::span<const Sprite> chosen = draw(false, true, STYLE);
      Assert::IsTrue(Is(chosen[0], AREA, LIT) && Is(chosen[1], {{10, 20}, {2, 15}}, MARK));
      // The letter and its shadow, and nothing else. The five rows of a capital stand in the middle of fifteen.
      const std::span<const Sprite> plain = draw(false, false, {.litFill = LIT});
      Assert::AreEqual(std::size_t{2}, plain.size());
      Assert::AreEqual(25, plain.back().y);
    }

    TEST_METHOD(AButtonHasItsTextInTheMiddleOrANoteBelowIt)
    {
      constexpr ScreenArea AREA{{100, 20}, {61, 25}};
      Canvas canvas = MakeCanvas();
      AddButton(canvas, {.area = AREA, .text = "#", .tint = INK}, {.litFill = LIT});
      Assert::IsTrue(canvas.Sprites().back().x == 130 && canvas.Sprites().back().y == 30);
      canvas.Clear();
      AddButton(canvas, {.area = AREA, .text = "#", .tint = INK, .note = "#", .noteTint = MARK}, {.litFill = LIT});
      Assert::AreEqual(std::size_t{4}, canvas.Sprites().size());
      Assert::IsTrue(canvas.Sprites()[1].x == 106 && canvas.Sprites()[1].y == 25);
      Assert::IsTrue(canvas.Sprites()[3].x == 106 && canvas.Sprites()[3].y == 35);
    }

    TEST_METHOD(AnAreaEndsBeforeItsRightAndItsBottom)
    {
      constexpr ScreenArea AREA{{10, 20}, {3, 2}};
      Assert::IsTrue(AREA.Contains({10, 20}) && AREA.Contains({12, 21}));
      Assert::IsFalse(AREA.Contains({9, 20}) || AREA.Contains({13, 20}) || AREA.Contains({10, 22}) || AREA.Contains({10, 19}));
    }
  };

} // namespace NeuronClientTests
