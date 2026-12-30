# ADR-001: Solution layout

30 December 2026. Accepted with the flying test. **Superseded the same day by [ADR-004](ADR-004-client-server-libraries.md)**, which keeps only the last sentence about `Art` and `Tools`.

## Context

The first code needs a layout that satisfies AGENTS.md §2: flat project directories, an engine that does not know the game (R9), and game rules that a test can reach.

## Decision

One solution, `OutpostCommander.slnx`, with four projects:

| Project | Kind | Namespace | Builds on |
|---|---|---|---|
| `Engine` | Static library | `Engine` | Windows SDK only |
| `Game` | Static library | `Game` | `Engine` |
| `OutpostCommander` | Executable | none | `Engine`, `Game` |
| `GameTests` | Test library | `GameTests` | `Engine`, `Game` |

`OutpostCommander` holds only the entry point, the main loop and the resource script. Everything worth testing is in a library.

`Art` holds finished art and `Tools` the scripts that bake it. Neither is a project.

## Consequences

The flight rules (`FlightModel`, `FlightCourse`) use no Windows header at all and could be compiled anywhere. Tests of the engine live in `GameTests` until there are enough of them for a suite of their own.
