# ADR-022: COM through C++/WinRT, and nothing from WRL

1 January 2027. Accepted. That C++/WinRT replaces `wrl/client.h` as the standard is Stefan's choice. How failures are reported is chosen by Claude.

## Context

Direct3D, DXGI and XAudio2 are COM. The code held them with `Microsoft::WRL::ComPtr` and checked them with a `ThrowIfFailed` of its own. The package `Microsoft.Windows.CppWinRT` was already in every project, and no code used it.

## Decision

- **`winrt::com_ptr` holds every COM object, `winrt::check_hresult` checks every call that must succeed,** and `winrt::init_apartment` starts COM. `ThrowIfFailed` is gone from `NeuronClient`.
- **Only `<winrt/base.h>` is included.** It is the part for classic COM. A projection of a Windows namespace, such as `winrt/Windows.Storage.h`, is allowed by this decision but needs a reason: it costs build time.
- **`NeuronCore.h` includes `<unknwn.h>`.** C++/WinRT supports the interfaces of classic COM only when that comes first.
- **The place replaces the text.** `ThrowIfFailed` took a sentence for each step, and `check_hresult` does not. C++/WinRT does pass the file and the line to `winrt_throw_hresult_handler`, so `wWinMain` sets that handler and shows both, with the code and the text of Windows.
- **`QuicLink.cpp` keeps its own check.** MsQuic and the certificate are not COM, and a player who cannot join reads the sentence that belongs to the failure.

## Consequences

- **`winrt::hresult_error` does not derive from `std::exception`.** `wWinMain` and `SoundEngine` catch it by name. A `catch (const std::exception&)` around code that calls COM lets it through, and nothing warns about that.
- `put()` lets go of what the pointer held before. `ComPtr` did the same with `&`.
- `Build/CheckProjectFiles.py` fails on any use of WRL.
