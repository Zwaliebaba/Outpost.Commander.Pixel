#include "pch.h"

#include "DelayedLink.h"
#include "LocalLink.h"
#include "OwnAddress.h"
#include "QuicLink.h"

#include <chrono>
#include <thread>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Neuron;

namespace NeuronCoreTests
{

  namespace
  {

    std::vector<std::byte> MessageOf(std::uint8_t _value)
    {
      return {std::byte{_value}};
    }

    /// Waits for something that happens on another thread, but not forever.
    template <typename Fn> bool WaitUntil(Fn _isDone)
    {
      constexpr auto LIMIT = std::chrono::seconds(10);
      const auto start = std::chrono::steady_clock::now();
      while (!_isDone())
      {
        if (std::chrono::steady_clock::now() - start > LIMIT)
        {
          return false;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
      }
      return true;
    }

  } // namespace

  TEST_CLASS(LinkTests)
  {
  public:
    TEST_METHOD(ALocalLinkCarriesMessagesBothWaysAndNoticesTheEnd)
    {
      auto [here, there] = LocalLink::CreatePair();
      here->Send(MessageOf(1));
      here->Send(MessageOf(2));
      there->Send(MessageOf(3));
      std::vector<std::byte> message;
      Assert::IsTrue(there->Receive(message) && message == MessageOf(1));
      Assert::IsTrue(there->Receive(message) && message == MessageOf(2));
      Assert::IsFalse(there->Receive(message));
      Assert::IsTrue(here->Receive(message) && message == MessageOf(3));
      Assert::IsTrue(here->IsOpen());
      there.reset();
      Assert::IsFalse(here->IsOpen());
    }

    TEST_METHOD(WhatIsSentSurelyArrivesOnceAndInOrderOnABadConnection)
    {
      constexpr std::uint8_t MESSAGE_COUNT = 200;
      constexpr float TICK = 1.0F / 120.0F;
      auto [inner, there] = LocalLink::CreatePair();
      DelayedLink here(std::move(inner));
      here.SetTrouble({.roundTripSeconds = 0.1F, .lostFraction = 0.25F});
      std::vector<std::byte> message;
      std::uint8_t heardThere = 0;
      std::uint8_t heardHere = 0;
      for (int tick = 0; tick < 1200; ++tick)
      {
        if (tick < MESSAGE_COUNT)
        {
          here.SendSurely(MessageOf(static_cast<std::uint8_t>(tick)));
          there->SendSurely(MessageOf(static_cast<std::uint8_t>(tick)));
        }
        here.Advance(TICK);
        while (there->ReceiveSure(message))
        {
          Assert::IsTrue(message == MessageOf(heardThere++));
        }
        while (here.ReceiveSure(message))
        {
          Assert::IsTrue(message == MessageOf(heardHere++));
        }
        Assert::IsTrue(tick >= 5 || heardThere == 0); // It takes time, too.
      }
      Assert::IsTrue(heardThere == MESSAGE_COUNT && heardHere == MESSAGE_COUNT);
      Assert::IsFalse(there->Receive(message)); // And nowhere else.
    }

    TEST_METHOD(ADelayedLinkTakesTheTimeItWasTold)
    {
      auto [inner, there] = LocalLink::CreatePair();
      DelayedLink here(std::move(inner));
      here.SetTrouble({.roundTripSeconds = 0.2F, .lostFraction = 0.0F});
      here.Send(MessageOf(1));
      std::vector<std::byte> message;
      here.Advance(0.05F);
      Assert::IsFalse(there->Receive(message));
      here.Advance(0.07F);
      Assert::IsTrue(there->Receive(message));
      there->Send(MessageOf(2));
      here.Advance(0.0F);
      Assert::IsFalse(here.Receive(message));
      here.Advance(0.12F);
      Assert::IsTrue(here.Receive(message) && message == MessageOf(2));
    }

    TEST_METHOD(ADelayedLinkLosesWhatItWasTold)
    {
      auto [inner, there] = LocalLink::CreatePair();
      DelayedLink here(std::move(inner));
      here.SetTrouble({.roundTripSeconds = 0.0F, .lostFraction = 0.25F});
      for (int i = 0; i < 1000; ++i)
      {
        here.Send(MessageOf(1));
      }
      here.Advance(0.0F);
      std::vector<std::byte> message;
      int arrivedCount = 0;
      while (there->Receive(message))
      {
        ++arrivedCount;
      }
      Assert::IsTrue(arrivedCount > 700 && arrivedCount < 800);
    }

    TEST_METHOD(QuicCarriesMessagesBothWaysAndNoticesTheEnd)
    {
      // Over the real network of this computer, with the real encryption.
      // Windows hands out the ports from 49152 on to any program that asks for one, so a fixed port there is now and then taken.
      constexpr std::uint16_t PORT = 27438;
      QuicListener listener(PORT);
      std::unique_ptr<QuicLink> client = QuicLink::Connect("127.0.0.1", PORT);
      const std::vector<std::byte> early = MessageOf(7); // Before anybody has answered.
      client->SendSurely(early);
      std::vector<std::vector<std::byte>> sureMessages;
      constexpr std::size_t SURE_COUNT = 300;
      sureMessages.reserve(SURE_COUNT);
      for (std::size_t i = 0; i < SURE_COUNT; ++i)
      {
        sureMessages.emplace_back(1 + i * 997 % Link::MAX_SURE_BYTES, static_cast<std::byte>(i % 256));
      }
      std::unique_ptr<QuicLink> server;
      const auto hasServer = [&]
      {
        server = listener.Accept();
        return server != nullptr;
      };
      Assert::IsTrue(WaitUntil(hasServer), L"Nobody arrived at the server.");
      Assert::IsTrue(WaitUntil([&] { return client->IsConnected() && server->IsConnected(); }), L"They did not agree on the encryption.");

      std::vector<std::byte> message;
      const std::vector<std::byte> longest(Link::MAX_MESSAGE_BYTES, std::byte{42});
      const auto reaches = [&](QuicLink& _from, QuicLink& _to)
      {
        return WaitUntil(
          [&]
          {
            _from.Send(longest); // A datagram may get lost, so it is sent until one arrives.
            return _to.Receive(message);
          });
      };
      Assert::IsTrue(reaches(*client, *server), L"The server heard nothing.");
      Assert::IsTrue(message == longest);
      Assert::IsTrue(reaches(*server, *client), L"The client heard nothing.");
      Assert::IsTrue(message == longest);

      // What is sent surely needs no second try. All of it arrives, in order, and of any length.
      for (QuicLink* from : {client.get(), server.get()})
      {
        QuicLink& to = from == client.get() ? *server : *client;
        for (const std::vector<std::byte>& sent : sureMessages)
        {
          from->SendSurely(sent);
        }
        std::vector<std::vector<std::byte>> wanted = sureMessages;
        if (from == client.get())
        {
          wanted.insert(wanted.begin(), early);
        }
        std::vector<std::vector<std::byte>> heard;
        Assert::IsTrue(WaitUntil(
                         [&]
                         {
                           while (to.ReceiveSure(message))
                           {
                             heard.push_back(message);
                           }
                           return heard.size() >= wanted.size();
                         }),
                       L"Something that had to arrive did not.");
        Assert::IsTrue(heard == wanted);
      }

      // The server hears it at once, and does not have to wait until the silence has lasted too long.
      constexpr auto SOON = std::chrono::seconds(2);
      const auto left = std::chrono::steady_clock::now();
      client.reset();
      Assert::IsTrue(WaitUntil([&] { return !server->IsOpen(); }), L"The server did not notice that the client left.");
      Assert::IsTrue(std::chrono::steady_clock::now() - left < SOON, L"The client left without a word.");
    }

    TEST_METHOD(QuicReachesTheAddressesOfThisComputer)
    {
      constexpr std::uint16_t PORT = 27440;
      QuicListener listener(PORT);
      for (const std::string& address : OwnAddresses())
      {
        const std::unique_ptr<QuicLink> client = QuicLink::Connect(address, PORT);
        Assert::IsTrue(WaitUntil([&] { return client->IsConnected(); }), std::wstring(address.begin(), address.end()).c_str());
        Assert::IsTrue(client->EndCode() == 0);
      }
    }

    TEST_METHOD(QuicRefusesAServerThatIsNotTheRightOne)
    {
      constexpr std::uint16_t PORT = 27439;
      QuicListener listener(PORT);
      const std::unique_ptr<QuicLink> right = QuicLink::Connect("127.0.0.1", PORT, listener.Mark());
      Assert::IsTrue(WaitUntil([&] { return right->IsConnected(); }), L"The right server was refused.");
      Assert::IsTrue(right->ServerMark() == listener.Mark() && !right->IsOtherServer());

      const std::unique_ptr<QuicLink> wrong = QuicLink::Connect("127.0.0.1", PORT, RandomSecret());
      wrong->SendSurely(MessageOf(1)); // A secret, that the wrong server must not hear.
      Assert::IsTrue(WaitUntil([&] { return !wrong->IsOpen(); }), L"The wrong server was accepted.");
      Assert::IsTrue(wrong->IsOtherServer() && !wrong->IsConnected());
      std::vector<std::byte> message;
      while (const std::unique_ptr<QuicLink> seat = listener.Accept())
      {
        Assert::IsFalse(seat->ReceiveSure(message));
      }
    }
  };

} // namespace NeuronCoreTests
