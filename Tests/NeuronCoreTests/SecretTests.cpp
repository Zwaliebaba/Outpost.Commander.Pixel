#include "pch.h"

#include "BinaryFile.h"
#include "SafeFile.h"
#include "Secret.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Neuron;

namespace NeuronCoreTests
{

  TEST_CLASS(SecretTests)
  {
  public:
    TEST_METHOD(AHashIsTheOneThatTheWholeWorldCalculates)
    {
      constexpr std::array<std::byte, 3> ABC{std::byte{'a'}, std::byte{'b'}, std::byte{'c'}}; // The example of the standard, FIPS 180-4.
      Assert::IsTrue(HexOf(HashOf(ABC)) == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    }

    TEST_METHOD(HexSurvivesTheWayAndNonsenseDoesNot)
    {
      const Digest secret = RandomSecret();
      Assert::IsTrue(secret != RandomSecret() && secret != Digest{});
      Assert::IsTrue(DigestOfHex(HexOf(secret)) == secret);
      Assert::IsFalse(DigestOfHex("ab").has_value() || BytesOfHex("abc").has_value() || BytesOfHex("0g").has_value());
      Assert::IsFalse(BytesOfHex("-1").has_value() || BytesOfHex(" 1").has_value());
    }

    TEST_METHOD(WhatIsHiddenComesBackAndAChangeIsNoticed)
    {
      const Digest secret = RandomSecret();
      std::vector<std::byte> hidden = HideForUser(secret);
      const std::optional<std::vector<std::byte>> shown = ShowToUser(hidden);
      Assert::IsTrue(shown.has_value() && std::ranges::equal(*shown, secret));
      Assert::IsTrue(std::ranges::search(hidden, secret).empty());
      hidden[hidden.size() / 2] ^= std::byte{1};
      Assert::IsFalse(ShowToUser(hidden).has_value());
    }

    TEST_METHOD(AFileIsReplacedAsAWhole)
    {
      const std::filesystem::path folder = std::filesystem::temp_directory_path() / "OutpostSafeFileTest";
      std::filesystem::create_directories(folder);
      const std::filesystem::path file = folder / "file.txt";
      for (const std::string_view text : {"a first text", "another"})
      {
        Assert::IsTrue(WriteSafely(file, text));
        const std::vector<std::byte> bytes = ReadBinaryFile(file);
        Assert::IsTrue(std::ranges::equal(bytes, std::as_bytes(std::span(text))));
      }
      Assert::IsFalse(WriteSafely(folder / "missing" / "file.txt", "text"));
      std::filesystem::remove_all(folder);
    }
  };

} // namespace NeuronCoreTests
