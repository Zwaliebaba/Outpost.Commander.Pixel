# Client and server

Status: 1 January 2027. Stefan asked how client and server are going to be managed. **What stands under [Today](#today) was read in the code on that day. The plan after it is proposed,** except where it says decided or built. What thousands of players need is in [19-Servers.md](19-Servers.md). This document is about the way from one program to two.

## In short

- **The rules are on the right side already.** The server decides the flying, the fight, the Raiders, the story and the finds. The client sends keys and draws.
- **The memory has moved to the server.** Since 1 January 2027 it keeps one file for each commander and believes the client only once ([ADR-032](ADR/ADR-032-server-memory.md)).
- **The server was only a part of the game.** Since 1 January 2027 it is a program of its own, which the game starts and stops by itself on the computer that has the address of the server ([ADR-031](ADR/ADR-031-own-server.md)).
- **Everything between two computers goes over QUIC.** Keys and pictures are datagrams, which may get lost. Who you are, what you own and what you do in the station go over a reliable stream beside them, since 1 January 2027. Alone it is the same, with the server on your own computer.

So the work was not to move the rules. It was to give the server a program, a memory, and a way to know who is talking. Accounts came on 2 January 2027 ([ADR-035](ADR/ADR-035-passkeys.md)), and on the same day one fixed server where nobody plays without one ([ADR-036](ADR/ADR-036-passkey-to-play.md)).

**Decided by Stefan on 1 January 2027:** the program and the reliable stream are built first, before the next part of the story goes in. And your commander always lives on a server, also when you play alone.

## Today

```mermaid
flowchart LR
  subgraph one["The computer of whoever has the server"]
    C1["OutpostCommander.exe: keys, picture, sound"] <-->|"QUIC, starts and stops it"| S["OutpostServer.exe: rules, 120 ticks a second"]
    S --- F1[("One file for each commander")]
  end
  subgraph two["OutpostCommander.exe, on any other computer"]
    C2["Client"] --- F2[("servers.json: a secret for each server")]
  end
  C2 <-->|"QUIC, UDP 27437"| S
```

### Who decides what

| Part | Who decides now | Who should |
|---|---|---|
| Flying | Server. The client calculates its own ship ahead and is corrected | The same |
| Shots, hits, heat, abilities | Server. The client shows its own shots at once, and never decides a hit | The same |
| Raiders | Server. The client gets only what its commander may know | The same |
| Story steps | Server (`StoryRun`). The client asks for things such as *look*, *give* and *go on* | The same |
| Finds, small parts, what is fitted | Server (`SalvageRun`, `PartsRun`) | The same |
| Experience, levels, skills | Server | The same |
| How far you were when you join | Server, from its own storage. Only when somebody makes an account whom it does not know yet, it takes what the client says | The server alone, before strangers play |
| Saving | Server. The client keeps a copy when the server is on the same computer | The same |
| Who you are | Server, from a secret that each installation of the game has. That secret has to belong to an account with a passkey, or nobody plays | The same |
| When the region ticks | A program with nothing else to do | The same |
| What is selected, panels, camera | Client | The same |
| Sound | Client. It compares two pictures and hears the difference | The same |
| Texts, and which line is shown | Client, from what the server says about the story | The same |
| Rocks | Both build them from one seed | Both, and the server sends a checksum when you join |

### What a player could cheat with

| | Alone | On the server of a friend |
|---|---|---|
| **Change `commander.json` or `story.json`** in a text editor | Works once, before your server knows you. The files of your own server can be changed as well. It harms nobody | Works once, before that server knows you |
| **Save a ship that is about to be lost,** by leaving before the last hit | Works, because your server stops with your game | Does not work. The ship stays for ten seconds |
| **Go back** to an older copy of the files | Works, with those of the server | Does not work |
| Fly faster, hit harder, load faster | Does not work | Does not work. One command is played for each tick, however many arrive |
| See Raiders behind rocks | | Hardly. The server does not send them, except their shots within 460 units and the marks of their attacks. Every friend is always sent |
| A program that plays for you | | Works, and no server can rule it out |
| Pose as the server, or sit in between | | Only the very first time that you go there |
| Take all four places and do nothing | | Works only with four accounts, and the owner gives an invitation for each |

### What goes over the network

| | Message | How often | How large |
|---|---|---|---|
| To the server | Keys: every command that is not confirmed yet, at most 64 | 60 times a second | 7 bytes, and 12 for each command |
| | *Stream:* hello, with your secret, level, skills, finds, parts and story | Once | 86 bytes |
| | *Stream:* a question about your account, such as a new passkey | When you ask | At most about 2 KB, mostly far less |
| | *Stream:* a deed in the station | When it is done | 10 bytes |
| To the client | One picture | 40 times a second | 341 bytes alone in an empty place. 538 with three friends, parts afloat and three attacks, before any shot. At most 1,100 |
| | *Stream:* the answer to the hello | Once | 12 bytes |
| | *Stream:* the record: finds, parts, story, practice | When it changes | 119 bytes |

Measured on 1 January 2027, without what QUIC and UDP add. How the stream works is in [ADR-029](ADR/ADR-029-reliable-stream.md).

**Datagrams are right for a fight.** A lost picture is overtaken by the next one 25 milliseconds later, and sending it again would only bring old news. Until there was a stream, everything else went that way too. That had three limits: each new piece of the story made all pictures larger, a press in the station could get lost, and two versions of the game were silent to each other.

## The plan

### Two programs, the same rules

```mermaid
flowchart LR
  subgraph game["OutpostCommander.exe"]
    C["Client"]
    L["The same server code, only for F10"]
    C <-->|"messages in memory"| L
  end
  subgraph server["OutpostServer.exe"]
    R["The region, one Battle"]
    K["Who is who"]
  end
  C <-->|"datagrams: keys and pictures"| R
  C <-->|"one stream: what must arrive"| K
  R --> D[("Storage")]
  K --> D
```

**`OutpostServer.exe` has no window** (built, [ADR-028](ADR/ADR-028-server-program.md)). It builds on `NeuronCore`, `NeuronServer`, `GameCommon` and `GameLogic`, and on nothing of the client.

**It plays one region, and everybody meets there.** That is the decision for one crowd in one place ([09](09-Shared-Universe.md#when-there-are-thousands)). Claude proposed a region for each commander or group, because friends who are not equally far in the story hold back each other's Raiders ([below](#the-next-part-of-the-story)). **That was not agreed, and is not built.**

**Storage is never waited for.** The ticks hand a changed commander to another thread, which writes it. A slow disk may delay a save and never a fight.

### What goes where

| Datagram | Reliable stream (built) |
|---|---|
| Keys for flying and fighting | Version, how far you are, and the answer: welcome, full, or another version |
| Pictures of ships, Raiders, shots and attacks | The record of your commander, when you arrive and after each change: finds, parts, story, practice |
| Level, skill points and what is fitted, because the client needs them to calculate your ship ahead | What you do in the station: fit, give, pay |
| | Your account: passkeys, the recovery code, signing in |
| | Later: names of others, short calls, selling, trading, and the address of the next server |

**Why not everything over a stream:** one lost packet holds up everything behind it in the same stream. That is right for a trade, and wrong for a fight.

**It saves about a fifth of the traffic.** That was not the reason. The three limits above were.

**Its price is a new kind of mistake.** A picture can arrive before the news that a find was fitted. So each picture says which record it belongs to, and the client waits for the matching one.

### Playing alone

**Decided: everybody always plays on a server, also alone.** There is one commander and one truth, and nobody plays when the server is down. Claude had advised against it: the game would still exist when the servers no longer do.

**Built.** The game goes to one server and nowhere else ([ADR-036](ADR/ADR-036-passkey-to-play.md)). On the computer with the address of that server it starts it ([ADR-031](ADR/ADR-031-own-server.md)). The server remembers you ([ADR-032](ADR/ADR-032-server-memory.md)). The server inside the game is only for the fight of F10.

**The commander from your files moves to the server once** (Claude, not confirmed). A server takes what the game brings when it does not know you yet. Those files can be changed by hand, so before strangers play everybody has to begin at level 1, and the game has to say so before.

## In which order

Each step is useful without the next one, and the game keeps working after each.

| Step | What | What it buys | Done when |
|---|---|---|---|
| **1. A program of its own** (built) | `OutpostServer.exe`. It runs on your own computer, and the game starts and stops it | The fight no longer depends on somebody's screen, and we measure what a real server costs | Simulated players fly over the real network, and 99 of 100 ticks are on time ([measured](ADR/ADR-028-server-program.md#measured)) |
| **2. The stream** (built) | The right half of the table above | New parts of the story no longer make every picture larger, a wrong version says so, and nothing that matters gets lost | The story is played from start to end with 10 of 100 messages lost, and nothing is missing or doubled |
| **3. A server you can trust** (built) | The client checks the certificate | Nobody can pose as the server. **Without this step a key or a password may not be sent** | A test server with a wrong certificate is refused |
| **4. A server that remembers** (built) | Storage, and a secret key for each installation of the game | The large hole is closed, with no sign-in and no personal data | The server is switched off in the middle of a fight, and nobody loses more than a minute |
| **5. Accounts** (built) | A passkey of our own, a recovery code, and a name. No Microsoft accounts (decided) | Your commander on a second computer, and a way back when the first one breaks | You sign in on a second computer with your phone, and your commander is there |
| **Then** | Two regions, the crowd, the frontier | | [19](19-Servers.md#in-which-order), from step 3 |

**Steps 1 and 2 come before the part of the story that is finished now** (decided). Each part adds fields to the introduction, the picture and the two files. What is added before step 2 has to move later. **The first server runs on Stefan's own PC** (decided). It is free and quick to test, and others can only play while that PC is on and can be reached. **Steps 3 and 4 were built right after,** because a commander can only live on a server that remembers them (decided).

### How steps 3 and 4 were built

How they work is in [ADR-032](ADR/ADR-032-server-memory.md). Two things are different from the first plan. The client remembers the key of a server, and there is no certificate from an authority, because a server at home has no name on the internet. That comes when a server runs somewhere else. And the secret is made by the client.

### How step 5 was built

How it works is in [ADR-035](ADR/ADR-035-passkeys.md). Stefan does not want Microsoft accounts. So the server keeps the public keys of passkeys itself, under the domain `zwaliebaba.com`. Since [ADR-036](ADR/ADR-036-passkey-to-play.md) everybody needs one, and after the first account everybody needs an invitation.

**Still to do before strangers play:** a website that gives out invitations by mail, a way to ban somebody, names that are unique, everybody beginning at level 1, and a first contact that does not have to be trusted.

### The next part of the story

**It needs no change for the two programs,** and waits for steps 1 and 2. Read on the branch on 1 January 2027: the server decides every step of it, from the Raider that gets away to the list on the wall, and the client only remembers which page is open. A server program takes it along without a change. What it has to remember goes into the record, and no longer into the picture.

**What it shows is that one region is getting too small for two stories.** How Raiders are shared when more commanders fly there is decided later (Stefan, 1 January 2027). There are three places for Raiders in the whole region. When you look for the hiding place, the patrol stops for your friend as well, and whoever still hunted it is told the way. A friend who is still in the first evening keeps the patrol away from you. Alone nobody notices.

**What every new part has to keep to, from now on:**

1. The server decides it, in `GameLogic`. The client only asks.
2. What has to be remembered is in `Story` or `Belongings`, and nowhere else.
3. `IsPossible` knows the new values, and the version of the messages goes up.
4. The largest picture with four commanders still fits in 1,100 bytes, and a test says so.

## Weak points of this plan

- **Nothing of it makes the game more fun,** and steps 1 and 2 change nothing that you can see. Two builds without a playtest is a lot for a hobby.
- **The delay was judged by one person, once.** Stefan tried a fight with 100 milliseconds added, and it still feels good. Above that nobody knows, and a player on another continent has more.
- **When the server is down, nobody plays,** not even alone. That is the price of the second decision.
- **Four commanders is the limit of the one region,** and a fifth is turned away. The crowd of the decision needs the work in [19](19-Servers.md#what-a-crowd-costs).
- **A key on a computer can be stolen like a password,** by any program that runs as you. For a game without money that is acceptable. With trading it is not. A passkey cannot be stolen that way, but a computer that is signed in can be used by such a program.
- **Who runs the server** when it is no longer Stefan's own computer, updates Windows on it, and restores a backup, is not answered. It is a job that does not end.
