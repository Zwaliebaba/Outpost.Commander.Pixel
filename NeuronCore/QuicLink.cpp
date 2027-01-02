#include "pch.h"

#include "NeuronCore.h"

#include <wincrypt.h>

#include <msquic.h>

#include "Debug.h"
#include "MessageFrames.h"
#include "QuicLink.h"

#include <atomic>
#include <chrono>
#include <deque>
#include <format>
#include <mutex>
#include <semaphore>
#include <stdexcept>
#include <utility>

namespace Neuron
{
  namespace
  {
    constexpr std::size_t MAX_WAITING_MESSAGES = 256; // Whoever sends more than anybody reads loses the oldest.
    constexpr std::string_view PROTOCOL = "outpost-battle-3";

    QUIC_BUFFER ProtocolBuffer() noexcept
    {
      // MsQuic takes the name of the protocol as bytes that it does not change.
      static std::array<std::uint8_t, PROTOCOL.size()> g_bytes = []
      {
        std::array<std::uint8_t, PROTOCOL.size()> copy{};
        std::ranges::copy(PROTOCOL, copy.begin());
        return copy;
      }();
      return {static_cast<std::uint32_t>(g_bytes.size()), g_bytes.data()};
    }

    void ThrowIfFailed(HRESULT _result, std::string_view _what)
    {
      if (FAILED(_result))
      {
        throw std::runtime_error(std::format("{} (0x{:08X}).", _what, static_cast<std::uint32_t>(_result)));
      }
    }

    /// MsQuic itself. It is loaded when somebody first plays over a network, so that the game also starts where it is missing.
    class QuicLibrary
    {
    public:
      static const QuicLibrary& Instance()
      {
        static QuicLibrary g_library; // Safe to ask for from any thread; C++ makes it once.
        return g_library;
      }

      QuicLibrary(const QuicLibrary&) = delete;
      QuicLibrary& operator=(const QuicLibrary&) = delete;
      QuicLibrary(QuicLibrary&&) = delete;
      QuicLibrary& operator=(QuicLibrary&&) = delete;

      [[nodiscard]] const QUIC_API_TABLE& Api() const noexcept
      {
        return *m_api;
      }

      [[nodiscard]] HQUIC Registration() const noexcept
      {
        return m_registration;
      }

    private:
      QuicLibrary()
      {
        const HMODULE module = LoadLibraryW(L"msquic.dll");
        if (module == nullptr)
        {
          throw std::runtime_error("msquic.dll is missing beside the game.");
        }
        const auto open = reinterpret_cast<decltype(&MsQuicOpenVersion)>(GetProcAddress(module, "MsQuicOpenVersion"));
        if (open == nullptr)
        {
          throw std::runtime_error("msquic.dll is not the right one.");
        }
        const void* api = nullptr;
        ThrowIfFailed(open(QUIC_API_VERSION_2, &api), "This Windows has no QUIC. It needs Windows 11 or Windows Server 2022");
        m_api = static_cast<const QUIC_API_TABLE*>(api);
        constexpr QUIC_REGISTRATION_CONFIG CONFIG{.AppName = "OutpostCommander", .ExecutionProfile = QUIC_EXECUTION_PROFILE_LOW_LATENCY};
        ThrowIfFailed(m_api->RegistrationOpen(&CONFIG, &m_registration), "QUIC did not start");
      }

      // Never closed: closing waits for every connection, and Windows takes everything back when the game ends.
      ~QuicLibrary() = default;

      const QUIC_API_TABLE* m_api = nullptr;
      HQUIC m_registration = nullptr;
    };

