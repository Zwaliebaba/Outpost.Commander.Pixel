# Rules of play

Status: proposed, 30 December 2026. That heat and cover drive the tactics is decided, and so is [the way of fighting](13-First-Test.md#what-is-settled). The other details are not. Written in answer to the design review. This is the one place where the working rules are stated; the other documents explain why. Numbers are starting values for a first test.

## Time

| Clock | Runs | Stands still |
|---|---|---|
| **Local** | While you fly: ships, orders, weapons, rotating rocks | Never. There is no pause in any fight (decided) |
| **Expeditions** | One step each time you return to a base | While you wait, build or talk at the base |
| **Story** | Only through events you cause or are told about | Always, otherwise |

There is no hidden clock. Anything that can expire shows how many expeditions it has left.

## Energy

The reactor gives **4 units**, all the time. You divide them over shields, engines and scanner, each from 0 to 2. There is no battery that runs empty.

- Engines at 0 still give a quarter of normal thrust. You can always limp home.
- Scanner at 2 is needed to focus on a target. At 0 you see only what is close.
- A spare cell gives 2 extra units for ten seconds, then recharges.

## Heat

| State | What it means |
|---|---|
| **Cold** | Seen only from close by. Weapons have not fired for a few seconds and engines are at 0 or 1 |
| **Warm** | Normal |
| **Hot** | Seen from far away |
| **Overheated** | In the fighting test: the guns only stutter until the ship has cooled down. Later, perhaps, the hottest system switches off |

Going from hot to cold takes about six seconds. Large bodies block both shots and scanners. A ship behind one leaves a heat trace at the edge for a few seconds.

## Orders and stations

**The crew takes no orders in a fight (decided).** The first three rules below are for work outside a fight, such as repairs and salvage, and are proposed.

- Each crewed station carries out **one order at a time**. An order is waiting, running, done or cancelled.
- Replacing a running order loses its progress. So does losing the equipment it needs.
- A station **without crew** keeps doing its basic job but takes no orders. That way no choice of crew can block the game.
- The attack is switched on and off, and the cannon then fires by itself at the selected target, forward and within reach. Abilities are pressed one at a time and share a cooldown, and one special slot has its own key. The cannon never falls silent, however hot the ship is.
- Guns cost heat, not ammunition. The burst out of the way costs heat too.
- An attack of a Raider is announced before it comes: a mark in space, outside of which nothing of that attack hits you, or a bar that fills while it takes aim and can be stopped. After it, the Raider is open for a moment.
- A Raider watches before it attacks. In a fight it comes close, stays, and faces you. Below a quarter of its hull it runs once.
- The ship stops within a second when no key moves it.

## Damage

The slots and sides below are for your own ship, and are not built. In the test a ship has one shield and one hull.

1. The side that is hit is the side facing the shot.
2. The shield takes it first, as one pool around the ship.
3. No Raider has armour. A Ram had it on its front, and since a Raider always faces you, it only made hits count less. Armour can come back where a Raider cannot turn to everybody, such as with two commanders.
4. What is left damages the hull and the slot on that side. A slot is **working**, **damaged** (half effect) or **off**.
5. Hull at zero: the ship is lost, and becomes a wreck.

Repairing a slot in flight brings it back to damaged, never to working. Only a base repairs fully.

## Disabling and boarding

A ship whose stern slot is off drifts, and is disabled. Any weapon can do it from behind; the ion lance does it faster and without damaging the hull.

To board, come close to a disabled ship, stop, and give the Cargo station the order. It takes eight seconds and stops as soon as you move. You then choose **one**: a blueprint, its orders and charts, or its pilot as a prisoner. All of it happens from the ship; there is no fighting on foot.

## Scanner and chart

**Traits** come from four short lists, so they can be learned:

| Kind | Traits |
|---|---|
| Material | metallic, rock, ice |
| Heat | cold, warm, hot |
| Movement | still, drifting, turning, under power |
| Rhythm | steady, pulsing, irregular |

A signal is **detected** (one trait), then **focused** (four seconds for each further trait), and **identified** only by sight. The chart remembers everything that was detected, and the player can add a mark.

**Beacons** give live sight around them for as long as they work. If one is destroyed, the live sight goes and the chart stays. The rack carries three and is refilled free of charge at a base.

**Jamming** fills the scanner with noise. Contacts disappear and only their last known position remains. Your own ship, its orders and its condition always stay visible.

## An expedition, step by step

| Action | How | Can you stop halfway? |
|---|---|---|
| Salvage or mine | Lie still close by and hold F, 2.5 seconds in the test | Yes, you keep what is already on board |
| Load | Every find takes one of four spaces, and a quarter of the shield ([24-Finds-and-Fitting.md](24-Finds-and-Fitting.md)). Crates of material are not worked out yet | — |
| Drop cargo | At once. It floats and can be picked up again | — |
| Tow | Tow cable. You turn half as fast and your engines run hot | Yes, let go |
| Fly home | See below | — |
| Dock | Fly into the hangar slowly | Yes |

**Weight.** Each occupied space makes the ship slower. In the test a piece of equipment takes 30% of the speed and almost half of the thrust, but nothing of the burst: a marked attack must always be avoidable. Later the hangar screen shows the difference before you leave.

**The way home.** Through regions covered by your beacons, with nobody following you, you can skip the flight. Everywhere else you fly it yourself. That keeps the return exciting where it is dangerous and short where it is not, and it makes beacons worth placing.

## Cargo that matters

- **What you know is never lost.** A chart, a code or a name counts from the moment you find it, whatever happens to the object.
- **Mission items are never destroyed.** The few objects the story needs exist once. If their wreck disappears, they drift on as their own signal in the same region.
- **Everything else can be lost**, and the chart shows how many expeditions remain.

## Losing your ship

| Where | What happens |
|---|---|
| **With a working base** | The pod comes back to it. A spare Wren is always ready |
| **Without a base** (the first minutes, and just after the jump) | You fly the **pod** yourself. It is slow, cannot shoot, and has the basic scanner. Reach the wreck, and the crew patches the hull on the spot until it can fly again |

Without a tow cable, any wreck can be emptied in several trips or patched on the spot. A wreck keeps ordinary cargo for **three expeditions**. No more than three wrecks exist at a time; of the oldest, the equipment goes to the Raiders where there are Raiders, and otherwise drifts nearby as debris you can scan.

## Fleet

A ship is ready, on a task, damaged or a wreck. An escort that is hit badly retreats by itself and is damaged, not lost, unless you ordered it to hold. Name, colours, emblem and scars belong to that one ship and survive recovery and repair. A ship built again from its blueprint is a new ship.

A **convoy** is on loan. You give it four orders: go, hold, follow, retreat. It is never destroyed: if it is hit too hard it turns back and tries again later, with less on board.

## Materials

| | Amount |
|---|---|
| One good expedition | 3 to 4 crates |
| A piece of equipment from a blueprint | 3 crates |
| A new hull | 6 crates and the one relic that belongs to that hull |
| Repairs of the Wren, refilling beacons, anything a mission needs | Free |

Because the necessary things are free, no choice about spending can block the story. Relics for hulls and objects for the story are separate, so they never compete.
