#pragma once

#include "GameTexts.h"
#include "TestTextures.h"

#include <filesystem>

namespace GameAppTests
{

  inline std::filesystem::path TextDirectory()
  {
    return ModuleDirectory(NeuronClientTests::ThisLibrary()) / L"Assets" / L"Texts";
  }

  /// The other tests compare with these.
  inline void SpeakEnglish()
  {
    Game::UseTexts(Game::LoadGameTexts(TextDirectory() / L"en.json"));
  }

  /// Runs a check once in every language that there is.
  template <typename Fn> void InEveryLanguage(const Fn& _check)
  {
    for (const auto& file : std::filesystem::directory_iterator(TextDirectory()))
    {
      Game::UseTexts(Game::LoadGameTexts(file.path())); // Throws and names the text when one is missing or unknown.
      _check();
    }
    SpeakEnglish();
  }

} // namespace GameAppTests
