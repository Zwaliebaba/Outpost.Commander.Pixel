#pragma once

#include "Link.h"
#include "Secret.h"

#include <cstdint>
#include <memory>
#include <optional>
#include <string>

namespace Neuron
{

  /// Who says nothing for so long is gone, and the connection ends.
  inline constexpr std::uint32_t GONE_AFTER_MILLISECONDS = 5000;

  /// A connection to another computer, encrypted. Plain messages travel as QUIC datagrams, which are never sent again when they are lost,
  /// because a newer one is already on its way. Those that must arrive go over one QUIC stream beside them, which the client opens.
  class QuicLink : public Link
  {
  public:
    struct State; // What MsQuic needs to know. Its callbacks come from its own threads.

    explicit QuicLink(std::shared_ptr<State> _state) noexcept;
    ~QuicLink() override;
    QuicLink(const QuicLink&) = delete;
    QuicLink& operator=(const QuicLink&) = delete;
    QuicLink(QuicLink&&) = delete;
    QuicLink& operator=(QuicLink&&) = delete;

    /// Starts to connect and returns at once. IsOpen turns false when it fails. Throws when this computer has no QUIC.
    ///
    /// A server makes its certificate itself, so nobody vouches for it. What counts is its mark. With a mark, only the server that has it is
    /// accepted. Without one, any server is, and whoever asks has to remember its mark for the next time.
    [[nodiscard]] static std::unique_ptr<QuicLink> Connect(const std::string& _address, std::uint16_t _port,
                                                           const std::optional<Digest>& _mark = std::nullopt);

    void Send(std::span<const std::byte> _message) override;
    [[nodiscard]] bool Receive(std::vector<std::byte>& _message) override;
    /// What is sent before the other side has answered waits until then.
    void SendSurely(std::span<const std::byte> _message) override;
    [[nodiscard]] bool ReceiveSure(std::vector<std::byte>& _message) override;
    [[nodiscard]] bool IsOpen() const override;
    /// True once the other side has answered.
    [[nodiscard]] bool IsConnected() const;
    /// Why the connection ended, as MsQuic says it. 0 as long as it goes on, and when the other side ended it.
    [[nodiscard]] std::uint32_t EndCode() const;
    /// Who the server is: the hash of the public key that its certificate proves. Nothing until it has answered, and on the side of the
    /// server.
    [[nodiscard]] std::optional<Digest> ServerMark() const;
    /// The server that answered is not the one that was asked for, and heard nothing.
    [[nodiscard]] bool IsOtherServer() const;

  private:
    std::shared_ptr<State> m_state;
  };

  /// Waits for others to connect to this computer.
  class QuicListener
  {
  public:
    /// Throws when it cannot listen, for example because another copy of the game already does.
    explicit QuicListener(std::uint16_t _port);
    ~QuicListener();
    QuicListener(const QuicListener&) = delete;
    QuicListener& operator=(const QuicListener&) = delete;
    QuicListener(QuicListener&&) = delete;
    QuicListener& operator=(QuicListener&&) = delete;

    /// The next one that connected, or null.
    [[nodiscard]] std::unique_ptr<QuicLink> Accept();
    /// By which others know this server. It stays the same for one user of a computer.
    [[nodiscard]] Digest Mark() const;

  private:
    struct State;
    std::unique_ptr<State> m_state;
  };

} // namespace Neuron