    /// The protocol, its times and its certificate.
    class QuicConfiguration
    {
    public:
      /// The client opens the one stream, so only the server accepts any.
      explicit QuicConfiguration(const QUIC_CREDENTIAL_CONFIG& _credential, std::uint16_t _acceptedStreamCount)
        : m_api(QuicLibrary::Instance().Api())
      {
        constexpr std::uint64_t GONE_AFTER_MILLISECONDS = 5000;
        constexpr std::uint32_t KEEP_ALIVE_MILLISECONDS = 1000;
        QUIC_SETTINGS settings{};
        settings.IdleTimeoutMs = GONE_AFTER_MILLISECONDS;
        settings.IsSet.IdleTimeoutMs = 1;
        settings.HandshakeIdleTimeoutMs = GONE_AFTER_MILLISECONDS;
        settings.IsSet.HandshakeIdleTimeoutMs = 1;
        settings.KeepAliveIntervalMs = KEEP_ALIVE_MILLISECONDS;
        settings.IsSet.KeepAliveIntervalMs = 1;
        settings.DatagramReceiveEnabled = 1;
        settings.IsSet.DatagramReceiveEnabled = 1;
        settings.PeerBidiStreamCount = _acceptedStreamCount;
        settings.IsSet.PeerBidiStreamCount = 1;
        settings.SendBufferingEnabled = 0;
        settings.IsSet.SendBufferingEnabled = 1;
        const QUIC_BUFFER protocol = ProtocolBuffer();
        ThrowIfFailed(
          m_api.ConfigurationOpen(QuicLibrary::Instance().Registration(), &protocol, 1, &settings, sizeof(settings), nullptr, &m_handle),
          "QUIC did not accept its settings");
        const HRESULT loaded = m_api.ConfigurationLoadCredential(m_handle, &_credential);
        if (FAILED(loaded))
        {
          m_api.ConfigurationClose(m_handle);
          ThrowIfFailed(loaded, "QUIC did not accept the certificate. It needs Windows 11 or Windows Server 2022");
        }
      }

      ~QuicConfiguration()
      {
        m_api.ConfigurationClose(m_handle);
      }

      QuicConfiguration(const QuicConfiguration&) = delete;
      QuicConfiguration& operator=(const QuicConfiguration&) = delete;
      QuicConfiguration(QuicConfiguration&&) = delete;
      QuicConfiguration& operator=(QuicConfiguration&&) = delete;

      [[nodiscard]] HQUIC Handle() const noexcept
      {
        return m_handle;
      }

    private:
      const QUIC_API_TABLE& m_api;
      HQUIC m_handle = nullptr;
    };

    /// The mark of whoever has this certificate. The key in it stays when the certificate is made again.
    Digest MarkOf(const CERT_CONTEXT& _certificate)
    {
      const CRYPT_BIT_BLOB& key = _certificate.pCertInfo->SubjectPublicKeyInfo.PublicKey;
      return HashOf(std::as_bytes(std::span(key.pbData, key.cbData)));
    }

    /// A certificate that this computer makes for itself. QUIC does not work without one, and its key is who the server is.
    class OwnCertificate
    {
    public:
      OwnCertificate()
      {
        // Windows does the encryption in another process, so the key has to be stored, under this name and for this user only.
        constexpr auto KEY_NAME = L"OutpostCommanderServer";
        constexpr DWORD KEY_BITS = 2048;
        NCRYPT_PROV_HANDLE provider = 0;
        ThrowIfFailed(NCryptOpenStorageProvider(&provider, MS_KEY_STORAGE_PROVIDER, 0), "Windows gave no place for a key");
        NCRYPT_KEY_HANDLE key = 0;
        HRESULT result = NCryptOpenKey(provider, &key, KEY_NAME, 0, NCRYPT_SILENT_FLAG);
        if (FAILED(result))
        {
          result = NCryptCreatePersistedKey(provider, &key, BCRYPT_RSA_ALGORITHM, KEY_NAME, 0, 0);
          if (SUCCEEDED(result))
          {
            DWORD bits = KEY_BITS;
            result = NCryptSetProperty(key, NCRYPT_LENGTH_PROPERTY, reinterpret_cast<BYTE*>(&bits), sizeof(bits), NCRYPT_SILENT_FLAG);
            result = SUCCEEDED(result) ? NCryptFinalizeKey(key, NCRYPT_SILENT_FLAG) : result;
          }
        }
        if (SUCCEEDED(result))
        {
          Create(key);
          NCryptFreeObject(key);
        }
        NCryptFreeObject(provider);
        ThrowIfFailed(result, "Windows did not make a key");
        if (m_certificate == nullptr)
        {
          throw std::runtime_error("Windows did not make a certificate.");
        }
      }

