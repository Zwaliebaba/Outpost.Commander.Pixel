#include "pch.h"

#include "PasskeyPrompt.h"

#include <webauthn.h>

#include <chrono>
#include <format>
#include <memory>
#include <utility>

namespace Neuron
{

  namespace
  {

    constexpr DWORD LONGEST_MILLISECONDS = 240'000; // To find the phone. The server waits a little longer.

    std::wstring Wide(std::string_view _text)
    {
      return {_text.begin(), _text.end()}; // A name and a domain have only letters that are the same in both.
    }

    /// The interfaces of Windows say that they change it, and only read.
    BYTE* ForWindows(std::span<const std::byte> _bytes) noexcept
    {
      return const_cast<BYTE*>(reinterpret_cast<const BYTE*>(_bytes.data()));
    }

    std::vector<std::byte> Copy(const BYTE* _bytes, DWORD _size)
    {
      const std::span<const std::byte> bytes = std::as_bytes(std::span(_bytes, _size));
      return {bytes.begin(), bytes.end()};
    }

    WEBAUTHN_CLIENT_DATA ClientDataOf(const std::string& _text) noexcept
    {
      return {.dwVersion = WEBAUTHN_CLIENT_DATA_CURRENT_VERSION,
              .cbClientDataJSON = static_cast<DWORD>(_text.size()),
              .pbClientDataJSON = ForWindows(std::as_bytes(std::span(_text))),
              .pwszHashAlgId = WEBAUTHN_HASH_ALGORITHM_SHA_256};
    }

    PasskeyPrompt::Result Failure(PasskeyUse _use, HRESULT _result)
    {
      PasskeyPrompt::Result result{.use = _use, .outcome = PasskeyPrompt::Outcome::Failed, .signature = {}, .problem = {}};
      if (_result == NTE_USER_CANCELLED || _result == HRESULT_FROM_WIN32(ERROR_CANCELLED) || _result == HRESULT_FROM_WIN32(ERROR_TIMEOUT))
      {
        result.outcome = PasskeyPrompt::Outcome::Canceled;
      }
      else if (_result == NTE_EXISTS)
      {
        result.outcome = PasskeyPrompt::Outcome::AlreadyThere;
      }
      const std::wstring_view name = WebAuthNGetErrorName(_result);
      std::string letters;
      std::ranges::transform(name, std::back_inserter(letters), [](wchar_t _letter) { return static_cast<char>(_letter); });
      result.problem = std::format("{} (0x{:08X})", letters, static_cast<std::uint32_t>(_result));
      return result;
    }

    PasskeyPrompt::Result AskToCreate(HWND _window, const PasskeyPrompt::NewPasskey& _wanted, GUID* _cancelId)
    {
      const std::wstring domain = Wide(_wanted.domain);
      const std::wstring application = Wide(_wanted.application);
      const std::wstring user = Wide(_wanted.user);
      // A device keeps one passkey for each domain and number. A new number every time, so that no server can have another one's replaced.
      const Digest number = RandomSecret();
      const WEBAUTHN_RP_ENTITY_INFORMATION site{.dwVersion = WEBAUTHN_RP_ENTITY_INFORMATION_CURRENT_VERSION,
                                                .pwszId = domain.c_str(),
                                                .pwszName = application.c_str(),
                                                .pwszIcon = nullptr};
      const WEBAUTHN_USER_ENTITY_INFORMATION owner{.dwVersion = WEBAUTHN_USER_ENTITY_INFORMATION_CURRENT_VERSION,
                                                   .cbId = static_cast<DWORD>(number.size()),
                                                   .pbId = ForWindows(number),
                                                   .pwszName = user.c_str(),
                                                   .pwszIcon = nullptr,
                                                   .pwszDisplayName = user.c_str()};
      // Windows Hello makes RS256 on some computers, and everything else makes ES256.
      std::array<WEBAUTHN_COSE_CREDENTIAL_PARAMETER, 2> kinds{{{.dwVersion = WEBAUTHN_COSE_CREDENTIAL_PARAMETER_CURRENT_VERSION,
                                                                .pwszCredentialType = WEBAUTHN_CREDENTIAL_TYPE_PUBLIC_KEY,
                                                                .lAlg = WEBAUTHN_COSE_ALGORITHM_ECDSA_P256_WITH_SHA256},
                                                               {.dwVersion = WEBAUTHN_COSE_CREDENTIAL_PARAMETER_CURRENT_VERSION,
                                                                .pwszCredentialType = WEBAUTHN_CREDENTIAL_TYPE_PUBLIC_KEY,
                                                                .lAlg = WEBAUTHN_COSE_ALGORITHM_RSASSA_PKCS1_V1_5_WITH_SHA256}}};
      const WEBAUTHN_COSE_CREDENTIAL_PARAMETERS allowed{.cCredentialParameters = static_cast<DWORD>(kinds.size()),
                                                        .pCredentialParameters = kinds.data()};
      const WEBAUTHN_CLIENT_DATA clientData = ClientDataOf(_wanted.clientData);

      std::vector<WEBAUTHN_CREDENTIAL_EX> known;
      std::ranges::transform(_wanted.knownIds, std::back_inserter(known),
                             [](const std::vector<std::byte>& _id)
                             {
                               return WEBAUTHN_CREDENTIAL_EX{.dwVersion = WEBAUTHN_CREDENTIAL_EX_CURRENT_VERSION,
                                                             .cbId = static_cast<DWORD>(_id.size()),
                                                             .pbId = ForWindows(_id),
                                                             .pwszCredentialType = WEBAUTHN_CREDENTIAL_TYPE_PUBLIC_KEY,
                                                             .dwTransports = 0};
                             });
      std::vector<WEBAUTHN_CREDENTIAL_EX*> places;
      std::ranges::transform(known, std::back_inserter(places), [](WEBAUTHN_CREDENTIAL_EX& _one) { return &_one; });
      WEBAUTHN_CREDENTIAL_LIST excluded{.cCredentials = static_cast<DWORD>(places.size()), .ppCredentials = places.data()};

      WEBAUTHN_AUTHENTICATOR_MAKE_CREDENTIAL_OPTIONS options{};
      options.dwVersion = WEBAUTHN_AUTHENTICATOR_MAKE_CREDENTIAL_OPTIONS_VERSION_3; // The first one that every Windows 11 knows.
      options.dwTimeoutMilliseconds = LONGEST_MILLISECONDS;
      options.dwAuthenticatorAttachment = WEBAUTHN_AUTHENTICATOR_ATTACHMENT_ANY;
      options.bRequireResidentKey = TRUE; // Or a new computer would have to know which passkey to ask for.
      options.dwUserVerificationRequirement = WEBAUTHN_USER_VERIFICATION_REQUIREMENT_REQUIRED;
      options.dwAttestationConveyancePreference =
        WEBAUTHN_ATTESTATION_CONVEYANCE_PREFERENCE_NONE; // Which device it is, is nobody's business.
      options.pCancellationId = _cancelId;
      options.pExcludeCredentialList = known.empty() ? nullptr : &excluded;

      WEBAUTHN_CREDENTIAL_ATTESTATION* made = nullptr;
      const HRESULT result = WebAuthNAuthenticatorMakeCredential(_window, &site, &owner, &allowed, &clientData, &options, &made);
      if (FAILED(result) || made == nullptr)
      {
        return Failure(PasskeyUse::Create, FAILED(result) ? result : E_POINTER);
      }
      const std::unique_ptr<WEBAUTHN_CREDENTIAL_ATTESTATION, decltype(&WebAuthNFreeCredentialAttestation)> owned(
        made, &WebAuthNFreeCredentialAttestation);
      return {.use = PasskeyUse::Create,
              .outcome = PasskeyPrompt::Outcome::Done,
              .signature = {.id = Copy(made->pbCredentialId, made->cbCredentialId),
                            .authenticatorData = Copy(made->pbAuthenticatorData, made->cbAuthenticatorData),
                            .signature = {}},
              .problem = {}};
    }

