# ADR-006: MsQuic for the network, PIX events for the renderer

30 December 2026. Accepted. The packages, and Windows 11 or Windows Server 2022 as the lowest version, are Stefan's choice. The reasons and consequences were written down by Claude and are not confirmed.

## Context

The client and the server will become two programs ([ADR-004](ADR-004-client-server-libraries.md)), so messages have to travel over a network. And a frame of Direct3D 12 is hard to examine without names for its parts.

## Decision

| Package | Version | Used by | What it buys |
|---|---|---|---|
| `Microsoft.Native.Quic.MsQuic.Schannel` | 2.6.5 | `NeuronCore`, `NeuronCoreTests`, the executable | QUIC over UDP: encrypted, with reliable streams for what must arrive and unreliable datagrams for what is old a moment later, such as the position of a ship |
| `WinPixEventRuntime` | 1.0.240308001 | `NeuronClient`, `GameApp`, `NeuronClientTests`, the executable | Named events in a capture made with PIX |

How messages are written and sent is in [ADR-007](ADR-007-two-ships-over-a-network.md). It uses datagrams only. **No code uses PIX yet.**

## Consequences

- Two DLLs come with the executable: `msquic.dll` and `WinPixEventRuntime.dll`.
- The Schannel version takes its encryption from Windows, and Windows has TLS 1.3 for QUIC from Windows 11 and Windows Server 2022 on. Windows 10, or a server on Linux, would need the package built on OpenSSL. The manifest of the package still lets Windows 10 install the game; there it can only be played alone.
- QUIC always encrypts, so the server needs a certificate, also on the machine of a developer.
