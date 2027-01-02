#pragma once

#include "NeuronCore.h"

#include "Passkey.h"

#include <cstddef>
#include <cstdint>
#include <future>
#include <optional>
#include <string>
#include <vector>

namespace Neuron
{

  /// The window of Windows that makes a passkey or signs in with one. Windows asks for the PIN, the face or the finger, and offers a phone or a
  /// hardware key as well. The game never sees any of that, and no server takes part in it.
  class PasskeyPrompt
  {
  public:
    enum class Outcome : std::uint8_t
    {
      Done,
      Canceled,
      AlreadyThere, // The device has a passkey for this already.
      Failed
    };
    struct Result
    {
      PasskeyUse use = PasskeyUse::SignIn;
      Outcome outcome = Outcome::Failed;
      PasskeySignature signature; // A new passkey has only the authenticator data.
      std::string problem{};      // What Windows calls it when it failed. For the log.
    };
    struct NewPasskey
    {
      std::string domain{};
      std::string application{}; // What Windows calls it.
      std::string user{};
      std::string clientData{};
      std::vector<std::vector<std::byte>> knownIds{}; // A device that has one of these makes no second one.
    };

    PasskeyPrompt() = default;
    /// Takes the window of Windows away when it is still there.
    ~PasskeyPrompt();
    PasskeyPrompt(const PasskeyPrompt&) = delete;
    PasskeyPrompt& operator=(const PasskeyPrompt&) = delete;
    PasskeyPrompt(PasskeyPrompt&&) = delete;
    PasskeyPrompt& operator=(PasskeyPrompt&&) = delete;

    /// Both return at once, and the game goes on below. Only when nothing is open.
    void Create(HWND _window, NewPasskey _wanted);
    void SignIn(HWND _window, std::string _domain, std::string _clientData);
    [[nodiscard]] bool IsOpen() const noexcept
    {
      return m_result.valid();
    }
    /// How it ended, once. Nothing as long as it is open.
    [[nodiscard]] std::optional<Result> Take();

  private:
    template <typename Fn> void Open(Fn _ask);

    GUID m_cancelId{};
    bool m_canCancel = false;
    std::future<Result> m_result; // Last, because it waits for the thread that uses the others.
  };

} // namespace Neuron
