#include "pch.h"

#include "Passkey.h"
#include "TestAuthenticator.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Neuron;

namespace NeuronCoreTests
{

  namespace
  {

    constexpr std::string_view DOMAIN_NAME = "zwaliebaba.com";

    // The example of the standard for ES256 (https://www.w3.org/TR/webauthn-3/#sctn-test-vectors-none-es256). Somebody else signed it.
    constexpr std::string_view EXAMPLE_NEW =
      "bfabc37432958b063360d3ad6461c9c4735ae7f8edd46592a5e0f01452b2e4b559000000008446ccb9ab1db374750b2367ff"
      "6f3a1f0020f91f391db4c9b2fde0ea70189cba3fb63f579ba6122b33ad94ff3ec330084be4a5010203262001215820afefa1"
      "6f97ca9b2d23eb86ccb64098d20db90856062eb249c33a9b672f26df61225820930a56b87a2fca66334b03458abf879717c1"
      "2cc68ed73290af2e2664796b9220";
    constexpr std::string_view EXAMPLE_AUTHENTICATOR = "bfabc37432958b063360d3ad6461c9c4735ae7f8edd46592a5e0f01452b2e4b51900000000";
    constexpr std::string_view EXAMPLE_SIGNATURE =
      "3046022100f50a4e2e4409249c4a853ba361282f09841df4dd4547a13a87780218deffcd380221008480ac0f0b93538174f5"
      "75bf11a1dd5d78c6e486013f937295ea13653e331e87";
    constexpr std::string_view EXAMPLE_CHALLENGE = "39c0e7521417ba54d43e8dc95174f423dee9bf3cd804ff6d65c857c9abf4d408";

    std::vector<std::byte> Bytes(std::string_view _hex)
    {
      return BytesOfHex(_hex).value_or(std::vector<std::byte>{});
    }

  } // namespace