      ~OwnCertificate()
      {
        CertFreeCertificateContext(m_certificate);
      }

      OwnCertificate(const OwnCertificate&) = delete;
      OwnCertificate& operator=(const OwnCertificate&) = delete;
      OwnCertificate(OwnCertificate&&) = delete;
      OwnCertificate& operator=(OwnCertificate&&) = delete;

      [[nodiscard]] QUIC_CERTIFICATE* Context() const noexcept
      {
        return const_cast<CERT_CONTEXT*>(m_certificate); // MsQuic only reads it, but its interface does not say so.
      }

    private:
      void Create(NCRYPT_KEY_HANDLE _key)
      {
        std::array<BYTE, 256> name{};
        auto nameBytes = static_cast<DWORD>(name.size());
        if (CertStrToNameW(X509_ASN_ENCODING, L"CN=OutpostCommander", CERT_X500_NAME_STR, nullptr, name.data(), &nameBytes, nullptr) ==
            FALSE)
        {
          return;
        }
        CERT_NAME_BLOB subject{.cbData = nameBytes, .pbData = name.data()};
        std::array<char, sizeof(szOID_RSA_SHA256RSA)> algorithmName{};
        std::ranges::copy(szOID_RSA_SHA256RSA, algorithmName.begin());
        CRYPT_ALGORITHM_IDENTIFIER algorithm{};
        algorithm.pszObjId = algorithmName.data();
        m_certificate = CertCreateSelfSignCertificate(_key, &subject, 0, nullptr, &algorithm, nullptr, nullptr, nullptr);
      }

      PCCERT_CONTEXT m_certificate = nullptr;
    };
  } // namespace

  struct QuicLink::State
  {
    /// Bytes that must stay where they are until MsQuic has sent them.
    struct Outgoing
    {
      std::vector<std::uint8_t> bytes;
      QUIC_BUFFER buffer{};
    };

    static std::unique_ptr<Outgoing> Pack(std::span<const std::byte> _bytes)
    {
      auto outgoing = std::make_unique<Outgoing>();
      outgoing->bytes.resize(_bytes.size());
      std::ranges::transform(_bytes, outgoing->bytes.begin(), [](std::byte _byte) { return std::to_integer<std::uint8_t>(_byte); });
      outgoing->buffer = {static_cast<std::uint32_t>(outgoing->bytes.size()), outgoing->bytes.data()};
      return outgoing;
    }

    const QUIC_API_TABLE* api = nullptr;
    std::shared_ptr<const QuicConfiguration> configuration;
    HQUIC connection = nullptr;
    bool isClient = false;
    mutable std::mutex mutex;
    std::deque<std::vector<std::byte>> incoming;
    HQUIC stream = nullptr;                          // For what must arrive. Closed only together with the connection.
    std::vector<std::unique_ptr<Outgoing>> unsent;   // From before there was a stream.
    std::vector<std::unique_ptr<Outgoing>> underway; // Until MsQuic has given the bytes back.
    MessageFrames frames;
    std::optional<Digest> wantedMark;  // Set before the connection starts.
    std::optional<Digest> mark;        // Of the server that answered.
    std::atomic<bool> isOther = false; // It was not the one that is wanted.
    std::atomic<bool> isConnected = false;
    std::atomic<bool> isClosed = false;
    std::atomic<std::uint32_t> endCode = 0;
    std::binary_semaphore shutDown{0}; // Free once MsQuic is completely done with the connection.

    /// Tells the other side that this one leaves. Closing at once would throw that message away, and the other side would only notice when
    /// it has heard nothing for a while.
    void SayGoodbye()
    {
      constexpr std::chrono::milliseconds LONGEST_WAIT(250);
      api->ConnectionShutdown(connection, QUIC_CONNECTION_SHUTDOWN_FLAG_NONE, 0);
      [[maybe_unused]] const bool isHeard = shutDown.try_acquire_for(LONGEST_WAIT);
    }

