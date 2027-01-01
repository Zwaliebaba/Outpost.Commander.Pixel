# Client and server

Status: 1 January 2027. Stefan asked how client and server are going to be managed. **What stands under [Today](#today) was read in the code on that day. The plan after it is proposed,** except where it says decided or built. What thousands of players need is in [19-Servers.md](19-Servers.md). This document is about the way from one program to two.

## In short

- **The rules are on the right side already.** The server decides the flying, the fight, the Raiders, the story and the finds. The client sends keys and draws.
- **The memory is on the wrong side.** How far a commander has come is in two files on the player's own computer, and the server believes what the client says about it.
- **The server was only a part of the game.** Since 1 January 2027 there is also a program of its own. Without it, the server runs inside your own copy, and with friends it runs inside the copy of whoever pressed F2.
- **Everything between two computers goes over QUIC.** Keys and pictures are datagrams, which may get lost. Who you are, what you own and what you do in the station go over a reliable stream beside them, since 1 January 2027. Alone nothing goes over a network: the same messages are handed over inside the program.

So the work is not to move the rules. It is to give the server a program, a memory, and a way to know who is talking.

**Decided by Stefan on 1 January 2027:** the program and the reliable stream are built first, before the next part of the story goes in. And your commander always lives on a server, also when you play alone.

## Today

```mermaid
flowchart LR
  subgraph one["OutpostCommander.exe, of whoever is the server"]
    C1["Client: keys, picture, sound"] <-->|"messages in memory"| S["Server: rules, 120 ticks a second"]
    C1 --- F1[("commander.json, story.json")]
  end
  subgraph two["OutpostCommander.exe, of a friend"]
    C2["Client"] --- F2[("commander.json, story.json")]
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
| **How far you were when you join** | **The client tells it, from its files.** The server only checks that it is possible | **Server, from its own storage** |
| **Saving** | **The client, from what the server showed it last** | **Server** |
| **Who you are** | **Nobody.** There are no names and no keys | **Server** |
| When the region ticks | The picture loop of whoever is the server. A hitch on that screen slows the fight for everybody | A program with nothing else to do |
| What is selected, panels, camera | Client | The same |
| Sound | Client. It compares two pictures and hears the difference | The same |
| Texts, and which line is shown | Client, from what the server says about the story | The same |
| Rocks | Both build them from one seed | Both, and the server sends a checksum when you join |

### What a player could cheat with

| | Alone | On the server of a friend |
|---|---|---|
| **Change `commander.json` or `story.json`** in a text editor | Works, up to the highest level with every find. It harms nobody | **Works just as well.** This is the large hole |
| **Save a ship that is about to be lost.** Press F1 or close the game before the last hit, and the fitted finds are still yours | Works | Works, and the ship is gone for the others at once |
| **Go back** to an older copy of the files | Works | Works |
| Fly faster, hit harder, load faster | Does not work | Does not work. One command is played for each tick, however many arrive |
| See Raiders behind rocks | | Hardly. The server does not send them, except their shots within 460 units and the marks of their attacks. Every friend is always sent |
| A program that plays for you | | Works, and no server can rule it out |
| Pose as the server, or sit in between | | **Works.** The client accepts any certificate |
| Take all four places and do nothing | | Works. Nobody has to say who they are to get one |

### What goes over the network

| | Message | How often | How large |
|---|---|---|---|
| To the server | Keys: every command that is not confirmed yet, at most 64 | 60 times a second | 7 bytes, and 12 for each command |
| | *Stream:* hello, with level, skills, finds, parts and story | Once | 53 bytes |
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
    L["The same server code, until step 4"]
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
| | Later: who you are, names, short calls, selling, trading, and the address of the next server |

**Why not everything over a stream:** one lost packet holds up everything behind it in the same stream. That is right for a trade, and wrong for a fight.

**It saves about a fifth of the traffic.** That was not the reason. The three limits above were.

**Its price is a new kind of mistake.** A picture can arrive before the news that a find was fitted. So each picture says which record it belongs to, and the client waits for the matching one.

### Playing alone

**Decided: everybody always plays on a server, also alone.** There is one commander and one truth, and nobody plays when the server is down. Claude had advised against it: the game would still exist when the servers no longer do.

**It starts with step 4,** because a server that forgets everybody is no place to live. Until then the game keeps the server inside, with the same code, and your files stay on your computer. After that the server inside goes, and the two files with it.

**Not decided yet:** whether the commander from your files may move to the server once. Everything in those files can be changed by hand, so the safe answer is that everybody begins again at level 1. The game has to say so before, and not after ten hours.

## In which order

Each step is useful without the next one, and the game keeps working after each.

| Step | What | What it buys | Done when |
|---|---|---|---|
| **1. A program of its own** (built) | `OutpostServer.exe`. It runs on your own computer. F2 stays for now | The fight no longer depends on somebody's screen, and we measure what a real server costs | Simulated players fly over the real network, and 99 of 100 ticks are on time ([measured](ADR/ADR-028-server-program.md#measured)) |
| **2. The stream** (built) | The right half of the table above | New parts of the story no longer make every picture larger, a wrong version says so, and nothing that matters gets lost | The story is played from start to end with 10 of 100 messages lost, and nothing is missing or doubled |
| **3. A server you can trust** | The client checks the certificate | Nobody can pose as the server. **Without this step a key or a password may not be sent** | A test server with a wrong certificate is refused |
| **4. A server that remembers** | Storage, and a secret key for each installation of the game | The large hole is closed, with no sign-in and no personal data | The server is switched off in the middle of a fight, and nobody loses more than a minute |
| **5. Accounts** | Signing in with a Microsoft account, and names | Your commander on a second computer, and somebody to ban | Before strangers play |
| **Then** | Two regions, the crowd, the frontier | | [19](19-Servers.md#in-which-order), from step 3 |

**Steps 1 and 2 come before the part of the story that is finished now** (decided). Each part adds fields to the introduction, the picture and the two files. What is added before step 2 has to move later. **The first server runs on Stefan's own PC** (decided). It is free and quick to test, and others can only play while that PC is on and can be reached. **Steps 3 and 4 wait until somebody outside your home plays,** because from then on a server has to run somewhere and costs money every month. Until step 3 is there, a server stays on your own network.

### What steps 3 and 4 take

- **The certificate.** Now the client sets [a flag that Microsoft calls dangerous](https://github.com/microsoft/msquic/blob/main/docs/api/QUIC_CREDENTIAL_CONFIG.md). Without it Windows checks the certificate by itself, and needs a real one for the name of the server. So we need a name on the internet, and something that renews the certificate. The field where you type an address takes only digits and dots, and has to take names. For a server at home the client can remember a fingerprint instead.
- **The key.** On first contact the server makes a long random secret, and the client keeps it, protected by Windows. The server stores only a hash of it. Whoever loses the computer loses the commander, until step 5 connects a key to an account.
- **One record for each commander.** Now level and story are in two files that are written one after the other. On the server they are one record, written as a whole. When and what is in [19](19-Servers.md#what-is-written-down-and-when). A file database would do at first, but only Microsoft packages are allowed, so it is SQL Server Express or plain files. Not chosen yet.
- **Who leaves in a fight.** The ship stays for about ten seconds and can be lost. Otherwise pulling the plug is the best defense. Whoever really loses the connection pays for it too, and that is the price.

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
- **Until step 4 there are two ways to play.** They share all rules and messages, but a mistake in the real network does not show up when you play alone.
- **Four commanders is the limit of the one region,** and a fifth is turned away. The crowd of the decision needs the work in [19](19-Servers.md#what-a-crowd-costs).
- **A key on a computer can be stolen like a password,** by any program that runs as you. For a game without money that is acceptable. With trading it is not, so step 5 comes before trading.
- **Who runs the server** when it is no longer Stefan's own computer, updates Windows on it, and restores a backup, is not answered. It is a job that does not end.
