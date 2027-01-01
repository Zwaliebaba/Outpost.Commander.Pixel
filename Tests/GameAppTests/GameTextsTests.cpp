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

    TEST_METHOD(ThingsHaveTheirOwnTexts)
    {
      Assert::IsTrue(TextOf(Skill::Jam).name == "Jam" && TextOf(Skill::Jam).person == "Suri");
      Assert::IsTrue(TextOf(Ability::None).name.empty() && TextOf(Ability::Jam).key == "E");
      Assert::IsTrue(TextOf(FindKind::Afterburner).name == "Afterburner" && TextOf(FitPlace::Stern).name == "Stern");
      Assert::IsTrue(TextOf(FitPlace::Nose).goesOn == "Goes on the nose" && TextOf(RaiderKind::Lurker).attack == "Volley");
      Assert::IsTrue(TextOf(RaiderKind::Unknown).name == "?" && TextOf(TextId::NoteLeave) == "Esc again leaves the game");
      Assert::IsTrue(TextOf(TextId::AdviceSelect) == "Click a Raider, or press Tab");
      Assert::IsTrue(TextOf(TextId::CalloutSignal) == "Suri: A signal. Metallic, cold, still");
      Assert::IsTrue(SpokenIn(SceneId::WithCaller).size() == 6 && !SpokenIn(SceneId::WithCaller).front().speaker.has_value());
      Assert::IsTrue(NoteOf(Word::Coils).empty() && NameOf(Word::Still) == "The still");
      Assert::IsTrue(TextOf(Parts{{2, 1, 2}}) == "2 coils, 1 servo, 2 lenses");
    }
  };

} // namespace GameAppTests
