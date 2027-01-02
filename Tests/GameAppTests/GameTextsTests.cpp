#include "pch.h"

#include "GameTexts.h"
#include "TestTexts.h"

#include <ranges>
#include <string>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Game;

namespace GameAppTests
{

  namespace
  {

    /// The names of the places in a text, sorted, because a language may have them in another order.
    std::vector<std::string_view> PlacesIn(std::string_view _text)
    {
      std::vector<std::string_view> places;
      for (std::size_t open = _text.find('{'); open != std::string_view::npos; open = _text.find('{', open + 1))
      {
        places.push_back(_text.substr(open, _text.find('}', open) - open));
      }
      std::ranges::sort(places);
      return places;
    }

    /// What one line on the screen has room for. The story is measured where it is shown, in StationViewTests.
    struct Room
    {
      std::string_view start; // Of the ids. The first one that fits counts.
      bool isLarge;
      std::int32_t widthPixels;
    };
    constexpr auto ROOMS = std::to_array<Room>({
      {"ability.", false, 32}, // Under its button.
      {"advice.", true, 300},   {"callout.", true, 450},       {"contact.", false, 60},      {"fight.attack", false, 32},
      {"fight.", true, 480},    {"fitPlace.", false, 64},      {"combatDetail.", true, 280}, // The text above the hovered ability.
      {"growth.", false, 200},  {"hangar.kept", false, 1000},                                // Goes on over several lines.
      {"hangar.", false, 180},  {"hold.cost", true, 300},                                    // In the panel of a find.
      {"hold.", false, 70},     {"intro.", true, 600},         {"keys.", true, 600},         {"locker.", false, 130},
      {"link.gap", false, 110}, {"link.silent", false, 100},   {"note.", false, 250},        {"odds.", false, 122},
      {"over.", true, 600},     {"place.", false, 80},         {"prompt.", true, 300},       {"quest.", true, 300},
      {"seen.", true, 120},     {"skills.goesOn", false, 608}, {"skills.limit", false, 608}, {"skills.", false, 220},
      {"target.", false, 122},  {"trait.", false, 60},         {"vitals.", false, 180},
    });

    /// With two digits in every place.
    std::string WithNumbers(std::string_view _text)
    {
      std::string filled;
      while (!_text.empty())
      {
        const std::size_t open = _text.find('{');
        filled += _text.substr(0, open);
        filled += open == std::string_view::npos ? "" : "88";
        _text.remove_prefix(open == std::string_view::npos ? _text.size() : _text.find('}', open) + 1);
      }
      return filled;
    }

  } // namespace

  // Microsoft's macro leaves out a field of its own structure.
  // NOLINTNEXTLINE(clang-diagnostic-missing-field-initializers)
  TEST_MODULE_INITIALIZE(StartInEnglish)
  {
    SpeakEnglish();
  }

  TEST_CLASS(GameTextsTests)
  {
  public:
    TEST_METHOD(EveryLanguageSaysTheSame)
    {
      const GameTexts english = LoadGameTexts(TextDirectory() / L"en.json");
      std::size_t count = 0;
      InEveryLanguage(
        [&]
        {
          const GameTexts& here = TextsInUse();
          for (const auto& [text, original] : std::views::zip(here.lines, english.lines))
          {
            Assert::IsTrue(PlacesIn(text) == PlacesIn(original), std::wstring(text.begin(), text.end()).c_str());
          }
          for (const auto& [part, original] : std::views::zip(here.parts, english.parts))
          {
            Assert::IsTrue(PlacesIn(part.one) == PlacesIn(original.one) && PlacesIn(part.many) == PlacesIn(original.many));
          }
          for (const auto& [raider, original] : std::views::zip(here.raiders, english.raiders))
          {
            Assert::IsTrue(PlacesIn(raider.destroyed) == PlacesIn(original.destroyed));
          }
          for (const auto& [word, original] : std::views::zip(here.words, english.words))
          {
            Assert::AreEqual(original.note.empty(), word.note.empty());
          }
          for (const auto& [scene, original] : std::views::zip(here.scenes, english.scenes))
          {
            Assert::IsTrue(std::ranges::equal(scene, original, {}, &Spoken::speaker, &Spoken::speaker));
          }
          ++count;
        });
      Assert::IsTrue(count > 0);
    }

    TEST_METHOD(EveryTextCanBeWrittenAndHasRoom)
    {
      const GameTextures textures = LoadTextures();
      const Neuron::Alphabet largeLetters = MeasureAlphabet(textures.images[0], LARGE_GLYPHS, 3);
      const Neuron::Alphabet smallLetters = MeasureAlphabet(textures.images[0], SMALL_GLYPHS, 2);
      InEveryLanguage(
        [&]
        {
          constexpr std::int32_t ABOVE_SHIP_PIXELS = 64; // Three names beside each other.
          constexpr std::int32_t WINDOW_PIXELS = 122;
          Assert::IsTrue(std::ranges::all_of(TextsInUse().finds, [&](const FindText& _find)
                                             { return TextWidth(smallLetters, _find.name) <= ABOVE_SHIP_PIXELS; }));
          Assert::IsTrue(std::ranges::all_of(TextsInUse().raiders, [&](const RaiderText& _raider)
                                             { return TextWidth(smallLetters, _raider.weakness) <= WINDOW_PIXELS; }));
          for (const Neuron::TextTable::Entry& entry : TextsInUse().table.Entries())
          {
            const std::string text = WithNumbers(entry.text);
            const auto room = std::ranges::find_if(ROOMS, [&](const Room& _room) { return entry.id.starts_with(_room.start); });
            const bool isFitting = room == ROOMS.end() || TextWidth(room->isLarge ? largeLetters : smallLetters, text) <= room->widthPixels;
            Assert::IsTrue(CanWrite(largeLetters, text) && CanWrite(smallLetters, text) && isFitting,
                           std::wstring(entry.id.begin(), entry.id.end()).c_str());
          }
        });
    }

    TEST_METHOD(ThingsHaveTheirOwnTexts)
    {
      Assert::IsTrue(TextOf(Skill::Jam).name == "Jam" && TextOf(Skill::Jam).person == "Suri");
      Assert::IsTrue(TextOf(Ability::None).name.empty() && TextOf(Ability::Jam).key == "E");
      Assert::IsTrue(TextOf(FindKind::Afterburner).name == "Afterburner" && TextOf(FitPlace::Stern).name == "Stern");
      Assert::IsTrue(TextOf(FitPlace::Nose).goesOn == "Goes on the nose" && TextOf(RaiderKind::Lurker).attack == "Volley");
      Assert::IsTrue(TextOf(RaiderKind::Unknown).name == "?" &&
                     TextOf(TextId::NoteLeave) == "Esc again leaves the game   Enter: your account");
      Assert::IsTrue(TextOf(TextId::AdviceSelect) == "Click a Raider, or press Tab");
      Assert::IsTrue(TextOf(TextId::CalloutSignal) == "Suri: A signal. Metallic, cold, still");
      Assert::IsTrue(SpokenIn(SceneId::WithCaller).size() == 6 && !SpokenIn(SceneId::WithCaller).front().speaker.has_value());
      Assert::IsTrue(NoteOf(Word::Coils).empty() && NameOf(Word::Still) == "The still");
      Assert::IsTrue(TextOf(Parts{{2, 1, 2}}) == "2 coils, 1 servo, 2 lenses");
    }
  };

} // namespace GameAppTests