  TEST_CLASS(PasskeyTests)
  {
  public:
    TEST_METHOD(TheExampleOfTheStandardIsUnderstood)
    {
      // Nobody asked for a PIN in the example, and that is not enough here. With the sign that somebody did, the rest can be read.
      std::vector<std::byte> made = Bytes(EXAMPLE_NEW);
      Assert::IsFalse(ReadNewPasskey(made, "example.org").has_value());
      made[32] |= std::byte{TestAuthenticator::VERIFIED};
      const std::optional<Passkey> passkey = ReadNewPasskey(made, "example.org");
      Assert::IsTrue(passkey.has_value() && HexOf(passkey->id) == "f91f391db4c9b2fde0ea70189cba3fb63f579ba6122b33ad94ff3ec330084be4");
      Assert::IsFalse(ReadNewPasskey(made, "example.com").has_value());

      const std::string text = PasskeyClientData(PasskeyUse::SignIn, DigestOfHex(EXAMPLE_CHALLENGE).value_or(Digest{}), "example.org");
      Assert::IsTrue(IsSignedWith(passkey->publicKey, text, Bytes(EXAMPLE_AUTHENTICATOR), Bytes(EXAMPLE_SIGNATURE)));
      Assert::IsFalse(IsSignedWith(passkey->publicKey, text + " ", Bytes(EXAMPLE_AUTHENTICATOR), Bytes(EXAMPLE_SIGNATURE)));
    }

    TEST_METHOD(BothKindsOfKeysSignIn)
    {
      for (const bool isRsa : {false, true})
      {
        const TestAuthenticator device(DOMAIN_NAME, isRsa);
        const std::optional<Passkey> passkey = ReadNewPasskey(device.Create(), DOMAIN_NAME);
        Assert::IsTrue(passkey.has_value() && passkey->id == device.Id());
        for (int i = 0; i < 20; ++i) // A number in a signature begins with a zero now and then.
        {
          const std::string text = PasskeyClientData(PasskeyUse::SignIn, RandomSecret(), DOMAIN_NAME);
          PasskeySignature signature = device.Sign(text);
          Assert::IsTrue(IsSignIn(*passkey, signature, text, DOMAIN_NAME));
          Assert::IsFalse(IsSignIn(*passkey, signature, PasskeyClientData(PasskeyUse::SignIn, RandomSecret(), DOMAIN_NAME), DOMAIN_NAME));
          signature.signature.back() ^= std::byte{1};
          Assert::IsFalse(IsSignIn(*passkey, signature, text, DOMAIN_NAME));
        }
      }
    }

    TEST_METHOD(WhatIsNotRightIsNoSignIn)
    {
      const TestAuthenticator device(DOMAIN_NAME);
      const TestAuthenticator thief(DOMAIN_NAME);
      const TestAuthenticator elsewhere("example.org");
      const std::optional<Passkey> passkey = ReadNewPasskey(device.Create(), DOMAIN_NAME);
      Assert::IsTrue(passkey.has_value());
      const std::string text = PasskeyClientData(PasskeyUse::SignIn, RandomSecret(), DOMAIN_NAME);
      PasskeySignature stolen = thief.Sign(text);
      Assert::IsFalse(IsSignIn(*passkey, stolen, text, DOMAIN_NAME));
      stolen.id = device.Id();
      Assert::IsFalse(IsSignIn(*passkey, stolen, text, DOMAIN_NAME));
      Assert::IsFalse(IsSignIn(*passkey, device.Sign(text, TestAuthenticator::PRESENT), text, DOMAIN_NAME)); // Nobody asked for a PIN.
      Assert::IsFalse(ReadNewPasskey(elsewhere.Create(), DOMAIN_NAME).has_value());
      Assert::IsFalse(ReadNewPasskey(device.Create(TestAuthenticator::PRESENT | TestAuthenticator::HAS_PASSKEY), DOMAIN_NAME).has_value());
    }

    TEST_METHOD(ASignatureForOneServerIsWorthNothingOnAnother)
    {
      const Digest random = RandomSecret();
      const Digest good = RandomSecret();
      const Digest bad = RandomSecret();
      const TestAuthenticator device(DOMAIN_NAME);
      const std::optional<Passkey> passkey = ReadNewPasskey(device.Create(), DOMAIN_NAME);
      // The bad server passes on the question of the good one. The client puts the mark of the bad one into it.
      const PasskeySignature signature = device.Sign(PasskeyClientData(PasskeyUse::SignIn, PasskeyChallenge(random, bad), DOMAIN_NAME));
      const auto isAcceptedBy = [&](const Digest& _mark)
      {
        return passkey.has_value() &&
               IsSignIn(*passkey, signature, PasskeyClientData(PasskeyUse::SignIn, PasskeyChallenge(random, _mark), DOMAIN_NAME),
                        DOMAIN_NAME);
      };
      Assert::IsTrue(isAcceptedBy(bad) && !isAcceptedBy(good));
    }

    TEST_METHOD(NoDamageToAMessageDoesAnything)
    {
      for (const bool isRsa : {false, true})
      {
        const TestAuthenticator device(DOMAIN_NAME, isRsa);
        const std::vector<std::byte> made = device.Create();
        for (std::size_t size = 0; size < made.size(); ++size)
        {
          Assert::IsFalse(ReadNewPasskey(std::span(made).first(size), DOMAIN_NAME).has_value());
        }
        std::vector<std::byte> longer = made;
        longer.push_back(std::byte{0});
        Assert::IsFalse(ReadNewPasskey(longer, DOMAIN_NAME).has_value());
        const std::size_t keyStart = made.size() - (isRsa ? 272U : 77U);
        for (std::size_t i = keyStart; i < keyStart + 12; ++i) // What is said about the key.
        {
          for (int value = 0; value < 256; ++value)
          {
            std::vector<std::byte> changed = made;
            changed[i] = static_cast<std::byte>(value);
            static_cast<void>(ReadNewPasskey(changed, DOMAIN_NAME)); // It may be fine or not. It must come back.
          }
        }
        const std::optional<Passkey> passkey = ReadNewPasskey(made, DOMAIN_NAME);
        const std::string text = PasskeyClientData(PasskeyUse::SignIn, RandomSecret(), DOMAIN_NAME);
        const PasskeySignature signature = device.Sign(text);
        for (std::size_t size = 0; size < signature.signature.size(); ++size)
        {
          PasskeySignature shorter = signature;
          shorter.signature.resize(size);
          Assert::IsFalse(passkey.has_value() && IsSignIn(*passkey, shorter, text, DOMAIN_NAME));
        }
      }
    }
  };

} // namespace NeuronCoreTests
