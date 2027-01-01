#pragma once

#include "ProgressText.h"
#include "Secret.h"
#include "Story.h"

#include <condition_variable>
#include <cstddef>
#include <filesystem>
#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <thread>

namespace Game
{

  /// All that a server remembers of a commander.
  struct StoredCommander
  {
    CommanderRecord record;
    Story story;

    [[nodiscard]] bool operator==(const StoredCommander&) const = default;
  };

  /// As JSON text, and back. Nothing when it is no such text, or when nobody can have come that far.
  [[nodiscard]] std::string WriteStoredText(const StoredCommander& _commander);
  [[nodiscard]] std::optional<StoredCommander> ReadStoredText(std::string_view _text);

  /// The commanders of a server, one file for each in one folder. All of them are in memory, and a thread of its own writes what changed. So
  /// nobody who plays ever waits for the disk.
  class CommanderArchive
  {
  public:
    /// Reads all of them. Throws std::runtime_error when the folder takes no file, and when one of them cannot be read: going on without
    /// that one would let somebody begin again, and then write over the file.
    explicit CommanderArchive(std::filesystem::path _folder);
    /// Writes what is left.
    ~CommanderArchive();
    CommanderArchive(const CommanderArchive&) = delete;
    CommanderArchive& operator=(const CommanderArchive&) = delete;
    CommanderArchive(CommanderArchive&&) = delete;
    CommanderArchive& operator=(CommanderArchive&&) = delete;

    /// The commander with this number, or nothing when nobody has it yet.
    [[nodiscard]] std::optional<StoredCommander> Find(const Neuron::Digest& _id) const;
    /// From now on they are like this. Does nothing when they were already.
    void Keep(const Neuron::Digest& _id, const StoredCommander& _commander);
    /// Begins them anew. What they were stays in the folder once, with "-before" in the name.
    void StartOver(const Neuron::Digest& _id);

    [[nodiscard]] std::size_t Count() const noexcept
    {
      return m_commanders.size();
    }
    /// False as long as the disk refuses what has to be written. It is tried again and again.
    [[nodiscard]] bool IsWriting() const;
    /// Waits until everything is on the disk, or was refused.
    void Finish();

  private:
    /// What has to be written for one commander.
    struct Task
    {
      StoredCommander commander;
      bool putsAside = false;
    };
    using Tasks = std::map<Neuron::Digest, Task>;

    void Load();
    void Work();
    [[nodiscard]] bool Write(const Neuron::Digest& _id, const Task& _task) const noexcept;
    [[nodiscard]] std::filesystem::path FileOf(const Neuron::Digest& _id, std::string_view _ending) const;

    std::filesystem::path m_folder;
    std::map<Neuron::Digest, StoredCommander> m_commanders; // Only for the thread that plays.
    mutable std::mutex m_mutex;                             // For everything below.
    std::condition_variable m_changed;
    Tasks m_waiting;
    bool m_isBusy = false;
    bool m_isRefused = false;
    bool m_isStopping = false;
    std::thread m_writer; // Last, because it uses the others from the start.
  };

} // namespace Game
