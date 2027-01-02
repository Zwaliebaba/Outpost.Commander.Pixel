# AGENTS.md — Outpost:Commander Engineering Rules

Operating instructions for every agent (and human) writing code for **Outpost:Commander**, a space RPG in pixel art. **Read this before generating a single line.**

This repository is a greenfield C++23 game and a hobby project with one developer: a Direct3D 12 game built on Windows with MSVC. This file is about **how code is written here** — naming, layout, build settings and the standing rules of the codebase. It is not the design: beyond the facts below, what the game *is* belongs in the design documents, indexed in [`Design/README.md`](Design/README.md).

**What is being built.** The owner has settled these; every other settled point about the game is in the decision log in [`Design/02-Decisions.md`](Design/02-Decisions.md):

| | |
|---|---|
| Title | **Outpost:Commander** |
| Genre | Space RPG |
| Art | Pixel art |
| Resolution | **640×360**, 16:9 — the size the game is drawn at, whatever the size of the window or display (R12) |

The colon belongs to the title only: it is legal in neither a Windows file name nor a C++ identifier, so files, projects and namespaces are spelled without it.

**The code is young.** What is in the game so far is in [`Design/18-Plan.md`](Design/18-Plan.md#what-is-in-the-game). Nothing below is a target to migrate towards; it describes the code as it must be written from the first line. There is no legacy here and nothing is grandfathered, so a whole-tree run of any checker comes back clean.

**Where these rules come from.** They are carried over from two sibling repositories: `Outpost.Warzone`, where the formatter and linter settings were measured against roughly 223,000 lines, and `Nomad-Commander`. That lineage is why `.clang-format` and `.clang-tidy` are what they are, and it is why code can move between the trees without a rename or a reflow pass. **What did not come across is the other trees' design, their decisions or their plan.** A decision taken there binds nothing here.

**What is authoritative, in order:**

1. **This file** — conformance: naming, style, build settings, and how to work here.
2. **`Design/ADR/`** — engineering decisions taken while building, one file per decision (§6). Numbering starts at `ADR-001` in this repository and does not continue another's.
3. **The surrounding code** — for anything neither of the above covers, match the file you are editing.

The design documents sit alongside rather than above: they say what is built and this file says how. **Only what is in the decision log in `Design/02-Decisions.md` is settled; everything else in `Design/` is a proposal**, and a task that depends on a proposal, or needs a design answer that is not there, asks the owner and gets the answer into that log before the code is written.

If a rule here conflicts with a habit from another codebase, this file wins. If you think a rule is wrong or your task cannot be done without deviating, **say so in your report — never deviate silently.**

---

## 1. Naming convention (normative — no exceptions)

| Kind | Convention | Example |
|---|---|---|
| Type (class, struct, enum, concept, alias) | `PascalCase` | `SwapChainTarget` |
| Function, method | `PascalCase` | `PresentFrame()` |
| Member variable | `m_camelCase` | `m_deviceRemoved` |
| Static member (mutable) | `sm_camelCase` | `sm_activeDevice` |
| Global | `g_camelCase` | `g_instance`, `g_frameCount` |
| Parameter | `_camelCase` | `_fileName`, `_entityId` |
| Local | `camelCase` | `shadedColor` |
| Compile-time constant | `UPPER_CASE` | `WIDTH_PIXELS`, `CELL_PIXELS` |
| Enumerator | `PascalCase` | `DeviceLost`, `OutOfVideoMemory` |
| Macro | `UPPER_CASE` | `DEBUG_ASSERT` |
| Namespace | `PascalCase` | `Neuron` |
| File | `PascalCase.cpp` / `.h` | `SwapChainTarget.cpp` |

**Note the split that catches people out: a `constexpr` is `UPPER_CASE`, an enumerator is `PascalCase`.** They are both compile-time and they are spelled differently on purpose — an enumerator is a *value of a type* and reads as one at the use site (`PageFault::OutOfVideoMemory`), while a constant is a number with a name and is meant to look like one. [`.clang-tidy`](.clang-tidy) enforces both, and it is the single source of truth for the option values; this document states the rules in prose and does not repeat the settings, so there is nothing to drift.

### The rules behind the table

**R1 — The leading underscore on parameters is deliberate.** It is legal C++: the reserved forms are `_Uppercase`, anything containing `__`, and `_lowercase` **at global scope**. A parameter is never at global scope, so `_fileName` is safe. Never introduce a reserved form — no `_Impl`, no `__helper`, no file-scope `_cache` (use `g_cache` in an anonymous namespace).

**R2 — A type name carries no prefix or affix, and that includes abstract ones.** An interface is `Transport`, not `ITransport`. A base class is not `BaseTransport` or `AbstractTransport`. PascalCase means the name and nothing else. This bans `CFoo`, `SFoo`, `EFoo`, `IFoo`, `FooBase`, `FooAbstract`, `FooImpl` and `_t` suffixes. Name the concept and let the concrete types say what they are:

```
Transport             ← the concept
├── UdpTransport      ← a socket-backed one
└── LoopbackTransport ← in-process, for tests
```

That tree is an illustration of the rule, not a description of anything. A base class for one derived class is ceremony: name the concept, and add the layer when a second thing needs it.

clang-tidy can require an *absent* prefix but cannot see a *present* suffix, so the repository checker carries the other half (§6).

**R3 — Compile-time constants are `UPPER_CASE`.** `constexpr`, `inline constexpr` and `static constexpr` members: `WIDTH_PIXELS`, `TICKS_PER_SECOND`, `CELL_PIXELS`. `sm_` is reserved for *mutable* statics, which are rare and must document their thread-safety.

**R4 — Acronyms capitalize as words**: `HlslSource`, `DxgiFactory`, `UdpTransport` — never `HLSLSource`. Identifiers from an external SDK keep that SDK's spelling (`ID3D12Device`, `DXGI_FORMAT`, `HRESULT`, `IDXGISwapChain4`) and are never renamed to fit.

**R5 — Template parameters are PascalCase**: `T`, `Fn`, `BlockBytes`, `Ts...`.

**R6 — Units belong in names; types do not.** `durationTicks`, `speedUnitsPerSecond`, `radiusMeters`, `volumePercent` are encouraged — a game measured in ticks, seconds, pixels and distances makes unit ambiguity a real defect class, and it is one the compiler cannot catch for you. Never encode the type: no `iCount`, `pEntity`, `strName`.

**R7 — A file is named for its primary type**, PascalCase, `.h` / `.cpp` only. `.hpp`, `.cc` and `.inl` are not used; template implementations live in the header. Exceptions, because MSBuild and the Visual Studio wizards spell them this way: `pch.h`, `pch.cpp`, `framework.h`, `targetver.h`, `Resource.h`.

**R8 — `m_` marks encapsulated state, not every field.** A `class` with invariants prefixes private members `m_`. A public aggregate — a `Desc` config struct, a wire record, a POD handed to the renderer — uses plain `camelCase` fields so brace initialization reads naturally.

**R9 — One namespace per layer, and the engine does not know the game.** Reusable engine code gets its own namespace; game code gets another. The split is a rule rather than a filing preference: if an engine type has to know a game concept by name in order to do its job, it is in the wrong layer. Test suites use `namespace <Project>Tests`.

**R10 — A `.cpp` that names a namespace more than four times opens it; a header never opens one.** Count every `Neuron::`, `Game::`, `DirectX::` or `winrt::` in the file, `using DirectX::XMVECTOR;` lines included. Above four, write `using namespace DirectX;` at file scope, directly below the includes, and drop the prefixes and the single `using` lines. Up to four, qualify the name. When two opened namespaces share a name, or a function of the file hides one, that name keeps its prefix. The unit-test framework is always opened. **`std::` is always written out**: it holds hundreds of short lower-case names, such as `size`, `distance` and `byte`, and `std::byte` clashes with the `byte` of the Windows SDK.

In a header, `using namespace` at file scope leaks into every translation unit that includes it, and the failure it causes appears somewhere else. Qualify the name there, however often it occurs.

**R11 — One spelling per family, and it is the SDK's.** `color`, `initialize`, `serialize`, `normalize`, `quantize`, `synchronize`, `behavior`, `neighbor`, `center`, `gray`, `canceled`. Neither spelling is wrong English; the defect is a tree where a reader has to know which half they are in and a grep for one finds half the uses. `D3D12_CLEAR_VALUE::Color` settles which half wins. Prose is not checked — a design document may spell `flavour` and `harbour`; an identifier spells `flavor` and `harbor`.

### Worked example — this is the target style

```cpp
// NeuronClient/SceneTarget.h
#pragma once

#include <cstdint>

namespace Neuron
{

  // R3: constant → UPPER_CASE. R6: the unit is in the name.
  inline constexpr std::uint32_t SCENE_WIDTH_PIXELS = 640;
  inline constexpr std::uint32_t SCENE_HEIGHT_PIXELS = 360;

  // Enumerator → PascalCase, unlike the constants above.
  enum class TargetFault : std::uint8_t
  {
    DeviceRemoved,
    BadFormat,
    OutOfVideoMemory
  };

  /// The 640x360 colour framebuffer the game draws into, and the depth buffer that goes with it.
  /// R2: no prefix on the type. R8: private state carries m_.
  class SceneTarget
  {
  public:
    struct Desc                                            // R8: aggregate → plain fields
    {
      std::uint32_t widthPixels;                           // R6: unit in the name
      std::uint32_t heightPixels;
      DXGI_FORMAT colorFormat;                             // R4: SDK spelling kept as-is
    };

    [[nodiscard]] static bool Create(ID3D12Device* _device,        // R1: _ on parameters
                                     const Desc& _desc,
                                     SceneTarget& _outTarget) noexcept;

    [[nodiscard]] std::uint32_t WidthPixels() const noexcept { return m_widthPixels; }

  private:
    ID3D12Resource* m_depthTarget = nullptr;
    std::uint32_t m_widthPixels = 0;
    bool m_deviceRemoved = false;
  };

} // namespace Neuron
```

### Enforcement

| Rule | Enforced by |
|---|---|
| The naming table, R1, R3, R5, R8 | [`.clang-tidy`](.clang-tidy), gated in CI over the whole tree |
| R2 affixes, R7 file names and project registration, the count in R10, R11 spellings, §2 flat directories, shader names and functional filters, no WRL (R12) | `Build/CheckProjectFiles.py`, gated in CI |
| R4, R6, R9, R10 in headers | Review. Check your own diff against the table before handing it back. |

Both checkers exist and run in CI (§6). A new project adds its name to `HeaderFilterRegex` in `.clang-tidy`; the project checker fails when it is missing.

---

## 2. Repository shape

The game is becoming a client and a server. The server is a program of its own ([ADR-028](Design/ADR/ADR-028-server-program.md)), and the game starts it on the computer that has its address ([ADR-031](Design/ADR/ADR-031-own-server.md), [ADR-036](Design/ADR/ADR-036-passkey-to-play.md)). For the test fight of F10 the game still has one inside as well; the libraries keep the two sides apart ([ADR-004](Design/ADR/ADR-004-client-server-libraries.md)). The solution is `OutpostCommander.slnx`:

| Library | Kind | Used by | Builds on |
|---|---|---|---|
| `NeuronCore` | Game engine | Client and server | nothing |
| `NeuronServer` | Game engine | Server | `NeuronCore` |
| `NeuronClient` | Game engine | Client | `NeuronCore` |
| `GameCommon` | Game logic | Client and server | `NeuronCore` |
| `GameLogic` | Game logic | Server | `NeuronCore`, `NeuronServer`, `GameCommon` |
| `GameApp` | Game logic | Client | `NeuronCore`, `NeuronClient`, `GameCommon` |

`OutpostCommander` is the game, and the only program that may use both sides. `OutpostServer` is the server without a window, and uses nothing of the client. **Every library has its own test DLL**, `Tests/<Library>Tests`, on the Microsoft Native Unit Test Framework. It may use its library and what that library builds on, so the tests of `GameApp` never touch the server. The `Neuron` libraries share the namespace `Neuron`, the `Game` libraries the namespace `Game`. **The client decides nothing**: it sends a command and draws a snapshot, and both types live in `GameCommon`. `Build/CheckProjectFiles.py` enforces the last column. These are the standing constraints on the layout.

**Project directories are flat, with exactly two sanctioned subdirectories.** C++ source — headers and `.cpp` alike — lives directly in its project's folder, and project folders stand at the root of the repository, except the test libraries, which stand in `Tests/`. **There is no `src/`, no `include/`**, and no other split of a project by file kind. This is not taste: `.clang-tidy`'s `HeaderFilterRegex` matches headers directly inside a project folder, so **a header in a subdirectory is silently unchecked** — no findings, no warning, and nobody notices for months. The two exceptions are the shader pipeline:

- **`<Lib>/Shader/`** holds the HLSL, hand-written, named for the shader and its stage: `<Shader>VS.hlsl` for a vertex shader and `<Shader>PS.hlsl` for a pixel shader.
- **`<Lib>/CompiledShader/`** holds what the compiler wrote: one header per `.hlsl`, `<Shader>VS.h` and `<Shader>PS.h`, each declaring a byte array `g_<Shader>VS` / `g_<Shader>PS`. It is **build output** — produced by an `FXCompile` item in the `.vcxproj` on every build, listed in `.gitignore`, skipped by every checker, and never edited or committed. The `.cpp` that binds the pipeline state includes it and nothing else does.

**Only the executable has a third one.** `OutpostCommander/Assets/` holds the logos of the package and `Audio.json`, `OutpostCommander/Assets/Audio/` the sounds, `OutpostCommander/Assets/Texts/` the texts of each language ([ADR-025](Design/ADR/ADR-025-texts.md)), and `OutpostCommander/Assets/Textures/` the textures. None of them holds source.

**Shaders are compiled into the executable.** The bytecode reaches the GPU from those generated byte arrays, and nothing else: no `.cso` beside the `.exe`, no shader loaded from disk at runtime, no `D3DCompile` and no `d3dcompiler_47.dll` dependency. A shader change is a rebuild.

**The edges run one way, and a layer never reaches sideways.** Engine code is built on by game code and never the reverse (R9), and two libraries at the same level share what is below them rather than each other. An edge that only exists "for now" is an edge, and it is the one that will be impossible to remove later.

**The project files are part of the source.** Adding, removing or moving a file means editing the owning `.vcxproj` **and** its `.filters`. A file that compiles locally but is missing from the project fails only in CI — or worse, links a stale object nobody notices.

**Filters are functional.** A `.filters` file groups a project by what the code *does* — `Rendering`, `Audio`, `Input`, `Shader` — never by what kind of file it is. The Visual Studio defaults `Source Files`, `Header Files` and `Resource Files` are deleted when a project is created and never come back, and a `.h` sits in the same filter as its `.cpp`.

**There are no vendored SDKs.** The build depends on the Windows SDK, the MSVC standard library and NuGet packages from Microsoft, and on nothing else. See R14. The `packages.config` beside a project names the packages it uses, and Visual Studio or `nuget restore` puts them in `packages/`, which is never committed.

**Build and IDE output is never committed** — `x64/`, `.vs/`, `*.user`, and anything a build step generates.

---

## 3. Build and verify

**There are two platforms, x64 and ARM64** ([ADR-019](Design/ADR/ADR-019-arm64.md)). No Win32/x86 configuration in any project or solution; do not add one, and do not write code that only works at 32 bits. **CI builds and tests x64 only.** ARM64 is built and tested by the owner on a laptop, so code for one processor only — an `_mm_` intrinsic, `_umul128`, a `#ifdef _M_X64` — breaks a build that no check here sees. Use DirectXMath and standard C++ instead. The two platforms agree on every setting except the instruction set (R16), and the project checker compares them.

**The compiler settings are the settings.** Toolset `v145` (Visual Studio 2026), `/std:c++latest`, `/permissive-`, `/W4` with **warnings as errors**, `/fp:precise`, `/arch:AVX2` on x64 and `/arch:armv8.7` on ARM64 (R16). There is no CMake. If a build error tempts you to change the toolset, lower the language standard, turn off `/permissive-` or silence a warning — **stop and report instead.**

**Debug and Release are aligned by rule, not by luck.** Every setting that is not *about* optimisation reads identically in both configurations: language standard, conformance, warning level, include directories, precompiled header, floating-point model, instruction set. The two differ in exactly four things — `Optimization`, `_DEBUG` vs `NDEBUG`, `FunctionLevelLinking`/`IntrinsicFunctions`, and the linker's folding and LTCG switches. (MSBuild spells those four through a few more properties — `UseDebugLibraries`, `RuntimeLibrary` as the debug or release CRT, `LinkIncremental`, `WholeProgramOptimization`, `EnableCOMDATFolding`, `OptimizeReferences` — and that list is the whole of what may differ.)

That alignment matters more than it looks, because **CI builds Debug only** (§6). Release is compiled by whoever ships, and a Release that quietly lost an include directory or sat on an older language standard would not be discovered until then. A static check of the two configurations is what stands in for the build nobody runs.

**Build through the solution, never a `.vcxproj` directly.** Output paths and cross-project include directories are anchored on `$(SolutionDir)`, and MSBuild defines `SolutionDir` only for a solution build. Building a project file directly resolves every one of those paths against the *project* folder instead of the repository root. **It does not fail — that is the problem.** Output lands in the wrong folder, so the next solution build links against whichever copy is staler, and every cross-project include path becomes a directory that does not exist. The breakage is latent: it bites the first time a file reaches across projects, which may be weeks after someone got into the habit. To build one project, use `/t:<ProjectName>` on the solution.

```powershell
# Everything, from the repository root, naming the solution.
msbuild <Solution>.slnx /p:Configuration=Debug /p:Platform=x64 /m /v:minimal /nologo

# One project, still through the solution.
msbuild <Solution>.slnx /t:<ProjectName> /p:Configuration=Debug /p:Platform=x64 /m /nologo

# Release, before you claim anything about it.
msbuild <Solution>.slnx /p:Configuration=Release /p:Platform=x64 /m /v:minimal /nologo

# ARM64. Any computer can build it, with the ARM64 tools of Visual Studio installed. Only an ARM64 one can run it.
msbuild <Solution>.slnx /p:Configuration=Debug /p:Platform=ARM64 /m /v:minimal /nologo
```

**A project does not put its own directory on the include path.** `cl.exe` already searches the directory of the including file first for a quoted include, so `#include "FileSys.h"` from a `.cpp` in the same folder resolves without help. Only the directories of *other* projects are listed, as `$(SolutionDir)<Project>`.

**Run the tests**, through `vstest.console.exe`, over every suite the build produced.

**vstest reports "no tests found" as a pass.** An empty suite is therefore worse than no suite: it is a green check mark over a library nobody exercised. Every test project ships a placeholder `SuiteSmoke` for exactly this reason; delete it when the first real test lands, never before.

**Run the checkers before you push.** They are seconds of Python and they are what CI runs:

```powershell
python Build\CheckFormat.py           # clang-format, whole tree. --fix rewrites the offenders
python Build\CheckProjectFiles.py     # build shape, project registration, R2/R7/R10/R11
python Build\RunClangTidy.py          # needs a Developer PowerShell (INCLUDE must be set)
```

**A green build says nothing about whether the game draws.** For anything touching rendering, input, audio or presentation, launch the executable and look at it.

**Report what you actually did.** "Builds clean, not run" and "builds and runs" are different claims. Never imply the second when you only did the first, and say which configurations you built.

---

## 4. Layout and formatting

[`.clang-format`](.clang-format) is the authority for C++ layout: 2-space indent, 140 columns, Allman braces, the contents of a namespace indented like any other block, pointer and reference bound left, includes never reordered. [`.editorconfig`](.editorconfig) covers everything clang-format does not — CRLF, UTF-8, final newline, trailing whitespace, and the non-C++ formats — and repeats the two numbers an editor needs before the first save.

**This tree is formatted, and CI keeps it that way.** A whole-tree format check here is a no-op. Format what you write; if the check fires, run `--fix` and commit the result rather than arguing with it.

- **Do not reformat what your task did not touch.** The check being green tree-wide means a drive-by reformat produces pure churn and buries your actual change.
- **Include order is load-bearing and grouped by hand**, which is why `SortIncludes` is `Never`: `pch.h`, then `<windows.h>` before any D3D12/DXGI/XAudio2 header, then the rest of the SDK, then project headers, then the standard library. A formatter reordering these behind a change's back is a correctness risk, not a style preference.
- **One header owns the Windows macro family, and nothing else defines any of it.** `NOMINMAX`, `WIN32_LEAN_AND_MEAN`, `NOMCX`, `NOSERVICE`, `NOHELP` are set in that one header, before `<windows.h>`, and the project files deliberately define none of them. Two owners of one macro is C4005, and `/WX` makes that fatal — `/D` spells a bare macro as `1` where a `#define` spells it as nothing, so the collision is guaranteed rather than possible. If you need `<windows.h>`, include that header; do not add the macros yourself.
- Do not silence a diagnostic with `#pragma warning(disable: ...)` to make a build pass. Fix the cause, or report it.

---

## 5. Rules for this codebase

**R12 — Graphics is Direct3D 12.** COM lifetimes are RAII from the first line — a raw `AddRef`/`Release` pair in new code is a defect, not a style. **The game is drawn at 640×360 and the art is pixel art**; those two are settled, and changing either is the owner's call. 640×360 divides the common 16:9 displays exactly — ×2 is 1280×720, ×3 is 1920×1080, ×4 is 2560×1440, ×6 is 3840×2160.

**COM is C++/WinRT, and WRL is not used** ([ADR-022](Design/ADR/ADR-022-cppwinrt.md)). Include `<winrt/base.h>`, after `NeuronCore.h`. A COM object is held by `winrt::com_ptr`: `put()` for a function that fills it, `get()` for one that takes it, `as()` for another interface. A call that must succeed goes through `winrt::check_hresult`; do not write a wrapper around it. A call that may fail is tested with `FAILED` or `SUCCEEDED`. **`winrt::hresult_error` is not a `std::exception`**, so a handler for both needs two `catch` blocks. The one exception is `QuicLink.cpp`: MsQuic and its certificate are not COM, and the player reads the sentence that goes with each failure there.

How the renderer gets there — passes, render targets, scaling and filtering, what happens on a display that is not a whole multiple, window style — is in [ADR-002](Design/ADR/ADR-002-rendering-and-scaling.md). Text comes in two alphabets, a large and a small one ([ADR-010](Design/ADR/ADR-010-two-alphabets.md)). What several screens draw alike, such as a panel, a row or a button, comes from `Controls.h` in `NeuronClient` ([ADR-024](Design/ADR/ADR-024-canvas.md)). **Textures are DDS files**, uncompressed, one per object; an object holds material, light and normal, and the shader picks the color from the palette ([ADR-008](Design/ADR/ADR-008-surface-sprites.md)).

**R13 — Math is DirectXMath, used directly.** No vector, matrix or angle types of our own, and no wrapper around `XMVECTOR`: not a class, not an alias, not overloaded operators. Store `XMFLOAT2`, `XMFLOAT3`, `XMINT2` and the like in structures and members; load into `XMVECTOR` to compute, and store the result. A function that takes vectors uses `XM_CALLCONV` with `FXMVECTOR` parameters. Free functions that compute something about the game, such as the isometric view, are fine. A `.cpp` that uses it more than four times opens it with `using namespace DirectX;` (R10).

**R14 — Nothing from third parties.** The Windows SDK, the MSVC standard library, and NuGet packages published by Microsoft ([ADR-005](Design/ADR/ADR-005-msix-and-microsoft-packages.md), [ADR-006](Design/ADR/ADR-006-msquic-and-pix.md)). If you believe something is unavoidable, propose it in your report with what it buys and what it costs — do not add it. This is a closed list, not a high bar.

**It binds what the executable is built from, not what a development tool needs.** Scripts under `Build/` and `Tools/` never ship and never link, so a baker that needs Pillow does not reopen this rule. **Third-party *content* is a different question and it is the owner's**: art, fonts and sound are allowed, and anything under a licence needs the owner's approval before it lands, with the licence text travelling with the bytes.

For Direct3D that list means what the Windows SDK installs: `d3d12.h`, `dxgi1_6.h`, `DirectXMath.h` and the `fxc`/`dxc` compilers that `FXCompile` drives. `winrt/base.h` comes from the package `Microsoft.Windows.CppWinRT`, which every project has. The Agility SDK, DirectXTK12, DirectXTex and the shader compiler as a package come from Microsoft as well, so they are allowed, but the game uses none of them: adding one is a decision and gets an ADR. Until then, resource barriers and heap descriptions are written by hand.

**R15 — Memory is plain C++.** RAII everywhere, standard containers and `std::make_unique` by default. Where a plain `new` must be, it is written **`NEW`**, from `Debug.h`: in Debug the leak report then names its file and line. No pool, slab or free-list allocator without a decision recorded in `Design/ADR/`.

**R16 — The floating-point model and instruction set are stated, not inherited.** Every project compiles `/fp:precise`, and **`/arch:AVX2`** on x64 or **`/arch:armv8.7`** on ARM64, stated explicitly in the project file rather than inherited from an MSVC default — a default is not a decision, and the symptom of losing one is two builds of the same code disagreeing about the same sum with no line to blame. Both settings are identical in Debug and Release.

**What `/arch:AVX2` costs is named rather than waved at.** It sets an AVX2 floor — Intel Haswell (2013) and AMD Excavator (2015); an older CPU meets an illegal instruction, not a message. `/arch:armv8.7` does the same on ARM64, where the floor is the Snapdragon X; older ARM64 laptops cannot run that build. And it lets MSVC contract `a*b+c` into an FMA even under `/fp:precise`, which changes float results, and may contract differently at different optimisation levels. Float code that must produce bit-identical results across builds cannot rely on it.

**x64 and ARM64 do not round alike.** DirectXMath uses other instructions on each, so the same fight can end differently on the two. Nothing may depend on both computing the same bits: the server decides and the client is corrected.

**If the game needs a deterministic core** — a simulation that replays, lockstep networking, a result that must reproduce from a seed — that is a decision recorded as an ADR, and inside that core: no `float` where a fixed-point or integer quantity will do (hold a fraction as integer hundredths and say so in the name, R6), no iteration over an unordered container whose order reaches the outcome, no wall-clock time (a tick is the clock, and wall time maps to ticks at one seam), and randomness from a pinned PRNG with a recorded seed — never `std::random_device`, never a hash of an address.

**R17 — A string you do not write is `const`.** `/permissive-` turns on `/Zc:strictStrings`: a literal is `const char[N]` and will not bind to `char*`. The fix is `const` on the signature, never a cast at the call site — a `const_cast` here is a lie about a literal that lives in a read-only section, and writing through it is a real crash rather than a theoretical one.

**R18 — A mistake of ours stops the program, a problem from outside does not.** `NeuronCore/Debug.h` has the tools ([ADR-026](Design/ADR/ADR-026-debug.md)), and no other ones are used:

| What | Use |
|---|---|
| Something that only a mistake in our code can break | `ASSERT`, or `ASSERT_TEXT` with an explanation. Also in Release. `Fatal` where there is no condition to test |
| The same, where it is checked for every sprite or message | `DEBUG_ASSERT`, `DEBUG_ASSERT_TEXT`. Only in Debug |
| A file, a device or Windows does not do what it should | An exception with a sentence for the player, as before |
| What another computer sends | **Never an assert.** Refuse the message. An assert would stop the server for everybody |
| Something that goes wrong and is skipped on purpose | `DebugTrace`, or `DEBUG_WARNING` with the condition that is *wrong*. The text ends with `\n` |

An assert throws, so in a `noexcept` function it ends the program without a message box. An index into a standard container needs no assert: the Debug library checks it.

**R19 and up are reserved.** A design document does not only say what to build; some of what it says constrains how the code is *shaped* — which state a decision routine may read, what an emitted event has to carry with it, where tuning values live. Those are conformance rules with a design source, and they are written here as R19 onward when there is a design to cite, without renumbering anything above. Until then, do not invent one and do not import one from another tree: a rule with no source behind it is a rule nobody can settle an argument with.

---

## 6. Working rules

**Stay in scope.** Do what the task asks. Adjacent code that offends you is not part of the task — note it in your report and move on. Unrequested "while I was in there" changes are the main way a young tree acquires regressions it cannot bisect.

**Change how the game plays in this order.** Several fights were built from a description and did not survive being played. The one that stayed was made this way, so a change to flying, fighting or the controls follows it:

1. **Look at the whole before repairing a part.** Follow one moment of play from start to end, write down everything that breaks it, and say what the target is ([`Design/17-Playing-and-Testing.md`](Design/17-Playing-and-Testing.md#why-the-whole-first) shows why). Repairs that only work together are built together, as one change.
2. **Write the checks before the code**, with numbers: what must be possible, how often, for how long.
3. **Let clumsy players try it.** `Newcomer` in `Tests/GameLogicTests` sees late, turns badly and never dodges. `Pilot` reacts faster than a person and hides defects, so a `Pilot` that wins proves nothing.
4. **Play the real game with real key presses** and read the fight log. Tests know nothing of the screen, the keys and the selection.
5. **Then one playtest by the owner**, with the checks that failed named beforehand. Whether it is fun is their verdict and nobody else's.

What the owner has settled stays settled: the way of fighting is in [`Design/03-Flying-and-Fighting.md`](Design/03-Flying-and-Fighting.md#what-is-settled).

**Record decisions as ADRs.** An engineering decision — a file format, a wire protocol, a subsystem's shape, an exception to a rule here — goes in `Design/ADR/` as one file per decision, numbered in order from `ADR-001-<slug>.md`, stating the context, the decision and what it forecloses, in the same commit as the change that implements it. Figures in an ADR are measured, not estimated — if you quote one, say how you measured it. A decision nobody wrote down gets re-litigated every few months by whoever forgot it.

**Keep the checkers honest.** `Build/CheckFormat.py`, `Build/CheckProjectFiles.py` and `Build/RunClangTidy.py` are what §1, §2 and §3 lean on. A rule they miss is a gap in the checker: fix it there, not only in review.

**What CI runs.** [`.github/workflows/build.yml`](.github/workflows/build.yml) has three jobs that run side by side: a Windows job that checks the build shape, builds **Debug|x64**, runs the test suites, and lets 100 simulated players connect to the server program; a Windows job that runs clang-tidy; and a Linux job that checks formatting on a pinned clang-format. A change that touches only `Design/` starts none of them. **Every step that has something to run blocks; a step whose input does not exist yet is skipped, not faked.** Each gate is guarded on the file it needs — the checker script, the solution, the built test DLLs — so the workflow is honest about today's empty tree and starts gating the moment that file lands. The guards are the only concession: nothing is `continue-on-error`, and a script that exists and fails still fails the build. Remove a guard once its input is permanently there, not before, and never add one to get past a red build.

**CI does not build ARM64.** The owner tests that on a laptop. What stands in for it is the comparison of the two platforms in the project checker.

**CI does not build Release.** The Windows build is the slow half of the pipeline and a second configuration roughly doubles it for a tree where the two differ only in optimisation. What stands in for it is the static alignment check on the two configurations (§3) — and, before a release, an actual `Configuration=Release` build by whoever is shipping. If you change something that could plausibly break only under optimisation, build Release yourself and say so. The workflow does it when it is started by hand with *Release* chosen.

**Commits and PRs.** Branch off `main`; small, focused commits with an imperative subject describing the change, not the process. One change per PR. CI must be green. Never commit build output, `.vs/` or `.user` files.

---

## 7. Before you hand work back

- [ ] Naming conforms to §1 — `_` on parameters, `m_` on class state, `UPPER_CASE` constants, `PascalCase` enumerators, no `I`/`C`/`Base` affixes.
- [ ] Only the lines the task required were changed; no reformatting, no drive-by fixes.
- [ ] New, removed or moved files are in the `.vcxproj` **and** the `.filters` of every project involved.
- [ ] No project's `ConformanceMode`, `LanguageStandard`, `WarningLevel` or `TreatWarningAsError` was changed, and no warning was silenced with a pragma.
- [ ] Debug and Release still agree on everything §3 says they must.
- [ ] No third-party dependency, and an ADR for every new Microsoft package (R14).
- [ ] The checkers pass — or, for one not yet written, the report says which and why.
- [ ] It builds Debug|x64, and every test suite runs and passes.
- [ ] If it touches rendering, input, audio or presentation: it was **run**, not just built.
- [ ] `Design/ADR/` has a new file if the change *was* a decision.
- [ ] Your report states plainly what you verified, what you assumed, and any rule here you had to bend.
