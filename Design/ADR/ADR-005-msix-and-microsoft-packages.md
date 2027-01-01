# ADR-005: The game is an MSIX package, and Microsoft's NuGet packages are allowed

30 December 2026. Accepted. Stefan's choice.

## Context

`OutpostCommander` is a packaged Windows app, so that it can be installed and removed cleanly. Making the package needs build tools that only exist as NuGet packages.

## Decision

**NuGet packages published by Microsoft are allowed. Nothing else is.** Every new one gets an ADR that says what it buys. The first two of these are for building the package, and the game calls neither:

| Package | Version | What it is for |
|---|---|---|
| `Microsoft.Windows.SDK.BuildTools.MSIX` | 1.7.261119100 | Makes the MSIX package |
| `Microsoft.Windows.SDK.BuildTools` | 10.0.28000.3231 | The SDK tools that the one above uses |
| `Microsoft.Windows.CppWinRT` | 3.1.261203.4 | The headers of C++/WinRT, which the game uses for COM ([ADR-022](ADR-022-cppwinrt.md)). Every project has it |

Two more packages that the game itself uses are in [ADR-006](ADR-006-msquic-and-pix.md).

The versions are fixed in the `packages.config` beside each project, for these three in any case `OutpostCommander/packages.config`. The packaged project keeps every compiler setting of `AGENTS.md` §3.

## Consequences

- A build on a new machine needs the packages first. Visual Studio restores them by itself; the workflow on GitHub does it in its own step.
- The executable stands in `<Platform>/<Configuration>/OutpostCommander/`, beside its `Assets`, and not between the test libraries.
- `OutpostCommander/Assets/` is the one place besides the shaders where a project has subdirectories.
- **Only what the project lists as content gets into the package.** The workflow opens the package on every build and fails when the executable, `msquic.dll`, a texture, `Audio.json` or a sound is missing.