    void Keep(const QUIC_BUFFER& _buffer)
    {
      const std::span<const std::byte> bytes = std::as_bytes(std::span(_buffer.Buffer, _buffer.Length));
      if (bytes.size() > MAX_MESSAGE_BYTES)
      {
        DebugTrace("Network: a message of {} bytes is too long, and is dropped.\n", bytes.size());
        return;
      }
      const std::scoped_lock lock(mutex);
      if (incoming.size() >= MAX_WAITING_MESSAGES)
      {
        incoming.pop_front();
      }
      incoming.emplace_back(bytes.begin(), bytes.end());
    }

    /// Ends a connection on which something cannot be right anymore.
    void GiveUp(std::string_view _why)
    {
      DebugTrace("Network: a connection is given up: {}\n", _why);
      isClosed = true;
      api->ConnectionShutdown(connection, QUIC_CONNECTION_SHUTDOWN_FLAG_NONE, 0);
    }

    /// Hands the bytes to MsQuic. Only with the lock, so that they leave in the order in which they were sent.
    void Post(std::unique_ptr<Outgoing> _outgoing)
    {
      Outgoing* bytes = _outgoing.get();
      underway.push_back(std::move(_outgoing));
      const HRESULT result = api->StreamSend(stream, &bytes->buffer, 1, QUIC_SEND_FLAG_NONE, bytes);
      if (FAILED(result))
      {
        // Nothing may be missing in between, so this is the end. It fails when the connection is ending already.
        underway.pop_back();
        DebugTrace("Network: a message that must arrive was not sent (0x{:08X}).\n", static_cast<std::uint32_t>(result));
        isClosed = true;
      }
    }

    /// From here on messages can be sent surely.
    void Use(HQUIC _stream)
    {
      const std::scoped_lock lock(mutex);
      stream = _stream;
      for (std::unique_ptr<Outgoing>& waiting : std::exchange(unsent, {}))
      {
        Post(std::move(waiting));
      }
    }

    /// The client opens the stream as soon as the server has answered.
    void OpenStream()
    {
      HQUIC opened = nullptr;
      if (FAILED(api->StreamOpen(connection, QUIC_STREAM_OPEN_FLAG_NONE, &HandleStreamEvent, this, &opened)))
      {
        GiveUp("QUIC opened no stream.");
        return;
      }
      if (FAILED(api->StreamStart(opened, QUIC_STREAM_START_FLAG_NONE)))
      {
        api->StreamClose(opened);
        GiveUp("QUIC started no stream.");
        return;
      }
      Use(opened);
    }

    static QUIC_STATUS QUIC_API HandleStreamEvent(HQUIC /*_stream*/, void* _context, QUIC_STREAM_EVENT* _event) noexcept
    {
      State& state = *static_cast<State*>(_context);
      try
      {
        state.HandleStream(*_event);
      }
      catch (const std::exception& error)
      {
        // What arrived is lost, and on a stream nothing may be. So the connection ends, and no exception reaches MsQuic.
        DebugTrace("Network: an event of a stream failed: {}\n", error.what());
        state.isClosed = true;
        state.api->ConnectionShutdown(state.connection, QUIC_CONNECTION_SHUTDOWN_FLAG_NONE, 0);
      }
      return QUIC_STATUS_SUCCESS;
    }

    void HandleStream(const QUIC_STREAM_EVENT& _event)
    {
      switch (_event.Type)
      {
      case QUIC_STREAM_EVENT_RECEIVE:
        for (const QUIC_BUFFER& buffer : std::span(_event.RECEIVE.Buffers, _event.RECEIVE.BufferCount))
        {
          bool isRight = false;
          {
            const std::scoped_lock lock(mutex);
            isRight = frames.Add(std::as_bytes(std::span(buffer.Buffer, buffer.Length)));
          }
          if (!isRight)
          {
            GiveUp("what arrived on the stream makes no sense.");
            break;
          }
        }
        break;
      case QUIC_STREAM_EVENT_SEND_COMPLETE:
      {
        const std::scoped_lock lock(mutex);
        std::erase_if(underway, [&](const std::unique_ptr<Outgoing>& _sent) { return _sent.get() == _event.SEND_COMPLETE.ClientContext; });
        break;
      }
      case QUIC_STREAM_EVENT_PEER_SEND_SHUTDOWN:
      case QUIC_STREAM_EVENT_PEER_SEND_ABORTED:
      case QUIC_STREAM_EVENT_PEER_RECEIVE_ABORTED:
        GiveUp("the other side closed the stream.");
        break;
      default:
        break;
      }
    }