    PasskeyPrompt::Result AskToSignIn(HWND _window, const std::string& _domain, const std::string& _text, GUID* _cancelId)
    {
      const std::wstring domain = Wide(_domain);
      const WEBAUTHN_CLIENT_DATA clientData = ClientDataOf(_text);
      WEBAUTHN_AUTHENTICATOR_GET_ASSERTION_OPTIONS options{};
      options.dwVersion = WEBAUTHN_AUTHENTICATOR_GET_ASSERTION_OPTIONS_VERSION_4;
      options.dwTimeoutMilliseconds = LONGEST_MILLISECONDS;
      options.dwAuthenticatorAttachment = WEBAUTHN_AUTHENTICATOR_ATTACHMENT_ANY;
      options.dwUserVerificationRequirement = WEBAUTHN_USER_VERIFICATION_REQUIREMENT_REQUIRED;
      options.pCancellationId = _cancelId;
      WEBAUTHN_ASSERTION* made = nullptr;
      const HRESULT result = WebAuthNAuthenticatorGetAssertion(_window, domain.c_str(), &clientData, &options, &made);
      if (FAILED(result) || made == nullptr)
      {
        return Failure(PasskeyUse::SignIn, FAILED(result) ? result : E_POINTER);
      }
      const std::unique_ptr<WEBAUTHN_ASSERTION, decltype(&WebAuthNFreeAssertion)> owned(made, &WebAuthNFreeAssertion);
      return {.use = PasskeyUse::SignIn,
              .outcome = PasskeyPrompt::Outcome::Done,
              .signature = {.id = Copy(made->Credential.pbId, made->Credential.cbId),
                            .authenticatorData = Copy(made->pbAuthenticatorData, made->cbAuthenticatorData),
                            .signature = Copy(made->pbSignature, made->cbSignature)},
              .problem = {}};
    }

  } // namespace

  PasskeyPrompt::~PasskeyPrompt()
  {
    if (IsOpen() && m_canCancel)
    {
      static_cast<void>(WebAuthNCancelCurrentOperation(&m_cancelId));
    }
  }

  template <typename Fn> void PasskeyPrompt::Open(Fn _ask)
  {
    ASSERT_TEXT(!IsOpen(), "Windows asks for a passkey already.");
    m_canCancel = SUCCEEDED(WebAuthNGetCancellationId(&m_cancelId));
    m_result = std::async(std::launch::async, std::move(_ask)); // Windows waits for the player in there.
  }

  void PasskeyPrompt::Create(HWND _window, NewPasskey _wanted)
  {
    Open([this, _window, wanted = std::move(_wanted)] { return AskToCreate(_window, wanted, m_canCancel ? &m_cancelId : nullptr); });
  }

  void PasskeyPrompt::SignIn(HWND _window, std::string _domain, std::string _clientData)
  {
    Open([this, _window, domain = std::move(_domain), text = std::move(_clientData)]
         { return AskToSignIn(_window, domain, text, m_canCancel ? &m_cancelId : nullptr); });
  }

  std::optional<PasskeyPrompt::Result> PasskeyPrompt::Take()
  {
    if (!IsOpen() || m_result.wait_for(std::chrono::seconds(0)) != std::future_status::ready)
    {
      return std::nullopt;
    }
    return m_result.get();
  }

} // namespace Neuron
