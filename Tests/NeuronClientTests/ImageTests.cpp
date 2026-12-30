#include "pch.h"

#include "Image.h"

#include <cstring>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace NeuronClientTests
{

namespace
{

constexpr std::size_t HEADER_WORDS = 37;

/// A DDS file of 2 by 1 pixels, written out by hand. The numbers are positions of 32-bit words.
std::vector<std::byte> SmallDds(std::uint32_t _format)
{
  std::array<std::uint32_t, HEADER_WORDS + 2> words{};
  words[0] = 0x20534444U;
  words[1] = 124;
  words[3] = 1; // Height, before width.
  words[4] = 2;
  words[20] = 4;
  words[21] = 0x30315844U;
  words[32] = _format;
  words[33] = 3;
  words[35] = 1;
  words[HEADER_WORDS] = 0x04030201U;
  words[HEADER_WORDS + 1] = 0x08070605U;
  std::vector<std::byte> file(sizeof(words));
  std::memcpy(file.data(), words.data(), file.size());
  return file;
}

bool IsRefused(const std::vector<std::byte>& _file)
{
  try
  {
    static_cast<void>(Neuron::ReadDds(_file));
    return false;
  }
  catch (const std::runtime_error&)
  {
    return true;
  }
}

} // namespace

TEST_CLASS(ImageTests)
{
public:
  TEST_METHOD(ADdsFileGivesItsPixels)
  {
    const Neuron::Image image = Neuron::ReadDds(SmallDds(DXGI_FORMAT_R8G8B8A8_UNORM));
    Assert::AreEqual(2U, image.widthPixels);
    Assert::AreEqual(1U, image.heightPixels);
    for (std::size_t i = 0; i < 8; ++i)
    {
      Assert::AreEqual(static_cast<int>(i) + 1, std::to_integer<int>(image.bytes[i]));
    }
  }

  TEST_METHOD(WhatIsNotThisKindOfDdsIsRefused)
  {
    Assert::IsTrue(IsRefused({}));
    Assert::IsTrue(IsRefused(std::vector<std::byte>(200)));
    Assert::IsTrue(IsRefused(SmallDds(DXGI_FORMAT_BC7_UNORM)));
    std::vector<std::byte> cut = SmallDds(DXGI_FORMAT_R8G8B8A8_UNORM);
    cut.pop_back();
    Assert::IsTrue(IsRefused(cut));
  }
};

} // namespace NeuronClientTests
