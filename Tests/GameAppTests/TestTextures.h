#pragma once

#include "FrameCapture.h"
#include "GameTextures.h"

#include <filesystem>
#include <string>
#include <vector>

namespace GameAppTests
{

  using Microsoft::VisualStudio::CppUnitTestFramework::Assert;

  inline std::filesystem::path ModuleDirectory(HMODULE _module)
  {
    std::vector<wchar_t> modulePath(MAX_PATH);
    while (true)
    {
      const DWORD length = GetModuleFileNameW(_module, modulePath.data(), static_cast<DWORD>(modulePath.size()));
      Assert::IsTrue(length > 0);
      if (length < static_cast<DWORD>(modulePath.size()))
      {
        return std::filesystem::path(std::wstring(modulePath.data(), length)).parent_path();
      }
      modulePath.resize(modulePath.size() * 2);
    }
  }

  /// Those of the game itself, which the build puts beside the tests.
  inline Game::GameTextures LoadTextures()
  {
    return Game::LoadGameTextures(ModuleDirectory(NeuronClientTests::ThisLibrary()) / L"Assets" / L"Textures");
  }

} // namespace GameAppTests
