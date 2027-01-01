#include "pch.h"

#include "CommanderArchive.h"

#include "BinaryFile.h"
#include "Debug.h"
#include "Json.h"
#include "SafeFile.h"
#include "StoryRecord.h"

#include <chrono>
#include <format>
#include <stdexcept>
#include <system_error>

using namespace Neuron;

namespace Game
{

  namespace
  {

    constexpr double TEXT_VERSION = 1.0;
    constexpr std::string_view ENDING = ".json";

  } // namespace

  std::string WriteStoredText(const StoredCommander& _commander)
  {
    return std::format("{{\n\"version\": {},\n\"commander\": {},\n\"story\": {}}}\n", TEXT_VERSION, WriteCommanderText(_commander.record),
                       WriteStoryText(_commander.story));
  }

  std::optional<StoredCommander> ReadStoredText(std::string_view _text)
  {
    JsonValue whole;
    try
    {
      whole = ParseJson(_text);
    }
    catch (const std::runtime_error& error)
    {
      DebugTrace("A stored commander is no JSON: {}\n", error.what());
      return std::nullopt;
    }
    const auto* members = whole.As<std::vector<JsonMember>>();
    if (members == nullptr)
    {
      return std::nullopt;
    }
    const auto find = [members](std::string_view _name) -> const JsonValue*
    {
      const auto member = std::ranges::find(*members, _name, &JsonMember::name);
      return member == members->end() ? nullptr : &member->value;
    };
    const JsonValue* version = find("version");
    const JsonValue* commander = find("commander");
    const JsonValue* story = find("story");
    if (version == nullptr || commander == nullptr || story == nullptr || version->As<double>() == nullptr ||
        *version->As<double>() != TEXT_VERSION)
    {
      return std::nullopt;
    }
    const std::optional<CommanderRecord> record = ReadCommander(*commander);
    const std::optional<Story> known = ReadStory(*story);
    return record.has_value() && known.has_value() ? std::optional(StoredCommander{.record = *record, .story = *known}) : std::nullopt;
  }

  CommanderArchive::CommanderArchive(std::filesystem::path _folder)
    : m_folder(std::move(_folder))
  {
    Load();
    m_writer = std::thread([this] { Work(); });
  }

  CommanderArchive::~CommanderArchive()
  {
    {
      const std::scoped_lock lock(m_mutex);
      m_isStopping = true;
    }
    m_changed.notify_all();
    m_writer.join();
  }

  std::filesystem::path CommanderArchive::FileOf(const Digest& _id, std::string_view _ending) const
  {
    return m_folder / (HexOf(_id) + std::string(_ending));
  }

  void CommanderArchive::Load()
  {
    std::error_code error;
    std::filesystem::create_directories(m_folder, error);
    const std::filesystem::path trial = m_folder / "trial.tmp";
    if (!WriteSafely(trial, "This folder takes files."))
    {
      throw std::runtime_error("The folder for the commanders takes no files.");
    }
    std::filesystem::remove(trial, error);
    for (const std::filesystem::directory_entry& entry : std::filesystem::directory_iterator(m_folder))
    {
      const std::optional<Digest> id = entry.path().extension() == ENDING ? DigestOfHex(entry.path().stem().string()) : std::nullopt;
      if (!id.has_value())
      {
        continue; // Put aside, or not ours.
      }
      const std::vector<std::byte> bytes = ReadBinaryFile(entry.path());
      const std::optional<StoredCommander> commander =
        ReadStoredText(std::string_view(reinterpret_cast<const char*>(bytes.data()), bytes.size()));
      if (!commander.has_value())
      {
        throw std::runtime_error(
          std::format("The commander in {} cannot be read. Take the file away to let them begin anew.", FileNameOf(entry.path())));
      }
      m_commanders.emplace(*id, *commander);
    }
  }

  std::optional<StoredCommander> CommanderArchive::Find(const Digest& _id) const
  {
    const auto found = m_commanders.find(_id);
    return found == m_commanders.end() ? std::nullopt : std::optional(found->second);
  }

  void CommanderArchive::Keep(const Digest& _id, const StoredCommander& _commander)
  {
    DEBUG_ASSERT(IsPossible(_commander.record.progress) && IsPossible(_commander.record.belongings) && IsPossible(_commander.story));
    const auto [place, isNew] = m_commanders.try_emplace(_id);
    if (!isNew && place->second == _commander)
    {
      return;
    }
    place->second = _commander;
    {
      const std::scoped_lock lock(m_mutex);
      m_waiting[_id].commander = _commander; // Instead of what was not written yet.
    }
    m_changed.notify_all();
  }

  void CommanderArchive::StartOver(const Digest& _id)
  {
    if (!m_commanders.contains(_id))
    {
      return;
    }
    m_commanders[_id] = {};
    {
      const std::scoped_lock lock(m_mutex);
      // What was not written yet is lost with this. It is ten seconds of practice at most.
      m_waiting[_id] = {.commander = {}, .putsAside = true};
    }
    m_changed.notify_all();
  }

  bool CommanderArchive::IsWriting() const
  {
    const std::scoped_lock lock(m_mutex);
    return !m_isRefused;
  }

  void CommanderArchive::Finish()
  {
    std::unique_lock lock(m_mutex);
    m_changed.wait(lock, [this] { return (m_waiting.empty() && !m_isBusy) || m_isRefused; });
  }

  bool CommanderArchive::Write(const Digest& _id, const Task& _task) const noexcept
  {
    try
    {
      const std::filesystem::path file = FileOf(_id, ENDING);
      if (_task.putsAside)
      {
        std::error_code ignored; // There may be none yet.
        std::filesystem::rename(file, FileOf(_id, "-before.json"), ignored);
      }
      return WriteSafely(file, WriteStoredText(_task.commander));
    }
    catch (const std::exception& error)
    {
      DebugTrace("A commander could not be written: {}\n", error.what());
      return false;
    }
  }

  void CommanderArchive::Work()
  {
    constexpr std::chrono::seconds BETWEEN_TRIES(5);
    std::unique_lock lock(m_mutex);
    while (true)
    {
      m_changed.wait(lock, [this] { return m_isStopping || !m_waiting.empty(); });
      if (m_waiting.empty())
      {
        return;
      }
      Tasks tasks = std::exchange(m_waiting, {});
      m_isBusy = true;
      lock.unlock();
      std::erase_if(tasks, [this](const Tasks::value_type& _entry) { return Write(_entry.first, _entry.second); });
      lock.lock();
      m_isBusy = false;
      m_isRefused = !tasks.empty();
      for (const auto& [id, task] : tasks)
      {
        m_waiting.try_emplace(id, task); // Unless there is something newer by now.
      }
      m_changed.notify_all();
      if (m_isRefused)
      {
        if (m_isStopping)
        {
          return; // That was the last try.
        }
        m_changed.wait_for(lock, BETWEEN_TRIES, [this] { return m_isStopping; });
      }
    }
  }

} // namespace Game
