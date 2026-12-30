# Ideas

Status: proposed, 30 December 2026

## 1. The tactical grid is an instrument

The game takes place in open space (decided, Q3). The grid below the action must not feel like a drawing aid, so it is something the ship makes: **the grid is your scanner coverage.**

![Grid study](Images/study-grid.png)

Inside the grid the commander sees shadows, heights and distances. Outside it there is only what the eye can see: a hull against the stars, with no shadow and no certainty about where it is. In the study, the raider at the top right is outside coverage.

This makes one interface element serve all three kinds of fun:

- **Discovery:** the edge of the grid is the edge of what you know. Beacons you place extend it permanently, so the map grows as lit territory you have earned.
- **Challenge:** scanner size, power and position become choices. A wide grid costs energy and gives you away.
- **Fantasy:** this is a commander's display, and it can be upgraded, damaged and jammed.

When something jams the scanner, the grid flickers and goes out, and with it the shadows. The player loses a tool they have relied on for hours, which is frightening without a single extra enemy.

The weak point is visual noise. A grid that is always on can make space look like a spreadsheet, so its lines should stay faint and brighten only around the ship, a target or a planned route.

## 2. Shadow is a rule, not decoration

Every region has one sun and one light direction. What is in shadow behaves differently, and the grid shows exactly where that is.

| In sunlight | In shadow |
|---|---|
| Solar panels recharge energy | Energy only drains |
| You are visible at long range | You are hard to detect |
| Hull heats up, weapons cool slowly | Weapons cool fast, systems can freeze |

A big ship throws a big shadow and is seen from afar. Raiders wait behind asteroids, and a sharp player notices a shadow on the grid that belongs to nothing visible. A freighter can shelter a damaged fighter.

Open space has less cover than a debris-filled ring would have. Every encounter area therefore needs at least one large body that casts a shadow, such as an asteroid, a station or a wreck. Empty space is for travelling, not for fighting.

Shadow edges must be crisp and the player's own state unmistakable, or this turns from tactics into irritation.

## 2b. The world: regions, each with its own rule

Without a single setting to hold it together, open space risks becoming a series of similar black screens. Each region therefore changes one rule the player relies on.

| Region | What changes |
|---|---|
| **Home Orbit** | Nothing. A bright sun, a blue planet below, clear shadows |
| **The Belt** | Shadows everywhere, and they move |
| **The Graveyard** | Wrecks of an old battle; some shadows are not from wrecks |
| **The Veil** | A nebula with no sun, so no shadows and no solar power |
| **The Lens** | Two suns, two shadows per object, only the overlap is truly dark |

**The mystery:** somebody was here before you with the same type of outpost, and their beacons are still switched on. As you extend your grid, it begins to connect to a grid that is not yours.

## 3. The RPG, translated

| Traditional RPG | Here |
|---|---|
| Town | Home Outpost, which grows visibly with your finds |
| Overworld | The regions and the routes between them |
| Dungeon | A derelict or hollow asteroid, entered with the ship |
| Party | Crew, each running one ship station, met through screens and dialogue |
| Equipment | Ship modules, visible on the hull |
| Character class | The ship you built |
| Experience points | None. You advance through blueprints, crew and charted territory |

Leaving out experience points is deliberate. If fighting raises your level, the best strategy is to grind, and Challenge is lost.

You control only the ship (decided, Q1), so the crew has to carry the Fantasy. Each crew member speaks during flight, has an opinion on the risks you take, and sees something others miss: the engineer hears a failing reactor, the scanner operator doubts a signal. They warn, disagree and are sometimes wrong. The outpost is one isometric screen that you click through, and it changes with everything you bring home.

## 4. Core loop

**Seconds:** fly, read light and shadow, scan, fight or slip away.

**An expedition, 15 to 25 minutes:** choose a signal at the outpost, fit the ship for what you expect, travel, find out you were partly wrong, and decide whether to go on. Cargo has mass, so every find makes the way home slower and more dangerous. This is where the tension lives.

**The campaign:** finds become ships and outpost modules, which open the next region.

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

1. Your outpost is dark. A scan finds one weak signal at the edge of the grid.
2. You fly a bare hull with one engine, following a shadow on the grid to a wreck.
3. You can carry one of two modules home. Either choice changes your next trip.
4. On the way back, a shadow moves that belongs to nothing.
5. You build your first own ship and light the first window of the outpost.

If this hour is not fun with three modules and one enemy, more content will not save it. It is also the natural first slice to build later.
