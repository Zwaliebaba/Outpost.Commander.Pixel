#pragma once

#include "Passkey.h"
#include "ProgressText.h"
#include "Secret.h"
#include "Story.h"

#include <condition_variable>
#include <cstddef>
#include <filesystem>
#include <map>
#include <mutex>
#include <optional>
#include <span>
#include <string>
#include <thread>
#include <vector>

namespace Game
{

  /// Who may play a commander, besides the computer that they began on. Without a passkey and without a code there is no account.
  struct Account
  {
    std::string name{};
    std::vector<Neuron::Passkey> passkeys{};
    std::vector<Neuron::Digest> computers{};   // The hashes of their secrets, the one that came last at the end.
    std::optional<Neuron::Digest> codeHash{};  // Of the recovery code.
    bool isOwner = false;                      // Of the server. The first account is, and there is never a second one.
    std::vector<Neuron::Digest> invitations{}; // The hashes of the codes that this player gave out, and that nobody used yet.

    [[nodiscard]] bool Exists() const noexcept
    {
      return !passkeys.empty() || codeHash.has_value();
    }
    [[nodiscard]] bool operator==(const Account&) const = default;
  };

  /// All that a server remembers of a commander.
  struct StoredCommander
  {
    CommanderRecord record;
    Story story;
    Account account{};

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
    /// The commander that this computer plays: the one whose account it is signed in to, or else its own.
    [[nodiscard]] Neuron::Digest CommanderOf(const Neuron::Digest& _computer) const;
    /// The commander whose account has this passkey or this code.
    [[nodiscard]] std::optional<Neuron::Digest> FindByPasskey(std::span<const std::byte> _passkeyId) const;
    [[nodiscard]] std::optional<Neuron::Digest> FindByCode(const Neuron::Digest& _codeHash) const;
    /// Whether anybody can come in here with a passkey.
    [[nodiscard]] bool HasAccounts() const noexcept;
    [[nodiscard]] bool HasOwner() const noexcept;
    /// Whether somebody gave out this invitation and nobody used it yet. Taking it is using it.
    [[nodiscard]] bool HasInvitation(const Neuron::Digest& _hash) const noexcept;
    [[nodiscard]] bool TakeInvitation(const Neuron::Digest& _hash);
    /// From now on they are like this. Does nothing when they were already. The account stays as it is, whatever is in there.
    void Keep(const Neuron::Digest& _id, const StoredCommander& _commander);
    /// Of a commander who is in the archive.
    void KeepAccount(const Neuron::Digest& _id, const Account& _account);
    /// This computer plays that commander from now on, and no other one. Of too many computers the one that came first is out.
    void SignIn(const Neuron::Digest& _id, const Neuron::Digest& _computer);
    /// Begins them anew, with the same account. What they were stays in the folder once, with "-before" in the name.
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
    /// Hands them to the thread that writes.
    void WriteSoon(const Neuron::Digest& _id, bool _putsAside);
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
