#include "pch.h"

#include "CommanderArchive.h"

#include "AccountMessages.h"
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

    /// Nothing when there is no such member.
    const JsonValue* MemberOf(const JsonValue& _object, std::string_view _name) noexcept
    {
      const auto* members = _object.As<std::vector<JsonMember>>();
      if (members == nullptr)
      {
        return nullptr;
      }
      const auto member = std::ranges::find(*members, _name, &JsonMember::name);
      return member == members->end() ? nullptr : &member->value;
    }

    std::string WriteAccountText(const Account& _account)
    {
      // The name has only letters, digits and spaces.
      std::string text = std::format("{{\n  \"name\": \"{}\",\n  \"passkeys\": [", _account.name);
      std::string_view separator;
      for (const Passkey& passkey : _account.passkeys)
      {
        text += std::format("{}\n    {{ \"id\": \"{}\", \"key\": \"{}\" }}", separator, HexOf(passkey.id), HexOf(passkey.publicKey));
        separator = ",";
      }
      text += "],\n  \"computers\": [";
      separator = {};
      for (const Digest& computer : _account.computers)
      {
        text += std::format("{}\n    \"{}\"", separator, HexOf(computer));
        separator = ",";
      }
      text += std::format("],\n  \"code\": \"{}\"", _account.codeHash.has_value() ? HexOf(*_account.codeHash) : std::string{});
      if (_account.isOwner)
      {
        text += ",\n  \"owner\": true";
      }
      if (!_account.invitations.empty())
      {
        text += ",\n  \"invitations\": [";
        separator = {};
        for (const Digest& invitation : _account.invitations)
        {
          text += std::format("{}\n    \"{}\"", separator, HexOf(invitation));
          separator = ",";
        }
        text += "]";
      }
      return text + "\n}\n";
    }

    /// Nothing when a part is missing or impossible. Without its keys, somebody would be locked out and never know why.
    std::optional<Account> ReadAccount(const JsonValue& _value)
    {
      const JsonValue* name = MemberOf(_value, "name");
      const JsonValue* passkeys = MemberOf(_value, "passkeys");
      const JsonValue* computers = MemberOf(_value, "computers");
      const JsonValue* code = MemberOf(_value, "code");
      if (name == nullptr || passkeys == nullptr || computers == nullptr || code == nullptr)
      {
        return std::nullopt;
      }
      const auto* nameText = name->As<std::string>();
      const auto* passkeyList = passkeys->As<std::vector<JsonValue>>();
      const auto* computerList = computers->As<std::vector<JsonValue>>();
      const auto* codeText = code->As<std::string>();
      if (nameText == nullptr || passkeyList == nullptr || computerList == nullptr || codeText == nullptr ||
          (!nameText->empty() && !IsAccountName(*nameText)))
      {
        return std::nullopt;
      }
      const auto bytesIn = [](const JsonValue* _hex) -> std::optional<std::vector<std::byte>>
      {
        const auto* text = _hex != nullptr ? _hex->As<std::string>() : nullptr;
        return text != nullptr && !text->empty() ? BytesOfHex(*text) : std::nullopt;
      };
      Account account{.name = *nameText, .passkeys = {}, .computers = {}, .codeHash = DigestOfHex(*codeText), .invitations = {}};
      bool isWhole = codeText->empty() || account.codeHash.has_value();
      for (const JsonValue& value : *passkeyList)
      {
        const std::optional<std::vector<std::byte>> id = bytesIn(MemberOf(value, "id"));
        const std::optional<std::vector<std::byte>> key = bytesIn(MemberOf(value, "key"));
        isWhole = isWhole && id.has_value() && key.has_value();
        account.passkeys.push_back({.id = id.value_or(std::vector<std::byte>{}), .publicKey = key.value_or(std::vector<std::byte>{})});
      }
      const auto readHashes = [&isWhole](const std::vector<JsonValue>& _list, std::vector<Digest>& _hashes)
      {
        for (const JsonValue& value : _list)
        {
          const auto* text = value.As<std::string>();
          const std::optional<Digest> hash = text != nullptr ? DigestOfHex(*text) : std::nullopt;
          isWhole = isWhole && hash.has_value();
          _hashes.push_back(hash.value_or(Digest{}));
        }
      };
      readHashes(*computerList, account.computers);
      // Most have neither of these.
      if (const JsonValue* owner = MemberOf(_value, "owner"))
      {
        const auto* isOwner = owner->As<bool>();
        isWhole = isWhole && isOwner != nullptr;
        account.isOwner = isOwner != nullptr && *isOwner;
      }
      if (const JsonValue* invitations = MemberOf(_value, "invitations"))
      {
        const auto* list = invitations->As<std::vector<JsonValue>>();
        isWhole = isWhole && list != nullptr;
        readHashes(list != nullptr ? *list : std::vector<JsonValue>{}, account.invitations);
      }
      return isWhole ? std::optional(account) : std::nullopt;
    }

  } // namespace

  std::string WriteStoredText(const StoredCommander& _commander)
  {
    const std::string account =
      _commander.account == Account{} ? std::string{} : std::format(",\n\"account\": {}", WriteAccountText(_commander.account));
    return std::format("{{\n\"version\": {},\n\"commander\": {},\n\"story\": {}{}}}\n", TEXT_VERSION, WriteCommanderText(_commander.record),
                       WriteStoryText(_commander.story), account);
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
    const JsonValue* version = MemberOf(whole, "version");
    const JsonValue* commander = MemberOf(whole, "commander");
    const JsonValue* story = MemberOf(whole, "story");
    if (version == nullptr || commander == nullptr || story == nullptr || version->As<double>() == nullptr ||
        *version->As<double>() != TEXT_VERSION)
    {
      return std::nullopt;
    }
    const std::optional<CommanderRecord> record = ReadCommander(*commander);
    const std::optional<Story> known = ReadStory(*story);
    const JsonValue* accountPart = MemberOf(whole, "account"); // Most have none.
    const std::optional<Account> account = accountPart != nullptr ? ReadAccount(*accountPart) : Account{};
    if (!record.has_value() || !known.has_value() || !account.has_value())
    {
      return std::nullopt;
    }
    return StoredCommander{.record = *record, .story = *known, .account = *account};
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

  Digest CommanderArchive::CommanderOf(const Digest& _computer) const
  {
    const auto signedIn = std::ranges::find_if(m_commanders, [&_computer](const auto& _entry)
                                               { return std::ranges::contains(_entry.second.account.computers, _computer); });
    if (signedIn != m_commanders.end())
    {
      return signedIn->first;
    }
    // Whoever was signed out of the account of their first commander is a stranger to that one, and gets another one.
    Digest id = _computer;
    for (auto own = m_commanders.find(id); own != m_commanders.end() && own->second.account.Exists(); own = m_commanders.find(id))
    {
      id = HashOf(id);
    }
    return id;
  }

  std::optional<Digest> CommanderArchive::FindByPasskey(std::span<const std::byte> _passkeyId) const
  {
    const auto found =
      std::ranges::find_if(m_commanders,
                           [_passkeyId](const auto& _entry)
                           {
                             return std::ranges::any_of(_entry.second.account.passkeys, [_passkeyId](const Passkey& _passkey)
                                                        { return std::ranges::equal(_passkey.id, _passkeyId); });
                           });
    return found == m_commanders.end() ? std::nullopt : std::optional(found->first);
  }

  std::optional<Digest> CommanderArchive::FindByCode(const Digest& _codeHash) const
  {
    const auto found =
      std::ranges::find_if(m_commanders, [&_codeHash](const auto& _entry) { return _entry.second.account.codeHash == _codeHash; });
    return found == m_commanders.end() ? std::nullopt : std::optional(found->first);
  }

  bool CommanderArchive::HasAccounts() const noexcept
  {
    return std::ranges::any_of(m_commanders, [](const auto& _entry) { return !_entry.second.account.passkeys.empty(); });
  }

  bool CommanderArchive::HasOwner() const noexcept
  {
    return std::ranges::any_of(m_commanders, [](const auto& _entry) { return _entry.second.account.isOwner; });
  }

  bool CommanderArchive::HasInvitation(const Digest& _hash) const noexcept
  {
    return std::ranges::any_of(m_commanders,
                               [&_hash](const auto& _entry) { return std::ranges::contains(_entry.second.account.invitations, _hash); });
  }

  bool CommanderArchive::TakeInvitation(const Digest& _hash)
  {
    for (auto& [id, commander] : m_commanders)
    {
      if (std::erase(commander.account.invitations, _hash) > 0)
      {
        WriteSoon(id, false);
        return true;
      }
    }
    return false;
  }

  void CommanderArchive::WriteSoon(const Digest& _id, bool _putsAside)
  {
    {
      const std::scoped_lock lock(m_mutex);
      Task& task = m_waiting[_id];
      task.commander = m_commanders[_id]; // Instead of what was not written yet.
      task.putsAside = task.putsAside || _putsAside;
    }
    m_changed.notify_all();
  }

  void CommanderArchive::Keep(const Digest& _id, const StoredCommander& _commander)
  {
    DEBUG_ASSERT(IsPossible(_commander.record.progress) && IsPossible(_commander.record.belongings) && IsPossible(_commander.story));
    const auto [place, isNew] = m_commanders.try_emplace(_id);
    if (!isNew && place->second.record == _commander.record && place->second.story == _commander.story)
    {
      return;
    }
    place->second.record = _commander.record;
    place->second.story = _commander.story;
    WriteSoon(_id, false);
  }

  void CommanderArchive::KeepAccount(const Digest& _id, const Account& _account)
  {
    const auto place = m_commanders.find(_id);
    if (place != m_commanders.end() && place->second.account != _account)
    {
      place->second.account = _account;
      WriteSoon(_id, false);
    }
  }

  void CommanderArchive::SignIn(const Digest& _id, const Digest& _computer)
  {
    constexpr std::size_t MAX_COMPUTERS = 8;
    for (auto& [id, commander] : m_commanders)
    {
      if (std::erase(commander.account.computers, _computer) > 0 && id != _id)
      {
        WriteSoon(id, false);
      }
    }
    const auto place = m_commanders.find(_id);
    if (place == m_commanders.end())
    {
      return;
    }
    std::vector<Digest>& computers = place->second.account.computers;
    computers.push_back(_computer);
    if (computers.size() > MAX_COMPUTERS)
    {
      computers.erase(computers.begin());
    }
    WriteSoon(_id, false);
  }

  void CommanderArchive::StartOver(const Digest& _id)
  {
    const auto place = m_commanders.find(_id);
    if (place == m_commanders.end())
    {
      return;
    }
    place->second = {.record = {}, .story = {}, .account = std::move(place->second.account)};
    WriteSoon(_id, true); // What was not written yet is lost with this. It is ten seconds of practice at most.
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
