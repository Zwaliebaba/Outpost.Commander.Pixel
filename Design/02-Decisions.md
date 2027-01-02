# Decisions

Status: 2 January 2027. **Only what stands here is settled.** Everything else in `Design/` is a proposal, also when it is built. A new decision is added here first, and then worked into the document it is about. When a decision is replaced, it moves to [Replaced](#replaced). Where two documents disagree, this one is right.

All decisions are Stefan's. *Proposed by Claude* means that he agreed with a proposal. The dates are in December 2026, and *1 Jan* is in 2027. What is still open is in [18-Plan.md](18-Plan.md#open-questions).

## The game

| Decision | Reason, and what was rejected | Date |
|---|---|---|
| **The brief:** a space RPG in pixel art, isometric, 640 pixels wide, with tasks, collecting, fighting and building ships. Fun means Fantasy, Discovery and Challenge | The start of the project | 30 |
| **Expression is not a fourth pillar** | Follows from fixed hulls. Reopen it if ship building gets more depth | 30 |
| **You control only the ship.** Outpost and crew are interactive screens | Effort goes to flying, building and exploring. Rejected: walking around as the commander | 30 |
| **Length:** 10 to 15 hours | Rejected: 5 to 6 hours; 25 hours or more | 30 |
| **Difficulty:** one level, with separate aids that the player can switch on | Rejected: easy, normal and hard; no options | 30 |
| **Keyboard and mouse first** | Rejected: controller first; both equal | 30 |
| **English first,** with room in the panels for longer words | Rejected: English and Dutch from the start; English only | 30 |
| **It stands alone** and matches no earlier Outpost:Commander game or story | | 30 |
| **The reference is a book series,** Vaughn Heppner's The Lost Starship and its sequels, not a game | | 30 |
| **The repository stays public,** story included | | 30 |

## Flying and fighting

What it means in play is in [03-Flying-and-Fighting.md](03-Flying-and-Fighting.md#what-is-settled).

| Decision | Reason, and what was rejected | Date |
|---|---|---|
| **The way of fighting is settled.** Turn with A and D, select, 1 for the automatic attack, abilities by hand, and Raiders that come to you, stay and face you. Hits show as numbers, and a badly damaged Raider runs once; those two were added by Claude, and were in what he played. The numbers can still be tuned | Stefan, after playing: "This is fine now. Well done. Can we fix this as the new way of working?" It ends every older way of fighting | 31 |
| **One way to fight,** everywhere. Fly as in EverQuest, attack with the action bar, and the normal attack goes by itself | Three ways side by side were played first. The nose does not follow the target. That one key switches the attack on and off, and that the abilities stay by hand, is how we read "like EverQuest" | 31 |
| **You select, look closer and pull,** as in EverQuest, before you attack | The rules and numbers stay proposed. Since 1 January Raiders call each other, so pulling has a use | 31 |
| **Steering.** A and D turn the ship, W flies and S goes back. A click selects. No sliding sideways for now | Rejected: keys that give a direction on the screen | 30, 31 |
| **The ship stops when you let go of W,** Raiders stay and face you, every hit of the cannon counts, and Raiders hit less hard | Four repairs in one step, because none of them worked alone ([17](17-Playing-and-Testing.md#why-the-whole-first)). Rejected: keeping the drift; changing the plan first | 31 |
| **No pause in any fight,** also not in your own assignments | One way of fighting everywhere, and nobody can stop a shared universe | 30 |
| **Heat and cover are the source of tactics:** heat gives you away, and large bodies block shots and scanners | Light and shade are only for the looks. The rules and numbers stay proposed | 30 |
| **The crew talks in a fight and takes no orders,** and the officer on duty decides what E does and what is called out. You choose that officer before the fight. *Not built* | No extra key. Four crew orders were too much | 30 |
| **Everything is solid, also other players.** You fly around the station and the wrecks, Raiders push each other apart, and players bump into each other. Docking stays as easy as it was | Until then a ship only stopped at rocks and at Raiders. Against Claude's advice, which was to keep flying through other players, because somebody can block a dock. That touching does no damage, that nobody can push somebody else, and that a parked ship makes room at the dock are choices by Claude | 2 Jan |
| **The station repairs only after the fight,** and the strong Raiders wait further from the dock | Stefan came home five times in the middle of his fights, and went back whole some seconds later. The seconds, the distance and what was measured are in [11](11-Station.md) | 2 Jan |
| **Raiders recover slowly when you break off the fight** | Otherwise somebody who flies home and back wears every Raider down for nothing. The speed was chosen by measuring ([11](11-Station.md)) | 2 Jan |
| **Fewer asteroids:** less than half are left. That those near the Raiders' posts stay is our choice | After playing | 31 |
| **A log of the fight** | To find out why something does not work, instead of trial and error | 31 |

## Growing, finds and ships

| Decision | Reason, and what was rejected | Date |
|---|---|---|
| **Levels and limits, as in EverQuest.** Skills improve through use, a level sets their limit, and both make the ship stronger. Raiders and regions get levels | Against Claude's advice. Rejected: practice that only opens new ways; small numbers of at most 20%. The rules in [05-Levels-and-Skills.md](05-Levels-and-Skills.md) stay proposed | 31 |
| **The first step of it:** levels 1 to 5, six fighting skills and Raiders with levels. Raiders that call each other wait for step 2 | | 31 |
| **The second step of it: Raiders that call each other** ([04](04-Raiders-and-Tactics.md#choosing-your-fight)), after he had stayed away from one that looked too strong. That the first evening stays without them, where the camp stands and all the numbers are chosen by Claude | If he had never avoided one, something else in the fight would have come first | 1 Jan |
| **Carry four finds, use three.** Storage at the outpost, one find each on the nose, the spine and the stern, changed only at home | The nine finds and the other numbers in [06-Finds-and-Fitting.md](06-Finds-and-Fitting.md) stay proposed | 31 |
| **Fitted parts are small and in the colors of the ship,** in flight and in the hangar | The first ones were "way too visible" and did not make the ship look nicer. Rejected: showing them only in the hangar; not showing them at all | 1 Jan |
| **Ordinary Raiders leave small parts,** in a separate locker. For errands and later for making things, not for fitting | Rejected: only wrecks hold something. Built together with the [first errand](11-Station.md#the-first-errand) | 31 |
| **Items in the full EverQuest style:** containers, mass, selling, and trading between players. Only the first step is built: the locker with small parts from Raiders, and the first errand | How it works in [20-Items-and-Trade.md](20-Items-and-Trade.md) is proposed. The hold for four finds and the locker for small parts stay | 1 Jan |
| **Commanders trade everything except relics, things of the story, and finds that were fitted once.** *Not built* | Later EverQuest does this too. Rejected: finds never, which Claude advised; every find always | 1 Jan |
| **Loot never lowers the shield.** What is in the hold only makes the ship slower | Stefan, after playing: it does not make sense. Replaces a quarter of the shield for each find, his choice of 31 December. What it does to the fights is in [06-Finds-and-Fitting.md](06-Finds-and-Fitting.md#the-hold) | 2 Jan |
| **Mass only slows the ship,** as in EverQuest | Rejected: also seen from farther away, which Claude advised; paid with the shield | 1 Jan |
| **Everything has a name that fits a spaceship,** and never a word such as *bag* | The list of names is proposed in [20](20-Items-and-Trade.md#the-names) | 1 Jan |
| **Equipment on fixed hulls** | Far less art and easier to balance. Rejected: modules on a small grid; free-form | 30 |
| **A destroyed ship becomes a wreck that you can recover.** Blueprints and crew are never lost | Failure creates the next quest. Rejected: return to the last save; permanent loss | 30 |
| **When the ship is destroyed you steer the escape pod** for a few seconds while its jump drive charges, and then it jumps to the station | A message alone says that the crew is safe and lets you do nothing. Rejected: flying the whole way, at least nine seconds of empty space after every defeat; a jump at once, which is the message with a nicer picture | 1 Jan |

## Many players

What follows from it is in [09-Shared-Universe.md](09-Shared-Universe.md).

| Decision | Reason, and what was rejected | Date |
|---|---|---|
| **Many players in one universe.** This is what the client and the server are for | Rejected: one player with a clean split; a few friends together | 30 |
| **Shared space, own story.** Everyone flies the same regions and can meet; outpost and assignments are your own | Rejected: one war for everyone; own space with a shared base | 30 |
| **On day one** you find traces of others, such as beacons and wrecks, and can fight side by side. Everyone gets their own find | | 30 |
| **Players do not attack each other on day one.** Later they interact more, and there may be regions where you can fight other players | Everyone serves in Farshield. Rejected: fighting each other everywhere; only in marked regions, from the start | 30 |
| **After the story, a frontier that shifts.** Raiders take and lose regions, signals move, and all commanders push the front together | | 30 |
| **Thousands of players, in a universe of int64 by int64.** They begin close together and spread out over time | The game has to be able to grow into that | 1 Jan |
| **Three words.** The *universe* is everything there is, shared by all. A *region* is the place you fly in, and has a name, such as the Belt. A *sector* is the int64 address of a place, and players never see it | "World" meant all of these, and in a space game it is read as a planet | 1 Jan |
| **One crowd.** Any number of commanders can be in the same place. You see the nearest 30, and the game may slow down in a very large battle | Against Claude's advice. Rejected: copies of a place with about 40 in each; a queue at the door | 1 Jan |
| **The sectors are built now, and the servers stay a design** | Positions get into messages and files, and are cheap to change only now. The servers in [19-Servers.md](19-Servers.md) are proposed | 1 Jan |

## Story

The whole plot is in [10-Story.md](10-Story.md). **These rows give it away.**

| Decision | Reason, and what was rejected | Date |
|---|---|---|
| **A simple plot with few turns.** So no suspicion falls on Halden | Rejected: an attack plan in Halden's handwriting that looks like treason and is not. That this is a rule for the rest is our reading | 31 |
| **Tone:** hopeful frontier with a dark secret | Rejected: heroic adventure; lonely and mysterious; dry humor | 30 |
| **You serve Farshield.** It is simply good, and did not know why the outpost was lost | Rejected: it kept that quiet; one officer knew. Rejected names: StarWatch, too close to the books; StarShield, a military network of SpaceX; Outer Watch. No trademark check done yet | 30 |
| **You choose a name and a portrait.** The crew does the talking and you answer with short choices. *Not built* | Rejected: a fixed character; never seen or named | 30 |
| **The Raiders are evil aliens who want Earth.** The station was only in their way, and they looked for nothing there | Rejected: a raid to get the device; Raiders who were hiding you | 30, 31 |
| **The Raiders are not strong enough yet.** Earth pushed them back before. A stronger outpost keeps them from attacking | | 31 |
| **The people of the station were all taken,** months ago, for what they know, and can be freed later. Halden, the last commander, is one of them | Rejected: they left through the device; they died defending it. For Halden: died in the raid; fate unknown | 31 |
| **The station is a safe home.** The danger is in the Belt and beyond, and you bring home what you find | Rejected: the station as the first dungeon | 31 |
| **Part 1 ends with the jump, on a cliffhanger.** The prisoners' deck is empty when you get there, and you do not find Halden | It keeps the suspense for longer. Rejected: one survivor whom you bring home; finding Halden at the Raider outpost | 31 |
| **The player does not know that an old race exists** until a device is found, after several assignments. Trying it leads to a completely different part of the galaxy | | 30 |
| **The old race left two things:** travel to the other side of the galaxy, and talking faster than light | From Stefan's storyline | 30 |
| **The old race is called the Quiet.** Their fate stays a mystery | Rejected: the Raiders wiped them out. Rejected names: the Wayrights; the Lamplighters. The Raider that jams is called Static to avoid confusion | 30 |
| **You find the Quiet by missing noise on the scanner.** The patches are visible from the first hour and mean something only after the device is found | Rejected: only through the devices | 30 |
| **After the jump you are stranded for a while** | Trying the device is a real risk. Rejected: traveling back and forth at once | 30 |
| **You meet a friendly living people** there, who use the old devices without understanding them | Rejected: alone there; a people you can't trust | 30 |
| **You fight old machines** there, that guard their place and never chase you | Rejected: living enemies. How they fight is proposed | 31 |
| **You come back during part 2,** stronger and with something the Raiders do not have | Proposed by Claude | 31 |
| **The crew comes home in a transport that you escort** | Rejected: carrying them in your own hold. The rules of the escort are proposed | 31 |
| **The Raider attack is always stopped.** Then you decide who gets the devices, which changes the closing scenes | Rejected: one fixed ending; a war you can lose | 30 |
| **The last battle is built at your station first.** The Raiders' yard and Earth's door stay in the design for later | | 31 |
| **The station needs a breaker** from a wreck before its lamps come on | Stefan's idea. How it works is ours | 1 Jan |
| **The start goes step by step.** *Replaced by the simple start, the same day* | After playing: "the story is a bit messy". Rejected: only explaining it better, and locking nothing. What was learned is in [21](21-Clear-Start.md) | 1 Jan |
| **The start is eight screens:** one question, one person who talks, one action at a time. The finds come right after it, and the other people, parts and errands later | After playing the steps: "There are too much topics running in parallel", "Keep it simple with not too many people you can talk to". How it works is in [22](22-Simple-Start.md) | 1 Jan |
| **After the evening the game opens up bit by bit:** one message at a time, abilities one by one, and the price of a find before you take it. **The first fight has one tactical action and a victory with a moment of its own, the mystery is read and seen instead of told, and coming home with finds is a reward before the hangar opens** | Asked for after playing the eight screens. How each of them is done is chosen by Claude, in [22](22-Simple-Start.md#after-his-first-game) | 1 Jan |
| **The start looks and reads better in six points:** nothing important behind the box, the station comes alive in steps, clear moments in a fight, the station over the whole screen, shapes besides colors, shorter and more natural lines | Asked for after playing it again. How each of them is done is chosen by Claude, in [22](22-Simple-Start.md#his-second-round) | 1 Jan |
| **The next part is built as drawn:** follow a hurt Raider to where they hide, choose left or right, and bring a key home ([23](23-Where-To.md)). `R` no longer calls new Raiders in the story | After the last find there was "nothing else to do". Rejected: only the chase first; changing the story | 1 Jan |
| **The courier part is built as drawn:** find it in the dark part of the map, tow it home, and send it on to Earth ([26](26-The-Courier.md)) | Rejected: keeping the courier as a second ship; changing the story first | 1 Jan |
| **The tow teaches what the Heat store is for:** towing makes heat, the Heat store hides you, and a ring shows from how far you are seen ([26](26-The-Courier.md#what-the-tow-teaches)) | The story is a tutorial, so every part has to teach something new about playing. He thought of the new finds himself. The numbers are ours | 2 Jan |
| **Loot gets a use: a second ship from scrap, built as drawn** ([27](27-A-Ship-From-Scrap.md)). The call sign that fools Raiders gets its real use later, in the search for the crew | There was nothing to do between the parts of the story. Rejected: without the call sign; playing first; another use for loot. The details and numbers are ours | 2 Jan |
| **The caller is out of the start, and comes later** | "We need to remove the phone, that comes later." Tried before, the same day: the first Raider leaves it, and then the third | 1 Jan |
| **Fuel for the station comes later,** in question 2: once, from ice, and it starts the workshop. Built with the [second ship](27-A-Ship-From-Scrap.md) | Proposed by Claude. Rejected: mining and making fuel before the first evening can go on, because nobody has learned to fight by then | 1 Jan |
| **The story until the courier leaves takes about five hours,** and a player may get stuck until they are stronger. The search for the crew waits for it ([29](29-Five-Hours.md)) | He was through it in 9 minutes: "maybe we are going too fast". How it gets there is proposed, from his ideas: a larger area, a bigger ship before the key, more mining, and bots after research | 2 Jan |
| **The wall and the Ram before the key are built first,** and the five hours are those of a new player ([29](29-Five-Hours.md#the-wall-as-built)) | Rejected: the larger area and mining first; the whole plan in one go; changing the plan; his own five hours | 2 Jan |
| **A heavy ship that is destroyed is really gone,** and the starter ship is always free, as in EVE. The next one costs the full price, and salvage from the wreck counts towards it. The hull and some parts are destroyed, some modules drop as loot, and the workshop makes the others again ([29](29-Five-Hours.md#next-losing-the-heavy-ship)) | Not built, comes right after the wall. Rejected: about a third of the price; the full price without salvage. What survives is not decided | 2 Jan |
| **Part 1 is being built** | That it begins with the first evening is ours, because everything after it needs the station, the people and the words | 31 |

## Look and interface

| Decision | Reason, and what was rejected | Date |
|---|---|---|
| **Open space.** The [in-flight picture](Images/study-space-flight.png) is the reference: black space, stars, at most a faint grid near the ship | Rejected: the game above a planet's rings; a mix of both; a full-screen grid; lines around stations or shade | 30 |
| **No shadows on a ground plane.** Shade falls only on ships and objects | With a ground shadow it no longer looks like space | 30 |
| **Light and shade are only for the looks** | Rejected: a rule of play | 30 |
| **Ambient object animation.** Powered radar dishes, distress pulses, sparks and rotating loose debris, navigation lamps and changing exhaust | Stefan requested the P1 animations. These visuals follow power and motion while the existing scanner, heat and combat rules carry gameplay | 1 Jan |
| **Sprites are rendered from 3D models,** then touched up | Shadows and facings come from one model. Rejected: everything by hand; an artist or bought assets | 30 |
| **The interface in flight** follows its [reference picture](Images/study-interface-flight.png) | Rejected: less in flight | 30 |
| **Flight HUD feedback.** Resource symbols, distances to known contacts, ability readiness and reasons for silence, cargo slots and the price of a find, one local action at a time | Stefan requested the P0 interface improvements after watching the first minutes. The additions stay in the existing panels and two alphabets. Warnings have priority, and descriptions yield to an action already under way | 2 Jan |
| **One size, 640×360, with two alphabets:** the small one for lists, values and item descriptions, the large one for story, crew talk and warnings | Rejected: a finer layer for the interface; large letters only; a larger picture for everything | 31 |
| **Borderless full screen** at the start | | 30 |
| **A universe map,** built right away and as drawn: the region you are in is open, other regions fold up around it | Asked for by Stefan. Rejected: waiting for the next part of the story, which was our advice, or for a second region; the region as one small dot in a dark universe. [25](25-Universe-Map.md) | 1 Jan |

## Technology

How each is done is in [ADR/](ADR/README.md).

| Decision | Reason, and what was rejected | Date |
|---|---|---|
| **A client and a server.** Six libraries now, in one executable for the time being | [ADR-004](ADR/ADR-004-client-server-libraries.md) | 30 |
| **Every library has its own test DLL,** `<Library>Tests`, in the folder `Tests` | [ADR-004](ADR/ADR-004-client-server-libraries.md) | 30 |
| **Direct3D 12, and every texture is a DDS file** | Uncompressed, because block compression damages pixel art. [ADR-008](ADR/ADR-008-surface-sprites.md) | 30 |
| **One DDS per object, with material, light and normal.** The shader picks the color from the palette | Explosions can light a ship without leaving the palette. Rejected: a color DDS plus a normal map; color only | 30 |
| **NuGet packages from Microsoft are allowed,** and the game is an MSIX package | [ADR-005](ADR/ADR-005-msix-and-microsoft-packages.md) | 30 |
| **The network is msQUIC,** with an adjustable delay to test with | [ADR-007](ADR/ADR-007-two-ships-over-a-network.md) | 30 |
| **The server becomes a program of its own, and gets a reliable stream, before the next part of the story goes in** | Against Claude's advice, which was to do it after that part. Rejected beside it: not before more of the story exists. [24](24-Client-and-Server.md) | 1 Jan |
| **Your commander always lives on a server, also when you play alone** | One commander and one truth. Against Claude's advice: nobody can play when the server is down. Rejected: in your own files when you play alone. How the server remembers them is in [ADR-032](ADR/ADR-032-server-memory.md) | 1 Jan |
| **The game starts and stops its own server** | So that nobody has to start a second program before every game. How it works is in [ADR-031](ADR/ADR-031-own-server.md) | 1 Jan |
| **The first server runs on Stefan's own PC** | Free and quick to test. The price: others can only play while it is on and can be reached | 1 Jan |
| **Players sign in with a passkey that our own server knows, under the domain `zwaliebaba.com`** | No password to store or forget, and nobody else between us and the player. The domain can never change. Rejected: Microsoft accounts; only a design now. [ADR-035](ADR/ADR-035-passkeys.md) | 2 Jan |
| **The game always connects to one server, `outpost.zwaliebaba.com`, and nobody plays there without a passkey** | It was 10.0.0.127 for some hours. A name can move to another computer without a new build. Then the server knows who plays. Rejected: choosing a server by typing its address (F3), and a name with a password. F1, F2 and F3 are gone. [ADR-036](ADR/ADR-036-passkey-to-play.md) | 2 Jan |
| **The first account owns the server, and gives out invitations that work once** | Enough for friends, and no website or mail is needed yet. For a thousand players a website with a code by mail comes later. Rejected: open for everybody; only Stefan's own account | 2 Jan |
| **The test keys stay while Stefan tests, and are not in a version for others** | F4 to F8 and F10. F9 and F11 are for everybody | 2 Jan |
| **Windows 11 and Windows Server 2022 or newer,** for the game and for the server | msQUIC with Windows' own encryption needs it. No Windows 10, no Linux | 30 |
| **Sound is XAudio2 in 3D,** described by `Audio.json` | [ADR-009](ADR/ADR-009-sound.md) | 30 |
| **The new look: Stage 2, the whole home scene,** with the nine answers in [VisualTransformation](VisualTransformation/README.md#decided) | Station, ivory hulls, scanner, *Supplied* when the workshop runs, no lamp ring from afar, grid only in a fight, less motion with the setting of Windows. Rejected: the station first and then play; changing the concept first. Nothing goes into `main` without Stefan's word, and Stage 3 is not decided | 2 Jan |
| **The fight display of the concept:** no window of the target. Name, hull, odds and the attack stand at the Raider, C opens the rest, and shield, hull and heat are at the ship only while there is danger | A fight gives the picture back to space. Rejected: the display with panels of the same morning; deciding after playing | 2 Jan |
| **The new look: Stage 2 goes into `main`, and Stage 3 may be built on the branch** | He looked at it and it is good. Stage 3 needs his word again before it goes into `main` | 2 Jan |
| **All texts and the scenes of the story are in one JSON file per language.** The steps of the story follow with question 2 | Another language must be possible, and a text must be easy to change. Two examples tell what an engine for the steps needs. Rejected: that engine now; everything later. [ADR-025](ADR/ADR-025-texts.md) | 1 Jan |

## Replaced

These were decided once and no longer hold. They are here so that nobody proposes them again without knowing why they went.

| Was | Until | Why |
|---|---|---|
| **A command pause:** real time, but time stops to give orders | 30 | Nobody can stop a shared universe, and there is one way of fighting everywhere. Rejected beside it: pure action; turn-based on a grid |
| **One player.** "Not multiplayer" was in the vision | 30 | Many players in one universe |
| **A tactical grid that carries shadows below the ships** | 30 | It looked like flying over a floor |
| **The Raiders are survivors of the station who were hiding you** | 30 | They are evil aliens, without a twist. Rejected beside it: only one group of them |
| **A locked target and a gun each on 1 to 4** | 30 | Still not satisfying: holding every key won as often as choosing. It had itself replaced a cannon that fired by itself and four crew orders, which were too complex |
| **The nose follows the mouse,** and you dodge and fire by hand | 31 | Fly as in EverQuest. It was "much better" than what came before it. Rejected beside it: flying one way and shooting another; commanding the helm |
| **Drift** after letting go of W | 31 | You flew past what you wanted to attack |
| **A second and a third way to fight,** side by side to compare | 31 | They were compared, and made into one |
| **No experience points or levels,** for the commander or for the crew | 31 | Levels and limits, as in EverQuest. Growth was to come from ships, equipment, crew and knowledge |
| **Halden kept the device's secret** from the Raiders | 31 | The Raiders never looked for the device |
| **Only Halden is still alive,** after thirty years | 31 | The raid was months ago, and the crew can be freed. Rejected beside it: a few people and their children; nobody |