    static QUIC_STATUS QUIC_API HandleEvent(HQUIC /*_connection*/, void* _context, QUIC_CONNECTION_EVENT* _event) noexcept
    {
      try
      {
        return static_cast<State*>(_context)->Handle(*_event);
      }
      catch (const std::exception& error)
      {
        DebugTrace("Network: an event of a connection failed: {}\n", error.what());
        return QUIC_STATUS_OUT_OF_MEMORY; // An exception must not reach MsQuic. What was arriving is lost, as any message may be.
      }
    }

    /// Returns whether the client goes on. Otherwise MsQuic ends the connection before anything was sent over it.
    bool Accepts(const CERT_CONTEXT& _certificate)
    {
      const Digest found = MarkOf(_certificate);
      isOther = wantedMark.has_value() && *wantedMark != found;
      const std::scoped_lock lock(mutex);
      mark = found;
      return !isOther;
    }

    QUIC_STATUS Handle(QUIC_CONNECTION_EVENT& _event)
    {
      switch (_event.Type)
      {
      case QUIC_CONNECTION_EVENT_PEER_CERTIFICATE_RECEIVED:
        return _event.PEER_CERTIFICATE_RECEIVED.Certificate != nullptr &&
                   Accepts(*reinterpret_cast<const CERT_CONTEXT*>(_event.PEER_CERTIFICATE_RECEIVED.Certificate))
                 ? QUIC_STATUS_SUCCESS
                 : QUIC_STATUS_BAD_CERTIFICATE;
      case QUIC_CONNECTION_EVENT_CONNECTED:
        if (isClient)
        {
          OpenStream();
        }
        isConnected = true;
        break;
      case QUIC_CONNECTION_EVENT_PEER_STREAM_STARTED:
        api->SetCallbackHandler(_event.PEER_STREAM_STARTED.Stream, reinterpret_cast<void*>(&HandleStreamEvent), this);
        Use(_event.PEER_STREAM_STARTED.Stream); // There is never a second one: the settings allow one, and it ends with the connection.
        break;
      case QUIC_CONNECTION_EVENT_SHUTDOWN_INITIATED_BY_TRANSPORT:
        endCode = static_cast<std::uint32_t>(_event.SHUTDOWN_INITIATED_BY_TRANSPORT.Status);
        isClosed = true;
        break;
      case QUIC_CONNECTION_EVENT_SHUTDOWN_INITIATED_BY_PEER:
        isClosed = true;
        break;
      case QUIC_CONNECTION_EVENT_SHUTDOWN_COMPLETE:
        isClosed = true;
        shutDown.release();
        break;
      case QUIC_CONNECTION_EVENT_DATAGRAM_RECEIVED:
        Keep(*_event.DATAGRAM_RECEIVED.Buffer);
        break;
      case QUIC_CONNECTION_EVENT_DATAGRAM_SEND_STATE_CHANGED:
        if (QUIC_DATAGRAM_SEND_STATE_IS_FINAL(_event.DATAGRAM_SEND_STATE_CHANGED.State))
        {
          delete static_cast<Outgoing*>(_event.DATAGRAM_SEND_STATE_CHANGED.ClientContext);
          _event.DATAGRAM_SEND_STATE_CHANGED.ClientContext = nullptr;
        }
        break;
      default:
        break;
      }
      return QUIC_STATUS_SUCCESS;
    }
  };

  QuicLink::QuicLink(std::shared_ptr<State> _state) noexcept
    : m_state(std::move(_state))
  {
  }

