# ADR-019: ARM64 next to x64

1 January 2027. Accepted. That the game supports ARM64, and that Stefan tests it on his Surface laptop instead of in the workflow, is his choice. The settings and the reasons were written down by Claude and are not confirmed.

## Context

Windows also runs on laptops with an ARM64 processor. Windows can emulate the x64 game there, but that costs speed. The code uses no instructions of one processor: the mathematics is DirectXMath, which has its own version for ARM64, and both packages with a DLL ([ADR-006](ADR-006-msquic-and-pix.md)) contain one for ARM64.

## Decision

- **Every project has the platforms x64 and ARM64**, each with Debug and Release. No Win32, and no ARM64EC.
- **They agree on every setting but one.** x64 uses `/arch:AVX2`, ARM64 uses `/arch:armv8.7`. Stefan raised it from `armv8.0` on 1 January 2027. It needs a Snapdragon X or newer: an older ARM64 laptop, such as one with a Snapdragon 8cx, can no longer run the ARM64 game. `Build/CheckProjectFiles.py` compares the two platforms and fails when anything else differs.
- **The workflow builds and tests x64 only.** Stefan builds ARM64 and runs its tests on the laptop.
- **Each platform has its own MSIX package.** The line that puts `msquic.dll` into the package moved to `Build/PackageMsQuic.targets`, because its path depends on the platform and [Visual Studio does not support that in a project file](https://learn.microsoft.com/en-us/cpp/build/reference/vcxproj-file-structure).

## What was checked without an ARM64 computer

With GCC, and the ARM64 processor emulated by QEMU on Linux:

- 117 tests of the game logic, the messages, the flying and the fight log pass, the same 117 as on x64.
- **The same fight does not end exactly the same.** Twenty first evenings, with the same seeds, gave other numbers on the two processors in the test `SomebodyWhoPlaysForTheFirstTimeGetsThroughTheWholeEvening`. The evenings last about 75 to 125 seconds and differ by at most 7 seconds. No test depends on it.

All but three source files also compile for ARM64 Windows with Clang. Those three, for the sound and for MsQuic, need headers of the real Windows SDK, and fail in the same way for x64.

**Not checked:** the build with Visual Studio for ARM64, the package, the tests in Visual Studio, drawing, sound, and the network on an ARM64 computer.

## Consequences

- An error that only ARM64 has is found when Stefan builds it, not when it is merged.
- Nothing may depend on two computers calculating the same bits. That already holds: the server decides, and the client is corrected ([ADR-007](ADR-007-two-ships-over-a-network.md)). It rules out a network game in which every computer calculates the whole fight for itself from the keys alone.
- A new version of the MsQuic package has to be changed in `Build/PackageMsQuic.targets` as well. Forgetting it stops the build.
