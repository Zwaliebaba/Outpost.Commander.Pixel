# ADR-029: What must arrive goes over a stream

1 January 2027. Accepted. That there is a reliable stream, and that it comes before more of the story, is decided by Stefan. How it works is chosen by Claude and not confirmed.

## Context

Everything went in datagrams ([ADR-007](ADR-007-two-ships-over-a-network.md)). That is right for a fight, and had three limits: every new piece of the story made every picture larger, a press could get lost when nothing arrived for half a second, and two versions of the game only stayed silent to each other. The plan is in [24-Client-and-Server.md](../24-Client-and-Server.md).

## Decision

**A `Link` has two ways to send.** `Send` is as before. `SendSurely` arrives once and in order, as long as the connection lives. `QuicLink` uses one QUIC stream for it, which the client opens. `LocalLink` has a second queue. `DelayedLink` never loses such a message: each loss of F7 costs a way there and back. In the stream every message says first how long it is (`MessageFrames`), and at most 16,384 bytes fit.

| Message | From | When |
|---|---|---|
| **Hello:** version, secret, level, skills, finds, parts, story | Client | Once, before anything else. 86 bytes |
| **Answer:** welcome, full, or another version. Also a mark of the rocks | Server | To a hello. 12 bytes |
| **Record:** experience, practice, finds, parts, the story | Server | When something in it changes. 119 bytes |
| **Deed:** what was done in the station, and in which command | Client | When it is done. 10 bytes |

- **Nobody has a place before they have said hello.** Who says nothing for ten seconds is let go. Who is refused hears why, and the connection closes three seconds later, because closing at once would throw the answer away.
- **The first two bytes and the answer stay as they are in every version,** so two that do not match can say so. The player reads it in the corner.
- **Each picture carries the number of its record.** The two travel apart, so a picture can come before the news that a find was fitted. The client shows a picture only with the record of that number, and until then goes on calculating with the picture before it. Without that number a find would be in two places for a moment, or in none.
- **Practice and experience do not change the number.** Every hit changes them, and a picture of a fight must not wait for them. They follow at most twice a second.
- **A deed names its command.** The server does it with that command or later, never before, and one in each tick. So leaving the station does not overtake what was pressed before it. The stream already takes care that nothing is done twice. A number for that, as the plan had it, is needed only when a commander can come back on a new connection.
- **The rocks are compared by their count and the sum of their places,** to within one unit. A checksum of all bits would refuse an ARM64 computer on an x64 server, which round differently.

Level, skill points and what is fitted stay in the picture, because the client calculates the ship with them.

## Consequences

- A picture is **341 bytes alone instead of 444, and 538 with three friends, parts afloat and three attacks instead of 641.** A command is 12 bytes instead of 14. Measured with the messages of the code on 1 January 2027.
- **A new piece of the story goes into `Story` or into the record, and no longer makes a picture larger.** Only what changes all the time belongs in the picture.
- After a lost record the corrections of the ship pause for about a way there and back. The ship itself goes on, because the client calculates it ahead.
- The protocol is named `outpost-battle-3`. An older copy of the game finds no connection, and cannot say why. From now on it can.
- Dropping a find, calling a Raider and starting again still travel with the keys, because they are done in flight.

## How it is tested

Simulated players on a connection with 100 to 200 ms and 10 of 100 messages lost: the first evening from the dark station to the open wreck, a commander who brings parts and pays for them, and a find that is fitted and taken off 51 times. No step is skipped or comes back, the price is paid once, and the find ends where it should. Another test sends 600 messages of up to 16 kB over the real network of GitHub's Windows computer.
