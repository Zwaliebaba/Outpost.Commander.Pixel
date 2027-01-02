# ADR-036: One server, and a passkey to play

2 January 2027. Accepted. Stefan decided that the game always connects to one server, `outpost.zwaliebaba.com` (first 10.0.0.127, changed on the same day), that nobody plays there without a passkey, that the first account owns the server and gives out invitations that work once, that F1, F2 and F3 are gone, and that the test keys are not in a version for others. How it works is chosen by Claude and not confirmed.

## Context

Players chose a server by typing an address, and an account was something extra ([ADR-035](ADR-035-passkeys.md)). So a server could not know who its players are, and nobody could be kept out. Registering must not need a password, a mail or a website yet, and must be able to get them later, when there are a thousand players and not three friends.

## Decision

**The address is in the code,** as `SERVER_ADDRESS` in `GameCommon/ServerProgram.h`. It is the name `outpost.zwaliebaba.com`. Windows looks it up at every try, on a thread of its own (`NeuronCore/AddressLookup`), so the server can move to another computer without a new build. Only IPv4 addresses count. A name that nobody knows has its own message. `--server <name or address>` goes before it, for a test server and for the check of the workflow. Passkeys are for `zwaliebaba.com` and do not depend on it. There is no screen to choose one.

**The game starts a server only on the computer that has the address** ([ADR-031](ADR-031-own-server.md)). It finds out by asking Windows for a socket at that address (`NeuronCore/OwnAddress`). Everywhere else it only connects. On the computer with the server it goes through 127.0.0.1, so that no firewall, VPN or network card can be in between.

**There is no game without the server.** A screen says why there is none, and the game tries again every three seconds. It stops trying when the commander plays on another computer, or when another server than before answers.

**Whoever has no account gets as far as the desk.** The server answers the hello with `NeedsPasskey`. Such a visitor has no ship and takes no place, and can only make an account or sign in. After that the game connects again and plays. Only a server with a memory asks for this. Simulated players and F10 have none.

**Making the passkey is the registration:** a name, and the window of Windows. Right after it the server makes a recovery code and the game shows it, because that is the moment at which a player has only one way in.

**A passkey is asked for once on each computer,** and not at each start. The secret of the computer does the rest ([ADR-032](ADR-032-server-memory.md)).

**An account begins with a passkey.** A commander who had only a recovery code makes a passkey first.

**The first account is the owner.** On a server that has accounts from before there were owners, it is the first of them that comes back. The owner makes invitations in the account screen, at most 20 that nobody used yet. One has 12 letters (60 random bits), is shown once, and the server keeps only its hash. It is looked at before Windows makes a passkey, and used up when the account is there. So a player who stops halfway has not lost it.

**Where invitations come from is one place,** `HasInvitation` and `TakeInvitation` of the archive. A website that mails a code to whoever registers can be a second source, and the game does not change for it. Better still, that website makes the passkey itself, because it has the same domain.

**The commander from before moves along.** What the server knows of this computer belongs to the new account. When it knows nothing, it takes what the game has in its files, once, when the account is made.

**The account screen is behind Esc and then Enter.** It has no key of its own. Signing in as somebody else is only possible at the desk.

**The test keys F4 to F8 and F10 work in a Debug build, and in Release only with `--test-keys`.** F10 is a switch now and brings you back. F9 and F11 are for everybody.

**The workflow plays it with a stand-in for Windows Hello,** `Build/TestPasskey.cpp`. `Build/CheckOwnServer.ps1` copies the game to a folder of its own, compiles the stand-in there, and presses the keys. It is in no project, so no build of the game can contain it.

## Consequences

- **The first who comes to a fresh server owns it.** So the owner has to register before anybody else knows the address. There is no way in the game to give the server to somebody else.
- **Without the server nobody plays,** also not alone. That was decided on 1 January, and now it is true.
- **Whoever controls the name sends the players somewhere.** A game that has been there before notices, because it knows the mark of the server. At the first contact it does not.
- **Moving the server to another computer gives it another mark,** and every player has to take the old one out of `servers.json` ([ADR-032](ADR-032-server-memory.md)).
- **The server says yes to every passkey it knows, and cannot say no to a person yet.** Banning is not built, and names are not unique.
- **An owner who loses every passkey and the code is locked out,** and nobody can invite any more. The files of the server are the way back.
- Another game can still be made to trust a stand-in by whoever controls that computer. It only harms the player there, because the server checks the signature and not the device.
- A new player can still bring a changed file as their commander, once ([ADR-032](ADR-032-server-memory.md)). With invitations that is somebody the owner knows.
- The version of the messages went up to 27.
