#include "pch.h"

#include "CommanderArchive.h"
#include "SafeFile.h"
#include "TestFolder.h"

#include <stdexcept>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace Neuron;
using namespace Game;

namespace GameLogicTests
{

  namespace
  {

    StoredCommander Somebody()
    {
      StoredCommander commander;
      commander.record.progress.level = 3;
      commander.record.progress.experience = 1234.5F;
      commander.record.belongings = {.stored = FindSet::FromBits(0b1001), .fitted = FindSet::FromBits(0b10010), .parts = {{4, 0, 20}}};
      commander.story.power = Power::Full;
      commander.story.raiderCount = 1;
      return commander;
    }

  } // namespace

  TEST_CLASS(CommanderArchiveTests)
  {
  public:
    TEST_METHOD(CommandersSurviveTheEndOfTheServer)
    {
      const TestFolder folder("Archive");
      const Digest first = RandomSecret();
      const Digest second = RandomSecret();
      {
        CommanderArchive archive(folder.Path());
        Assert::IsFalse(archive.Find(first).has_value());
        archive.Keep(first, Somebody());
        StoredCommander changed = Somebody();
        for (int i = 0; i < 50; ++i) // Faster than any disk. The last one counts.
        {
          changed.record.progress.experience = static_cast<float>(i);
          archive.Keep(second, changed);
        }
        Assert::IsTrue(archive.Find(second) == changed);
      }
      const CommanderArchive archive(folder.Path());
      Assert::AreEqual(std::size_t{2}, archive.Count());
      Assert::IsTrue(archive.Find(first) == Somebody());
      const std::optional<StoredCommander> last = archive.Find(second);
      Assert::IsTrue(last.has_value() && last->record.progress.experience == 49.0F);
      Assert::IsTrue(archive.IsWriting());
    }

    TEST_METHOD(WhoStartsOverLeavesOneCopyBehind)
    {
      const TestFolder folder("StartOver");
      const Digest id = RandomSecret();
      {
        CommanderArchive archive(folder.Path());
        archive.Keep(id, Somebody());
        archive.Finish();
        archive.StartOver(id);
        archive.StartOver(RandomSecret()); // Nobody is known by that.
        archive.Finish();
      }
      const CommanderArchive archive(folder.Path());
      Assert::AreEqual(std::size_t{1}, archive.Count());
      Assert::IsTrue(archive.Find(id) == StoredCommander{});
      Assert::IsTrue(std::filesystem::exists(folder.Path() / (HexOf(id) + "-before.json")));
    }

    TEST_METHOD(AServerDoesNotStartWithACommanderThatItCannotRead)
    {
      const TestFolder folder("Broken");
      const std::filesystem::path file = folder.Path() / (HexOf(RandomSecret()) + ".json");
      for (const std::string& text : {std::string("{}"), WriteStoredText(Somebody()).substr(0, 200),
                                      std::string("{\"version\": 2, \"commander\": {}, \"story\": {}}")})
      {
        Assert::IsTrue(WriteSafely(file, text));
        Assert::ExpectException<std::runtime_error>([&] { const CommanderArchive archive(folder.Path()); });
        Assert::IsTrue(std::filesystem::exists(file)); // Nothing is lost by trying.
      }
    }
  };

} // namespace GameLogicTests
