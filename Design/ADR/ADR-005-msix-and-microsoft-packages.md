# ADR-005: The game is an MSIX package, and Microsoft's NuGet packages are allowed

30 December 2026. Accepted (Stefan's choice).

## Context

`OutpostCommander` became a packaged Windows app, so that it can be installed and removed cleanly. The project that Visual Studio makes for that needs build tools that only exist as NuGet packages. The rules allowed no package at all.

## Decision

**NuGet packages published by Microsoft are allowed. Nothing else is.** Every new one gets an ADR that says what it buys. The first three are build tools that the game does not call. [ADR-006](ADR-006-msquic-and-pix.md) adds two that it will:

| Package | What it is for |
|---|---|
| `Microsoft.Windows.SDK.BuildTools.MSIX` | Makes the MSIX package |
| `Microsoft.Windows.SDK.BuildTools` | The SDK tools that the one above uses |
| `Microsoft.Windows.CppWinRT` | Comes with the project template. No code uses it yet |

The versions are fixed in `OutpostCommander/packages.config`. The project keeps every compiler setting of `AGENTS.md` §3.

## Consequences

- A build on a new machine needs the packages first. Visual Studio restores them by itself; GitHub does it in its own step.
- The executable stands in `x64/<Configuration>/OutpostCommander/`, beside its `Assets`, and no longer between the test libraries.
- The solution names the GUID of this project, so `Build/CheckProjectFiles.py` takes it from there.
- `OutpostCommander/Assets/` is the one place besides the shaders where a project has subdirectories.
