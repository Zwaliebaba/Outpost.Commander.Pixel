# The courier

Status: 2 January 2027. **Decided by Stefan: built as drawn, all eight screens together.** He rejected keeping the courier as a second ship. **Built on 1 January, and waits to be played.** On 2 January he asked what the tow teaches, because the story is a tutorial. His choice, also built as drawn: [the Heat store matters](#what-the-tow-teaches). It continues the story after [23-Where-To.md](23-Where-To.md) and is a simpler version of question 3 in [12-Part-1.md](12-Part-1.md#3-did-anybody-know). Spoilers for part 1.

**In short:** the courier on the list was on its way to Earth. You look for it in the dark part of the map, find out which of three wrecks it is, and read the letter it carried. Then you tow it home past two Raiders, which see the heat of your engine, and send it on. Only Ines talks, with one action at a time.

![The courier in eight screens](Images/courier-storyboard.png)

## The eight screens

| | You see | You do |
|---|---|---|
| 1 | Home. The courier was heading for Earth | M: open the map |
| 2 | The map, with a line into the part where nobody has been | Fly there |
| 3 | Three wrecks. Ines says what ours must be like: it was running when it was hit, so it does not tumble | Tab: look at each one, and fly to the right one |
| 4 | A small ship, hit from behind | Hold F: look inside |
| 5 | Halden's letter: the Raiders want what the crew knows about Earth | Hold F: tow the ship home |
| 6 | Two Raiders, while you are slow and your engine glows | Stay unseen with the Heat store. Or F: let go and fight. Or pull on |
| 7 | The courier in the hangar, repaired | Click it: send it off |
| 8 | It flies on to Earth | The next question: *find our forty* |

## What the tow teaches

**Towing makes heat, the Heat store hides you, and a ring shows from how far away you are seen.** It is the first place outside a fight where [a find](06-Finds-and-Fitting.md) decides what happens. Before this a towing ship was always cold, and the two Raiders knew where it was, so no find changed anything.

![The tow in four screens](Images/tow-lesson.png)

| | You see | You do |
|---|---|---|
| 1 | The wreck, after the letter. Ines: the engine will glow, and the Heat store would hide that | Fly home and put it on. Or tow now |
| 2 | The hangar, open at the Heat store | Put it on |
| 3 | A blue ring, 110 units around you. Two Raiders fly past | Keep them outside the ring |
| 4 | Without it: an orange ring, 240 units around you. The Raiders come | Let go and fight. Or pull on |

- **Ines says it before the cable is on,** and points home once. Whoever comes back without the Heat store is led to the courier again. Whoever has it on already hears that this is a good thing.
- **The letter closes with `F`,** so that her warning is read after it and not through it.

## Why it is like this

- **The dark part of the map gets a meaning.** Now it holds nothing but rocks.
- **The choice in screen 6 has a price.** Left or right at the Warren hardly differ in danger, so there it is a matter of taste. Here letting go costs time and a fight, and pulling on costs hull.
- **The letter goes by ship,** because [messages to Earth travel by ship](10-Story.md) and need four months. So the courier finishes its own flight, and no new person is needed.
- **Nothing is lost for good.** The courier waits where you let it go, also when your own ship is destroyed.

## What is different from question 3

| Question 3 | Here | Why |
|---|---|---|
| Eleven wrecks | Three | One look at each is enough to see the difference |
| Raiders that collect metal | Later | A second new thing at the same moment |
| You keep the courier as your second ship, the Lantern | It goes to Earth | A second hull is a large part of its own. It can come from somewhere else |
| Captain Vos takes the letter along | The courier takes it | Nobody new has to be introduced |
| Its receiver opens the radio room | Later | |

## As built

The order of the story is one number that only goes up, as with the Warren ([ADR-033](ADR/ADR-033-courier.md)).

- **The wrecks** lie 1190 units from home, straight on the way to Earth, in a place without rocks. The courier flies straight and the other two tumble. At a wrong one Ines says why it is wrong, and nothing else happens.
- **The cable** is 85 units long. With it on, a ship flies at 34% of its speed and turns at 45%, without burst and **without shield**.
- **`F` does one thing at a time.** Look inside, tow, let go: for each the key has to be pressed again. Within 200 units of home the cable stays on, and `F` goes inside with the courier.
- **Pulling warms the engine** to 55, which is warm and never hot. It cools only when you let go of W.
- **Two Raiders, a Ram and a Lurker, fly back and forth beside the way home,** one on each side, about 180 units from the straight line. They come once, when the cable is on and no other Raider is in sight, and they do not know that you are there. They follow the [same rules](04-Raiders-and-Tactics.md) as everybody: cold is seen from 110 units, warm from 240, and noticing takes 4 seconds. Until then no other Raiders appear.
- **The courier waits** where you let it go, also when your own ship is destroyed. The screen and the map show where.
- **The planet** behind home is now rust and mauve, so nobody takes it for Earth.

### What it costs to be seen

150 simulated tows for each row. *Straight* flies the shortest way. *Wandering* swings from side to side, and does not look at the ring.

| Heat store | Way | Answer | Noticed | Towing | Lowest hull, average | Ships lost |
|---|---|---|---|---|---|---|
| No | Straight | Pull on | 100% | 21 s | 45% | 1% |
| No | Straight | Let go, fight, come back | 100% | 52 s | 45% | 5% |
| No | Wandering | Pull on | 97% | 29 s | 48% | 8% |
| No | Wandering | Let go, fight, come back | 97% | 57 s | 63% | 3% |
| **Yes** | Straight | | **0%** | 21 s | 100% | 0% |
| **Yes** | Wandering | | 32% | 27 to 36 s | 93% | 0% |

At 40% of the speed, as it was first built, pulling on without the Heat store kept 90% of the hull. Then nobody would have needed it.

## Weak points

- **Flying home for the Heat store takes about 45 seconds,** the hangar included, and towing without it costs about half the hull. Whoever does not mind that loses nothing that lasts. Then the lesson is the glow and not the Heat store.
- **The Heat store may have to replace another find on the spine.** Nobody says that in the story. The hangar shows it.
- **Without the Heat store, steering by the ring hardly helps:** the way between the two Raiders is narrower than the orange ring.
- **After a restart the courier lies at its first place again,** and not where you let it go.
- **Friends do not see each other's courier.** Everybody has their own story, so everybody has their own.
- **From where you stop, the Ram's wreck is partly outside the picture.** Its arrow is there, and Tab names it.

## How we know it works

Somebody who plays it for the first time opens the map without being told twice, can say why they chose that wreck, and flies home for the Heat store, or can say why not. On the way back they steer by the ring.
