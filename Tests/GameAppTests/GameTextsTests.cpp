#include "pch.h"

#include "GameTexts.h"
#include "TestTextures.h"

#include <ranges>
#include <string>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Game;

namespace GameAppTests
{

  namespace
  {

    std::filesystem::path TextDirectory()
    {
      return ModuleDirectory(NeuronClientTests::ThisLibrary()) / L"Assets" / L"Texts";
    }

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

  // The other tests compare with the English texts.
  TEST_MODULE_INITIALIZE(SpeakEnglish)
  {
    UseTexts(LoadGameTexts(TextDirectory() / L"en.json"));
  }

  TEST_CLASS(GameTextsTests)
  {
  public:
    TEST_METHOD(EveryLanguageIsComplete)
    {
      std::size_t count = 0;
      for (const auto& file : std::filesystem::directory_iterator(TextDirectory()))
      {
        const GameTexts texts = LoadGameTexts(file.path()); // Throws and names the text when one is missing or unknown.
        for (const auto& [here, english] : std::views::zip(texts.lines, TextsInUse().lines))
        {
          Assert::IsTrue(PlacesIn(here) == PlacesIn(english), std::wstring(here.begin(), here.end()).c_str());
        }
        ++count;
      }
      Assert::IsTrue(count > 0);
    }

    TEST_METHOD(ThingsHaveTheirOwnTexts)
    {
      Assert::IsTrue(TextOf(Skill::Jam).name == "Jam" && TextOf(Skill::Jam).person == "Suri");
      Assert::IsTrue(TextOf(Ability::None).name.empty() && TextOf(Ability::Jam).key == "E");
      Assert::IsTrue(TextOf(FindKind::Afterburner).name == "Afterburner" && NameOf(FitPlace::Stern) == "stern");
      Assert::IsTrue(Say(TextId::AdviceSelect) == "Click a Raider, or press Tab");
      Assert::IsTrue(Say(TextId::CalloutSignal) == "Suri: A signal. Metallic, cold, still");
    }
  };

} // namespace GameAppTests
