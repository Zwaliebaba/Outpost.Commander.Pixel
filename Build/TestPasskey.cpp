// A webauthn.dll for Build/CheckOwnServer.ps1, which compiles it itself. No machine can press a finger on something (ADR-036).
//
// It is in no project on purpose, so that no build of the game can contain it. It says yes to everything, so whoever has it beside
// their game has no passkey worth the name. Its one key is in a file beside it, so that a second game finds the passkey of the first.
#include <windows.h>

#include <bcrypt.h>
#include <webauthn.h>

#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <initializer_list>
#include <iterator>
#include <string>
#include <vector>

namespace
{

  using Bytes = std::vector<BYTE>;

  constexpr ULONG NUMBER_BYTES = 32;
  constexpr BYTE VERIFIED = 0x05;
  constexpr BYTE HAS_PASSKEY = 0x40;
  std::array<BYTE, NUMBER_BYTES> g_id{9, 8, 7, 6};
  // What the game gets is read at once, and one at a time. So it can stay here.
  Bytes g_data;
  Bytes g_signature;
  WEBAUTHN_CREDENTIAL_ATTESTATION g_made{};
  WEBAUTHN_ASSERTION g_signed{};

  std::filesystem::path KeyFile()
  {
    std::array<wchar_t, MAX_PATH> program{};
    GetModuleFileNameW(nullptr, program.data(), MAX_PATH);
    return std::filesystem::path(program.data()).replace_filename(L"test-passkey.bin");
  }

  Bytes HashOf(Bytes _text)
  {
    Bytes hash(NUMBER_BYTES);
    BCryptHash(BCRYPT_SHA256_ALG_HANDLE, nullptr, 0, _text.data(), static_cast<ULONG>(_text.size()), hash.data(), NUMBER_BYTES);
    return hash;
  }

  void Add(Bytes& _to, const Bytes& _bytes)
  {
    _to.insert(_to.end(), _bytes.begin(), _bytes.end());
  }

  /// The authenticator data begins with the hash of the domain, flags, and a counter that stays 0.
  Bytes Head(const wchar_t* _domain, BYTE _flags)
  {
    Bytes domain;
    std::ranges::transform(std::wstring(_domain), std::back_inserter(domain), [](wchar_t _letter) { return static_cast<BYTE>(_letter); });
    Bytes head = HashOf(domain);
    Add(head, {_flags, 0, 0, 0, 0});
    return head;
  }

} // namespace

// webauthn.h declares all of them, and TestPasskey.def names them for the linker.

HRESULT WINAPI WebAuthNGetCancellationId(GUID* _id)
{
  return CoCreateGuid(_id);
}

HRESULT WINAPI WebAuthNCancelCurrentOperation(const GUID* /*_id*/)
{
  return S_OK;
}

PCWSTR WINAPI WebAuthNGetErrorName(HRESULT /*_result*/)
{
  return L"TestPasskey";
}