  QuicLink::~QuicLink()
  {
    if (m_state->connection == nullptr)
    {
      return; // It never came to a connection.
    }
    m_state->SayGoodbye();
    if (m_state->stream != nullptr)
    {
      m_state->api->StreamClose(m_state->stream);
    }
    m_state->api->ConnectionClose(m_state->connection); // Waits until the last callback is over, so nothing uses the state after this.
  }

  std::unique_ptr<QuicLink> QuicLink::Connect(const std::string& _address, std::uint16_t _port, const std::optional<Digest>& _mark)
  {
    const QuicLibrary& library = QuicLibrary::Instance();
    QUIC_CREDENTIAL_CONFIG credential{};
    credential.Type = QUIC_CREDENTIAL_TYPE_NONE;
    // Windows would look for somebody who vouches for the certificate, and there is nobody. State::Accepts looks at it instead.
    credential.Flags =
      QUIC_CREDENTIAL_FLAG_CLIENT | QUIC_CREDENTIAL_FLAG_NO_CERTIFICATE_VALIDATION | QUIC_CREDENTIAL_FLAG_INDICATE_CERTIFICATE_RECEIVED;
    auto state = std::make_shared<State>();
    state->api = &library.Api();
    state->isClient = true;
    state->wantedMark = _mark;
    state->configuration = std::make_shared<const QuicConfiguration>(credential, std::uint16_t{0});
    auto link = std::make_unique<QuicLink>(state); // From here on it cleans up by itself.
    ThrowIfFailed(library.Api().ConnectionOpen(library.Registration(), &State::HandleEvent, state.get(), &state->connection),
                  "QUIC did not open a connection");
    ThrowIfFailed(
      library.Api().ConnectionStart(state->connection, state->configuration->Handle(), QUIC_ADDRESS_FAMILY_UNSPEC, _address.c_str(), _port),
      "That address cannot be reached");
    return link;
  }

  void QuicLink::Send(std::span<const std::byte> _message)
  {
    DEBUG_ASSERT_TEXT(_message.size() <= MAX_MESSAGE_BYTES, "The other side drops a message of {} bytes.", _message.size());
    if (!IsConnected() || !IsOpen())
    {
      return;
    }
    std::unique_ptr<State::Outgoing> outgoing = State::Pack(_message);
    const HRESULT result = m_state->api->DatagramSend(m_state->connection, &outgoing->buffer, 1, QUIC_SEND_FLAG_NONE, outgoing.get());
    if (SUCCEEDED(result))
    {
      // The callback deletes it. It also comes when the connection ends before it was sent.
      [[maybe_unused]] const State::Outgoing* sent = outgoing.release();
    }
    else
    {
      DebugTrace("Network: a message was not sent (0x{:08X}).\n", static_cast<std::uint32_t>(result));
    }
  }

  bool QuicLink::Receive(std::vector<std::byte>& _message)
  {
    const std::scoped_lock lock(m_state->mutex);
    if (m_state->incoming.empty())
    {
      return false;
    }
    _message = std::move(m_state->incoming.front());
    m_state->incoming.pop_front();
    return true;
  }

  void QuicLink::SendSurely(std::span<const std::byte> _message)
  {
    if (!IsOpen())
    {
      return;
    }
    std::unique_ptr<State::Outgoing> outgoing = State::Pack(MessageFrames::Wrap(_message));
    const std::scoped_lock lock(m_state->mutex);
    if (m_state->stream == nullptr)
    {
      m_state->unsent.push_back(std::move(outgoing));
      return;
    }
    m_state->Post(std::move(outgoing));
  }

  bool QuicLink::ReceiveSure(std::vector<std::byte>& _message)
  {
    const std::scoped_lock lock(m_state->mutex);
    return m_state->frames.Take(_message);
  }

  bool QuicLink::IsOpen() const
  {
    return !m_state->isClosed;
  }

  bool QuicLink::IsConnected() const
  {
    return m_state->isConnected;
  }

  std::uint32_t QuicLink::EndCode() const
  {
    return m_state->endCode;
  }

  std::optional<Digest> QuicLink::ServerMark() const
  {
    const std::scoped_lock lock(m_state->mutex);
    return m_state->mark;
  }

  bool QuicLink::IsOtherServer() const
  {
    return m_state->isOther;
  }

