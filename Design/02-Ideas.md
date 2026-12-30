# Ideas

Status: proposed, 30 December 2026

## 1. Setting: the Ring

The whole game takes place just above the rings of one planet. This follows from the logo in the mock-up, which already shows a ringed world.

The ring is a bright, flat sheet of ice and dust. It gives the isometric view its floor, catches every shadow, and makes movement and the radar naturally two-dimensional. It has a basis in reality: around Saturn's 2009 equinox, Cassini photographed [small moons casting shadows across the rings](https://science.nasa.gov/photojournal/tiny-moon-looming-shadows).

It also gives the world a readable structure. The ring is divided into bands, and each band is a region with its own colour, materials, dangers and faction. Travelling inward means more heat, more debris and older wrecks. The planet lies below and shows through the gaps.

**The mystery:** the ring is young. It used to be a moon, and people lived on it. Everything you mine is somebody's home. The game never says this at the start, and the player pieces it together from finds.

## 2. Shadow is a rule, not decoration

This is the idea I would build the game's identity on. Light falls low across the ring, so everything throws a long shadow, and what is in shadow behaves differently.

| In sunlight | In shadow |
|---|---|
| Solar panels recharge energy | Energy only drains |
| You are visible at long range | You are hard to detect |
| Hull heats up, weapons cool slowly | Weapons cool fast, systems can freeze |

A big ship throws a big shadow and is seen from afar. Raiders wait in the shadow of rocks, and a sharp player notices a shadow with no rock above it. A freighter can shelter a damaged fighter. Once per cycle the planet's own shadow sweeps over the ring, a moving night in which different things come out.

In a **Gap** there is no ring below, so shadows disappear and heights become hard to judge. The player loses a tool they have relied on for hours, which makes gaps frightening without a single extra enemy.

The risk is legibility. Shadow edges must be crisp and the player's own state must be unmistakable, or this turns from tactics into irritation.

## 3. The RPG, translated

| Traditional RPG | Here |
|---|---|
| Town | Home Outpost, which grows visibly with your finds |
| Overworld | The bands of the Ring |
| Dungeon | A derelict or hollow asteroid, entered with the ship |
| Party | Crew, each running one ship station |
| Equipment | Ship modules, visible on the hull |
| Character class | The ship you built |
| Experience points | None. You advance through blueprints, crew and charted territory |

Leaving out experience points is deliberate. If fighting raises your level, the best strategy is to grind, and Challenge is lost.

## 4. Core loop

**Seconds:** fly, read light and shadow, scan, fight or slip away.

**An expedition, 15 to 25 minutes:** choose a signal at the outpost, fit the ship for what you expect, travel, find out you were partly wrong, and decide whether to go on. Cargo has mass, so every find makes the way home slower and more dangerous. This is where the tension lives.

**The campaign:** finds become ships and outpost modules, which open the next band.

## 5. Discovery through scanning

The scanner shows a signal's traits, such as *metallic, warm, pulsing*, and never its identity. The player learns to read them. "Warm and pulsing" is a reactor worth salvaging, or a raider with its engine idling. After ten hours the player is better at this, not the character.

Blueprints come from **dismantling** wrecks at the outpost. Taking a module apart teaches you how to build it but destroys it, so every rare find asks whether you use it now or understand it forever.

## 6. Building ships

Ships are built from modules on a small grid, seen from the same isometric angle as the game. Placement has consequences a player can see:

- A gun covers only the arc its position allows.
- Solar panels do nothing in the shadow of your own superstructure.
- Heat spreads to neighbouring modules.
- A module that is shot off is really gone, and leaves its side exposed.
- A larger outline throws a larger shadow and is detected earlier.

Every build is therefore a trade-off, and no design is best everywhere. The commander assigns old ships as freighters, scouts or guards, so earlier designs stay in the world.

The art cost is serious. Forty modules in sixteen facings is 640 sprites before damage states. A small grid, a fixed camera and fewer facings are likely compromises, and this must be settled before the module list grows.

## 7. Combat

Challenge should come from position, light, heat and firing arcs. Proposed form: real-time flight with a **command pause**, in which you give orders to crew stations and escorts. The six buttons in the mock-up map well onto it: repair, missiles, cargo, scanner, crew, map.

Enemies are designed as questions. One hides in shadow, one is armoured in front, one steals cargo and flees, one only follows your heat.

## 8. Losing

Your ship becomes a wreck where it fell, with its cargo and its modules, and it stays on the map. You wake at the outpost with an older ship and can go back for it. Others may get there first. Failure then creates the next quest instead of a reload.

## 9. First hour, as a check on all of this

1. Your outpost is dark. A scan finds one weak signal in the ring.
2. You fly a bare hull with one engine, following a shadow to a wreck.
3. You can carry one of two modules home. Either choice changes your next trip.
4. On the way back, a shadow moves that belongs to nothing.
5. You build your first own ship and light the first window of the outpost.

If this hour is not fun with three modules and one enemy, more content will not save it. It is also the natural first slice to build later.
