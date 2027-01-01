# ADR-026: One header for new, traces, fatal errors and asserts

1 January 2027. Accepted. The header, its names, and that `ASSERT` also works in Release are Stefan's. The repairs below and the rule when to use which are by Claude, and not confirmed.

## Context

The code had no assert and no trace. A failure either reached the player as an exception, or was skipped and left nothing behind: a message that could not be sent, a saved game that could not be written, a graphics card that was not used.

Stefan added `NeuronCore/Debug.h` with `NEW`, `DebugTrace`, `Fatal`, `ASSERT` and their Debug versions. All of it is used as he wrote it. These parts did not do what they were meant to do:

| Was | Is |
|---|---|
| `Fatal` made its text and then dropped it. What was thrown said "Fatal Error" | The text goes to the debugger and into the exception |
| `Fatal` always ran into a breakpoint. Without a debugger that ends the program on the spot, before the exception and its message box | The breakpoint comes only when a debugger is attached |
| `ASSERT` said "Assert Failure" | It says the file, the line and the expression |
| A wrong format was found while running, in the middle of the failure | The compiler refuses it (`std::format_string`) |
| `DEBUG_WARNING` worked only inside the namespace `Neuron` | Everywhere |
| The header worked only after `<windows.h>`, which the game libraries do not include | It stands alone. What needs Windows is in `Debug.cpp` |

## Decision

- **Everything goes through `Debug.h`.** `Build/CheckProjectFiles.py` refuses a plain `new`, `OutputDebugString`, `assert` and `__debugbreak` elsewhere.
- **When to use which** is R18 in [AGENTS.md](../../AGENTS.md).
- **`std::make_unique` stays** and is not replaced by `NEW`. It is safe when something throws, and a plain `new` needs a `delete` that somebody can forget.
- **`DebugTrace` never throws,** so it can stand in a `catch` block.

## Consequences

- **The leak report names a place only for `NEW`.** Memory of `make_unique` and of the containers appears without one. `_CrtSetBreakAlloc` with the number in the report finds it.
- **`Fatal` throws, so a `catch` for `std::exception` can swallow it.** That happens in the callbacks of `QuicLink` and in `Session`. The text is in the debugger by then.
- **In a `noexcept` function a failed assert ends the program** without a message box.
- **`DEBUG_WARNING` writes when its expression is true,** the other way around from the asserts.
- Release still computes the arguments of `DebugTrace`, because it is a function.