  struct QuicListener::State
  {
    const QUIC_API_TABLE* api = nullptr;
    OwnCertificate certificate;
    std::shared_ptr<const QuicConfiguration> configuration;
    HQUIC listener = nullptr;
    std::mutex mutex;
    std::vector<std::unique_ptr<QuicLink>> arrivals;

    static QUIC_STATUS QUIC_API HandleEvent(HQUIC /*_listener*/, void* _context, QUIC_LISTENER_EVENT* _event) noexcept
    {
      if (_event->Type != QUIC_LISTENER_EVENT_NEW_CONNECTION)
      {
        return QUIC_STATUS_SUCCESS;
      }
      try
      {
        return static_cast<State*>(_context)->Welcome(_event->NEW_CONNECTION.Connection);
      }
      catch (const std::exception& error)
      {
        DebugTrace("Network: nobody could be welcomed: {}\n", error.what());
        return QUIC_STATUS_OUT_OF_MEMORY; // An exception must not reach MsQuic.
      }
    }

    /// When this fails, MsQuic closes the connection itself. So the link gets the connection only when nothing can fail anymore.
    QUIC_STATUS Welcome(HQUIC _connection)
    {
      constexpr std::size_t MAX_ARRIVALS = 16;
      const std::scoped_lock lock(mutex);
      if (arrivals.size() >= MAX_ARRIVALS)
      {
        return QUIC_STATUS_CONNECTION_REFUSED;
      }
      auto link = std::make_shared<QuicLink::State>();
      link->api = api;
      link->configuration = configuration;
      arrivals.reserve(MAX_ARRIVALS);
      auto arrival = std::make_unique<QuicLink>(link);
      const HRESULT result = api->ConnectionSetConfiguration(_connection, configuration->Handle());
      if (FAILED(result))
      {
        return result;
      }
      link->connection = _connection;
      api->SetCallbackHandler(_connection, reinterpret_cast<void*>(&QuicLink::State::HandleEvent), link.get());
      arrivals.push_back(std::move(arrival));
      return QUIC_STATUS_SUCCESS;
    }
  };

  QuicListener::QuicListener(std::uint16_t _port)
    : m_state(std::make_unique<State>())
  {
    const QuicLibrary& library = QuicLibrary::Instance();
    const QUIC_API_TABLE& api = library.Api();
    m_state->api = &api;
    QUIC_CREDENTIAL_CONFIG credential{};
    credential.Type = QUIC_CREDENTIAL_TYPE_CERTIFICATE_CONTEXT;
    credential.CertificateContext = m_state->certificate.Context();
    m_state->configuration = std::make_shared<const QuicConfiguration>(credential, std::uint16_t{1});
    ThrowIfFailed(api.ListenerOpen(library.Registration(), &State::HandleEvent, m_state.get(), &m_state->listener), "QUIC did not listen");
    QUIC_ADDR address{};
    QuicAddrSetFamily(&address, QUIC_ADDRESS_FAMILY_UNSPEC);
    QuicAddrSetPort(&address, _port);
    const QUIC_BUFFER protocol = ProtocolBuffer();
    const HRESULT result = api.ListenerStart(m_state->listener, &protocol, 1, &address);
    if (FAILED(result))
    {
      api.ListenerClose(m_state->listener);
      ThrowIfFailed(result, "This computer cannot be the server. Perhaps another copy of the game is one already");
    }
  }

  QuicListener::~QuicListener()
  {
    m_state->api->ListenerClose(m_state->listener);
  }

  Digest QuicListener::Mark() const
  {
    return MarkOf(*reinterpret_cast<const CERT_CONTEXT*>(m_state->certificate.Context()));
  }

  std::unique_ptr<QuicLink> QuicListener::Accept()
  {
    const std::scoped_lock lock(m_state->mutex);
    if (m_state->arrivals.empty())
    {
      return nullptr;
    }
    std::unique_ptr<QuicLink> link = std::move(m_state->arrivals.front());
    m_state->arrivals.erase(m_state->arrivals.begin());
    return link;
  }
} // namespace Neuron
