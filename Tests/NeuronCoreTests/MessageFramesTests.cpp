#include "pch.h"

#include "Link.h"
#include "MessageFrames.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Neuron;

namespace NeuronCoreTests
{

  TEST_CLASS(MessageFramesTests)
  {
  public:
    TEST_METHOD(MessagesComeOutWholeInWhateverPiecesTheyArrive)
    {
      const std::vector<std::vector<std::byte>> messages{std::vector<std::byte>(1, std::byte{1}), std::vector<std::byte>(300, std::byte{2}),
                                                         std::vector<std::byte>(Link::MAX_SURE_BYTES, std::byte{3})};
      std::vector<std::byte> stream;
      for (const std::vector<std::byte>& message : messages)
      {
        const std::vector<std::byte> bytes = MessageFrames::Wrap(message);
        stream.insert(stream.end(), bytes.begin(), bytes.end());
      }
      for (const std::size_t pieceBytes : {std::size_t{1}, std::size_t{7}, std::size_t{1200}, stream.size()})
      {
        MessageFrames frames;
        std::vector<std::byte> message;
        std::size_t takenCount = 0;
        for (std::size_t start = 0; start < stream.size(); start += pieceBytes)
        {
          Assert::IsTrue(frames.Add(std::span(stream).subspan(start, std::min(pieceBytes, stream.size() - start))));
          while (frames.Take(message))
          {
            Assert::IsTrue(message == messages.at(takenCount));
            ++takenCount;
          }
        }
        Assert::AreEqual(messages.size(), takenCount);
      }
    }

    TEST_METHOD(ALengthThatCannotBeRightIsRefused)
    {
      const std::vector<std::byte> empty(2, std::byte{0});
      const std::vector<std::byte> endless(2, std::byte{0xFF});
      Assert::IsFalse(MessageFrames{}.Add(empty));
      Assert::IsFalse(MessageFrames{}.Add(endless));
    }

    TEST_METHOD(SomebodyWhoNeverStopsIsRefused)
    {
      MessageFrames frames;
      const std::vector<std::byte> one = MessageFrames::Wrap(std::vector<std::byte>(1));
      int addedCount = 0;
      while (addedCount < 10000 && frames.Add(one)) // Nobody takes any of them.
      {
        ++addedCount;
      }
      Assert::IsTrue(addedCount < 10000);
    }
  };

} // namespace NeuronCoreTests
