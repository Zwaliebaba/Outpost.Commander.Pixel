# ADR-035: Passkeys of our own

2 January 2027. Accepted. Stefan decided that there are no Microsoft accounts, that players sign in with a passkey that our own server knows, and that the domain is `zwaliebaba.com`. Everything else here is chosen by Claude and not confirmed, above all how somebody gets back in who lost a device.

## Context

A commander belonged to a secret in `servers.json` ([ADR-032](ADR-032-server-memory.md)). Whoever lost the computer lost the commander, and nobody could play theirs on a second one. A password would have to be thought up, typed and stored. A passkey is a pair of keys: the device of the player keeps the private one, and the server gets the public one, which is worth nothing to a thief.

## Decision

**The secret of the computer stays.** It is how a computer is remembered, so nobody is asked for a finger each time the game starts. An account is added to the file of a commander: a name, the public keys, the hash of a recovery code, and the hashes of up to eight computers that are signed in. Since [ADR-036](ADR-036-passkey-to-play.md) nobody plays without one.

**The game asks Windows, through `webauthn.dll`** (`NeuronClient/PasskeyPrompt`). Windows shows its own window, and the passkey is in Windows Hello, in a phone or in a hardware key. It waits on a thread of its own, and the game goes on.

**The server checks it itself** (`NeuronCore/Passkey`), with the cryptography of Windows and no library. It takes ES256 and RS256, and always wants a PIN, a face or a finger. The counter of a passkey is not looked at, because synced ones have none. What make of device it is, is not asked.

**A sign-in is good for one server only.** All servers use the same domain, because Windows lets a passkey be used only for the domain that it was made for. So a bad server could ask a good one for a question, hand it to a player, and sign in with the answer. That does not work, because what is signed is the SHA-256 of the question of the server and the mark of the server's certificate **that the game itself saw**. The good server expects its own mark there. No account server is needed for that.

**The domain is a name and not an address.** The game and the server write `zwaliebaba.com` into what is signed. That the server is at `outpost.zwaliebaba.com` has nothing to do with it. **It can never change,** or every passkey is worthless. It is in `GameCommon/AccountMessages.h`.

**There are two ways back in:** up to eight passkeys, and a recovery code of 20 letters (100 random bits). The code is shown once, the server keeps only its hash, and it stays good until a new one is made. The screen says so as long as there is only one way.

**An `AccountDesk` in `GameLogic` answers one question at a time,** over the reliable stream. A question of the server is good for five minutes and for one answer. Each connection gets one answer every quarter of a second, so guessing a code is hopeless.

**Signing in connects again.** The server adds the computer to the account, and the next hello finds the other commander. What was on this computer stays behind, so the game wants the choice twice when that commander had come further than the start and has no account.

**The same commander twice:** the newer connection wins, as before. The older game is told `Elsewhere` now and does not come back by itself. Otherwise two computers would push each other out forever. Enter takes the commander back.

## Consequences

- **A passkey in Windows Hello does not help on another computer.** One in a phone or a hardware key does, and the code does. The screen says that where a passkey is made.
- **Starting over with F4 keeps the account.** The commander is new, and the way in is not.
- **Signing out the other computers** leaves only this one. A computer that was signed out is somebody new until it signs in again.
- **Whoever sits at a computer that is signed in can add a passkey** or make a new code, without showing an older one. So a stolen computer has to be signed out from another one.
- **A passkey belongs to one server.** The same player makes another one on another server, and Windows lists them under one domain.
- **Nobody can be banned yet,** and names are not unique and not shown to others.
- **The first contact with a server is still trusted,** and a new player still brings the commander from their own files once ([ADR-032](ADR-032-server-memory.md)).
- The name is personal data, and is in the file of the commander. Nothing else about a person is asked.
- **No machine of ours can show a finger.** The tests have a device of their own that signs with a real key (`Tests/NeuronCoreTests/TestAuthenticator.h`), and the check is tested with the example of the W3C. The whole way through the game is played with a stand-in for Windows ([ADR-036](ADR-036-passkey-to-play.md)). The window of Windows itself is only tested by hand.
