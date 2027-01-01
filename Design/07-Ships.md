# Ships

Status: 31 December 2026. **Decided:** equipment on fixed hulls; what a ship carries is lost with it and can be fetched. **Built:** one hull, the Wren, with three open places and six finds. The rest is proposed. **Several proposals here are older than the one fight and the hold for four.** They stand under [Not reconciled yet](#not-reconciled-yet), and nobody should build from that section before it has been worked out again.

What you can put on the ship now is in [06-Finds-and-Fitting.md](06-Finds-and-Fitting.md). How the ship flies and fights is in [03-Flying-and-Fighting.md](03-Flying-and-Fighting.md).

## What fixed hulls give up, and how to repair it

The brief says "build your own ships". With fixed hulls the risk is that you *choose* a ship and fill it with the highest numbers. Three rules keep it feeling like building:

1. **A hull is built, never bought.** Its blueprint comes from a find, its frame needs the one relic that belongs to it, and you watch it grow in the hangar between expeditions.
2. **Places on the hull matter.** Where something sits decides what it can do.
3. **Equipment has no levels.** There is no Laser Mk II. A new item works differently, it is not simply better. Levels and skills belong to you and the crew.

In return the game is much easier to balance, each hull can have a strong silhouette and character, and the art becomes affordable.

## The Wren as it flies today

![The Wren in every direction, engines off, with a small flame and with the full flame](../Art/Preview/Wren.png)

| Part | |
|---|---|
| Hull | 100, and 5% of that more for each level |
| Shield | 40. It fills by itself after four seconds without a hit |
| Repair | The crew mends the hull after six quiet seconds. At the dock it goes much faster |
| Cannon | On the nose. It fires by itself while the attack is on |
| On the E key | The Jam. That the officer on duty decides this is decided and not built ([04-Raiders-and-Tactics.md](04-Raiders-and-Tactics.md#the-crew-in-a-fight)) |
| Hold | Four finds. Each takes a quarter of the shield and makes the ship slower |
| Open places | **Nose, spine and stern**, one find each |
| Closed places | Flanks and belly. They stay closed on the Wren, so that other hulls can open them |

The ship has one hull and one shield. No side or place can be damaged separately.

**The place belongs to the kind of find.** A radiator always goes on the spine. The idea that the same item in another place is another tactic needs a new decision ([ADR-018](ADR/ADR-018-finds-storage-and-hangar.md)).

## Places on a hull

| Place | Strength | Weakness |
|---|---|---|
| **Nose** | Strongest weapons and the focused scanner | Only works forward |
| **Flank** (left and right) | Covers the side, good while circling | Blind on the other side |
| **Spine** (top) | All-round turret, best cooling | Seen from further away |
| **Belly** | Cargo, mines, drones | Poor cooling |
| **Stern** | Afterburner, decoy, tow cable, silent engine | First thing a pursuer hits |

Every hull has its engine, reactor and a basic scanner built in, so no choice of equipment can leave a ship unable to fly or see.

## Hulls

Six hulls across the whole game, two of them in part 1: the Wren and the Lantern, with a blueprint of the Shrike as an optional find. Each has one trait that no other hull has. The hull plays the part of the character class.

| Hull | Trait | Asks the player to |
|---|---|---|
| **Wren**, the starting ship | Restarts from a full shutdown at once | Hide by going cold |
| **Mule**, freighter | Its hold can be ejected as cover | Plan the way home |
| **Lantern**, explorer | Sees twice as far, almost no weapons | See everything, avoid fights |
| **Shrike**, interceptor | Its nose weapon grows stronger with speed | Attack in passes |
| **Bastion**, gunship | Four flank slots | Fight side-on |
| **Umbra**, late find | Stores heat instead of radiating it | Stay unseen, then release everything at once |

**The Lantern** is the only other hull with a layout: nose, two places on the spine, belly, stern, no flanks, a small hold and twice the scanner range. It is the wreck of the courier in part 1 ([12-Part-1.md](12-Part-1.md)).

A hull can also raise the limit of a skill, such as the Bastion for shields and the Lantern for the scanner. The Wren learns everything.

**Two of these traits come from an older way of fighting.** The Wren has no shutdown in the game, and a ship that stops without W cannot attack in passes. They need another look when a second hull is designed.

**The other hulls wait for the test.** The Wren has to prove first that one hull is worth its hours of work ([17-Playing-and-Testing.md](17-Playing-and-Testing.md)).

## Older ships: the fleet

Older ships stay useful as escorts and freighters under your command. The hull you outgrow becomes part of the fleet, which is where the "Commander" in the title comes from.

A ship is ready, on a task, damaged or a wreck. An escort that is hit badly retreats by itself and is damaged, not lost. **Pim** flies the first one: they attack what you attack and need no orders, because orders in a fight were tried and were too much. If you have only one ship, Farshield lends a Wren that came with the supply ship.

**The weak point** is that a second ship makes an easy fight easier. So an escort fits in only after Raiders call each other ([04-Raiders-and-Tactics.md](04-Raiders-and-Tactics.md)).

## Making a ship yours

A name, a color scheme and an emblem from finds. What is fitted is visible on the hull (built for the six finds). Scars from hard fights remain until you choose to repaint them. All of this belongs to that one ship and survives being wrecked and recovered. A ship built again from its blueprint is a new ship.

Colors are free, with two limits: the green navigation lights always stay, so a red ship is still recognizable as yours, and violet is not on offer before the device is found ([15-Look-and-Interface.md](15-Look-and-Interface.md)).

## Blueprints

A find can be put on the ship or **dismantled**. Dismantling destroys it and teaches the blueprint, so every rare find asks whether you use it now or understand it forever.

**This waits** until there is something to build and a second copy to take apart. Before that, the choice would be a false one.

Some items may react to each other without the game saying so: a mining laser aimed at ice makes a cloud that blocks scanners, a tow cable on a mine drags it into a formation. Such combinations are what players tell each other about, and part 1 should have at least one that everybody can make.

## Size of the art

A hull is a full set of pictures in sixteen facings. A find is a picture on top of the hull, also in every facing, and every combination is then possible without more art ([16-Art-Pipeline.md](16-Art-Pipeline.md)). So six hulls each need their own version of every find that is drawn on them. That, more than the hulls, is what to count before a second hull is started.

---

## Not reconciled yet

*Proposals of 30 December 2026, made before there was one fight, a hold for four and three places on the Wren. They are kept because the ideas may come back. The numbers in them do not hold.*

### Energy

The reactor gives 4 units, all the time. You divide them over shields, engines and scanner, each from 0 to 2. There is no battery that runs empty. Engines at 0 still give a quarter of normal thrust, so you can always limp home. The scanner needs 2 to focus on a target, and at 0 you see only what is close. A spare cell gives 2 extra units for ten seconds.

**What is in the way:** nothing of it is built, heat is the one limit in the fight, and dividing energy asks for keys and attention that a fight does not have left.

### Damage to a place

The side that is hit is the side facing the shot. The shield takes it first, as one pool. What is left damages the hull and the item on that side, which is *working*, *damaged* (half effect) or *off*. Repairing in flight brings an item back to damaged, only a base repairs fully. A ship whose stern is off drifts.

**What is in the way:** a Raider always turns to you and you turn to it, so nearly every hit lands on the nose. From which side something is hit only matters again when a Raider is busy with somebody else.

### The equipment list of part 1

Twelve items were planned. The game has six finds, and only two of them, the Focused scanner and the Heat radiator, come from this list. The plan spread them over part 1: scanner and radiator in question 1, spare cell and tow cable in 2, beacon rack and decoy in 3, flank gun, ion lance and mines in 4, silent engine in 5.

| Item | Planned place | Idea | Now |
|---|---|---|---|
| Light cannon | Nose, flank | Accurate, makes heat | Built into the Wren |
| Small shield | Spine, belly | Absorbs a few hits | Built into the Wren |
| Focused scanner | Nose | Shows cold ships behind cover | **In the game** |
| Heat radiator | Spine, belly | Cool faster, or cool without being seen | **In the game**, spine only |
| Decoy | Stern | A false signal | Planned as a find, in another form |
| Silent engine | Stern | Slow, and almost no heat | Idea |
| Flank gun | Flank | Strong, only sideways | Idea. Needs an open flank |
| Ion lance | Nose | Disables, does not destroy | Idea. Needs disabling |
| Mines | Belly | Close off a route | Idea. A mine has a model |
| Tow cable | Stern | Tow wrecks, also as a weapon | Idea. Part 1 leans on it for the Lantern |
| Beacon rack | Belly | Place three beacons | Idea. The belly is closed on the Wren |
| Spare cell | Belly, spine | A burst of extra energy | Falls with the energy units |

**To settle before one of these is built:** does it take one of the three places, and is it then worth leaving a find at home for? A tow cable that takes the stern would be fitted for one trip and taken off again.