HRESULT WINAPI WebAuthNAuthenticatorMakeCredential(HWND /*_window*/, PCWEBAUTHN_RP_ENTITY_INFORMATION _site,
                                                   PCWEBAUTHN_USER_ENTITY_INFORMATION /*_user*/,
                                                   PCWEBAUTHN_COSE_CREDENTIAL_PARAMETERS /*_kinds*/, PCWEBAUTHN_CLIENT_DATA /*_data*/,
                                                   PCWEBAUTHN_AUTHENTICATOR_MAKE_CREDENTIAL_OPTIONS /*_options*/,
                                                   PWEBAUTHN_CREDENTIAL_ATTESTATION* _made)
{
  BCRYPT_KEY_HANDLE key = nullptr;
  Bytes blob(sizeof(BCRYPT_ECCKEY_BLOB) + 3 * NUMBER_BYTES);
  ULONG size = 0;
  if (BCryptGenerateKeyPair(BCRYPT_ECDSA_P256_ALG_HANDLE, &key, 256, 0) < 0 || BCryptFinalizeKeyPair(key, 0) < 0 ||
      BCryptExportKey(key, nullptr, BCRYPT_ECCPRIVATE_BLOB, blob.data(), static_cast<ULONG>(blob.size()), &size, 0) < 0)
  {
    return E_FAIL;
  }
  BCryptDestroyKey(key);
  std::ofstream(KeyFile(), std::ios::binary).write(reinterpret_cast<const char*>(blob.data()), size);

  const auto numbers = blob.begin() + sizeof(BCRYPT_ECCKEY_BLOB);
  g_data = Head(_site->pwszId, VERIFIED | HAS_PASSKEY);
  g_data.insert(g_data.end(), 16, 0); // Which kind of device it is.
  Add(g_data, {0, NUMBER_BYTES});
  g_data.insert(g_data.end(), g_id.begin(), g_id.end());
  Add(g_data, {0xA5, 0x01, 0x02, 0x03, 0x26, 0x20, 0x01, 0x21, 0x58, NUMBER_BYTES}); // ES256, and then the two halves of the public key.
  g_data.insert(g_data.end(), numbers, numbers + NUMBER_BYTES);
  Add(g_data, {0x22, 0x58, NUMBER_BYTES});
  g_data.insert(g_data.end(), numbers + NUMBER_BYTES, numbers + 2 * NUMBER_BYTES);
  g_made.pbAuthenticatorData = g_data.data();
  g_made.cbAuthenticatorData = static_cast<DWORD>(g_data.size());
  g_made.pbCredentialId = g_id.data();
  g_made.cbCredentialId = NUMBER_BYTES;
  *_made = &g_made;
  return S_OK;
}

HRESULT WINAPI WebAuthNAuthenticatorGetAssertion(HWND /*_window*/, LPCWSTR _domain, PCWEBAUTHN_CLIENT_DATA _data,
                                                 PCWEBAUTHN_AUTHENTICATOR_GET_ASSERTION_OPTIONS /*_options*/, PWEBAUTHN_ASSERTION* _signed)
{
  std::ifstream file(KeyFile(), std::ios::binary);
  Bytes blob{std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
  BCRYPT_KEY_HANDLE key = nullptr;
  if (BCryptImportKeyPair(BCRYPT_ECDSA_P256_ALG_HANDLE, nullptr, BCRYPT_ECCPRIVATE_BLOB, &key, blob.data(), static_cast<ULONG>(blob.size()),
                          0) < 0)
  {
    return E_FAIL;
  }
  g_data = Head(_domain, VERIFIED);
  Bytes text = g_data;
  Add(text, HashOf(Bytes(_data->pbClientDataJSON, _data->pbClientDataJSON + _data->cbClientDataJSON)));
  Bytes hash = HashOf(text);
  Bytes both(2 * NUMBER_BYTES);
  ULONG size = 0;
  const NTSTATUS result = BCryptSignHash(key, nullptr, hash.data(), NUMBER_BYTES, both.data(), static_cast<ULONG>(both.size()), &size, 0);
  BCryptDestroyKey(key);
  if (result < 0)
  {
    return E_FAIL;
  }
  Bytes numbers; // As ASN.1 wants it: a zero in front only where the number would look negative, and no others.
  for (auto half = both.begin(); half != both.end(); half += NUMBER_BYTES)
  {
    auto first = std::find_if(half, half + NUMBER_BYTES - 1, [](BYTE _byte) { return _byte != 0; });
    Bytes number(first, half + NUMBER_BYTES);
    if (number.front() >= 0x80)
    {
      number.insert(number.begin(), BYTE{0});
    }
    Add(numbers, {0x02, static_cast<BYTE>(number.size())});
    Add(numbers, number);
  }
  g_signature = {0x30, static_cast<BYTE>(numbers.size())};
  Add(g_signature, numbers);
  g_signed.pbAuthenticatorData = g_data.data();
  g_signed.cbAuthenticatorData = static_cast<DWORD>(g_data.size());
  g_signed.pbSignature = g_signature.data();
  g_signed.cbSignature = static_cast<DWORD>(g_signature.size());
  g_signed.Credential.pbId = g_id.data();
  g_signed.Credential.cbId = NUMBER_BYTES;
  *_signed = &g_signed;
  return S_OK;
}

void WINAPI WebAuthNFreeCredentialAttestation(PWEBAUTHN_CREDENTIAL_ATTESTATION /*_made*/) {}

void WINAPI WebAuthNFreeAssertion(PWEBAUTHN_ASSERTION /*_signed*/) {}
