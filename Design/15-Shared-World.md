# Many players in one world

Status: the points below are decided (Stefan, 30 December 2026). Everything else here is proposed.

- **One world with many players.** This is what the client and the server are for.
- **Shared space, own story.** Everyone flies the same regions and can meet. Your outpost and your assignments are your own. There is no pause in shared space.
- **On day one, players leave traces and can fight side by side, and never attack each other.** You find the beacons and wrecks of other commanders and can help in a fight, and everyone gets their own find. More comes later, and perhaps separate regions where players can fight each other.
- **No fight has a pause**, also not in your own assignments.
- **After the story comes a frontier that shifts.** Raiders take and lose regions, signals move, and all commanders push the front together.

This decision came after most of the design. The rest was made for one player, so this document says what still holds, what breaks, and what to choose first. Until the other documents are rewritten, they describe the one-player version.

## What holds

The Wren and its steering, the look, the interface in flight, equipment slots on fixed hulls, heat and cover, Farshield, the Raiders and the Quiet. Heat and cover gain something new: one commander can run hot to draw the Raiders while another comes in cold. Losing a ship as a wreck also fits, provided that nobody else can empty it.

## What breaks

| Decision so far | Problem with many players | Proposal |
|---|---|---|
| **Command pause** | Nobody can stop the world for the others | Shared space has no pause. Giving crew orders while the fight goes on was tried and was too much; you now turn the ship with the keys, the attack goes by itself and the crew only talks |
| **You save the outpost, you find the device** | A thousand commanders cannot all be the only one | The story is your own, in places only you and your group enter |
| **Stranded after the jump** | You also lose sight of your friends for hours | The far side is a shared region too, and everyone there is stranded as well |
| **The Raider attack is always stopped, then you decide who gets the devices** | One world cannot have everybody's ending | The choice changes your own story, not the world |
| **10 to 15 hours** | A shared world needs a reason to come back after the story | A frontier that shifts (decided). It is the most expensive part here |
| **The clock counts your expeditions** | The world goes on while you are away | Your outpost is safe while you are offline. World events run on real time |
| **One difficulty with personal aids** | An aid that slows time or softens hits cannot work in a shared fight | Only aids for seeing, hearing and controls there |
| **At most three wrecks, three expeditions** | Counted per world today | Counted per player |

## The three kinds of fun

**Discovery takes the hardest hit, and it is the lead.** One player finds the device and by the evening everybody has read about it. Hand-made secrets are used up once for all players together. What survives is what differs from player to player or changes over time: signals that move, wrecks of others, regions that shift. The full story is also readable in this public repository.

**Challenge** gains, but only if a better decision keeps beating a bigger ship. A new Wren must be able to do something useful next to a commander of a hundred hours. *(Since there are levels this holds in a group, where the stronger one is lowered, and no longer everywhere: [23-Levels-and-Skills.md](23-Levels-and-Skills.md).)*

**Fantasy** changes. "This is my command" is weaker when a hundred commanders are waiting at the same dock.

## Still to choose

- **How does a fight grow with the number of commanders?** In the network test it gets easier with each friend. More Raiders, or stronger ones, or a Raider that takes on two at once?
- **How do we stop players from harming each other in other ways?** Taking the salvage somebody fought for, leading Raiders to them, blocking a dock. The proposal is that everyone who took part gets their own find, that shots pass through other commanders, and that ships do not collide with each other near a base.
- **What does the frontier do when few people play?** A front that needs a hundred commanders falls on a quiet evening. The proposal is that it moves with what each commander does, compared with how many are there.

## What it costs besides design

- Accounts, hosting and backups, for as long as anybody plays. The game stops existing when the server does.
- Cheating, abuse and moderation, and the privacy law that comes with keeping data about people.
- A world with ten players in it feels emptier than a game for one. It must be fun with nobody else online.

## What it asks of the code

The split into libraries was right for this. All three are built, small ([ADR-007](ADR/ADR-007-two-ships-over-a-network.md)):

1. **Many ships, each with its own command.** This is built, for up to four.
2. **A client may receive only what its commander can see.** This is built: the server leaves out what the commander cannot see. Otherwise a modified client would show every Raider behind every rock and every find in the region. On day one it only spoils Discovery for everyone else; in a region where players fight, it would decide every fight. That is why it is built in from the start.
3. **The client predicts its own ship** and corrects it when the server disagrees. Without that, steering is only pleasant close to the server.

## Proposed order

1. Finish the first test for one player, but **without building the pause first**. That is built, and simpler than planned: you select a target, and the attack goes by itself.
2. Then the riskiest technical piece, small: two ships on two computers, flying around the same rocks with a realistic delay. If that does not feel good, nothing after it matters. **This is built and waits to be played.**
3. Only then accounts, storage and a world that remains.
