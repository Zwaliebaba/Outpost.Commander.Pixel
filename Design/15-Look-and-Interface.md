# Look and interface

Status: 31 December 2026. **Decided:** open space without a ground shadow, the picture below as the reference for the look, light and shade only for the looks, the in-flight picture as the reference for the interface, one size of 640×360 with two alphabets, English first, and sprites rendered from 3D models. **Built:** the view, the interface of flight and fight, the station and hangar screens, both alphabets, and placeholder sounds. The rest is proposed and marked so. How a model becomes a sprite is in [16-Art-Pipeline.md](16-Art-Pipeline.md).

![The reference for the look](Images/study-space-flight.png)

**It must look like space.** Real black, visible stars, no colored floor and no shadow below ships (decided). A full-screen grid never appears, and stations and shade never get lines around them.

## Frame and camera

The game is drawn at 640×360 and enlarged by whole numbers only ([ADR-002](ADR/ADR-002-rendering-and-scaling.md)). The camera looks down at the classic 2:1 isometric angle, and never rotates or zooms: every sprite is drawn in advance from one side, and pixels only scale by whole numbers. There is no horizon. Planets and nebulae lie below the ships.

**Everything flies at one level** (proposed as a rule, and so built). Then a ship's place on the screen is always its real place, and nobody has to judge heights. Shadows remain where they belong in space, on hulls and on other objects.

**What the game does now.** The camera follows the ship and looks a little ahead of it: ahead of the nose, halfway to the target while the attack is on, or towards the mouse while the right button is held. It gets under way and stops softly. After a hit the picture shakes for a fifth of a second, by two pixels at most. Who has switched off *Animation effects* in Windows gets no shaking, no flash over the whole picture and a camera that only looks ahead to a target (decided). Three layers of stars stand in drifts and pass at different speeds. A very faint grid close to the ship is there only in a fight, where it shows distance (decided); at other times it looked like a floor.

| Object | Longest side in the game, in pixels |
|---|---|
| Wren | 66 to 72, and up to 86 with the full flame |
| Ram, Lurker | 56 to 68, 34 to 57, and up to 80 and 71 with the flame |
| Freighter (model made, not in play yet) | up to 141, and 153 with the flame |
| Farshield wreck | 137 |
| Outpost | 166 |
| Asteroids | 26 to 83 |

**The outpost is smaller than in the reference picture,** where it is about 370 pixels wide. At that size it fills more than half the screen, the camera would have to shift towards it, and it could only grow upwards and in detail. At 166 pixels it fits, with less room to show what you built. Which size it gets in the end is open.

## One light for the whole game

Light always comes from the left of the screen and falls to the right. This is a production rule: with sprites rendered in advance, every new light direction doubles the number of sprites. Regions differ in the color and strength of light, never in its direction.

An object behind a large body gets a darker, bluer palette on the same sprite (proposed). This is for the looks only (decided) and changes nothing in play. Small emissive navigation lights now retain their green color in the dark on the Wren and red on the Raiders. Their secondary position lamps pulse, and the exhaust alternates between small and full flames under thrust.

**Explosions and shots light what is near them** (built). How strong and how far each light reaches is a first guess.

## Color has meaning

| Color | Meaning |
|---|---|
| Cyan | The edge of the scanner, the faint grid, looking closer, aim points |
| Green | You: the accents on your ship and the hull bar. The selected outpost |
| Light blue | Other commanders: the same ship in a blue light |
| Red | Raiders, and the marks of their attacks |
| Yellow | The task, something to pick up, your level. Also what is warm or uncertain |
| Blue, yellow, orange | Heat: cold, warm, hot. The shield bar is blue as well |
| Warm orange light | People, safety, home |
| Violet | The Quiet. Never used before the device is found, so the player has not seen this color until then (proposed) |

The colors stand in `GameApp/GameCanvas.h`. Orange for heat must stay clearly different from the red of the Raiders.

**Heat should also be readable on the ships** (proposed, not built): engines and weapons that glow from blue through white to orange, in the same steps on every ship. Now heat is a bar under your own ship, and of a Raider it is a trait in its window.

**Meaning never depends on color alone.** In a simulation of the most common color blindness, the green of friends and the red of Raiders become nearly the same yellow. Signs still tell them apart; the colors on the hulls do not.

| Sign | Meaning | |
|---|---|---|
| Corner angles | What you selected | Built |
| `?` | A trace of heat, or where a Raider was last seen | Built |
| Arrow at the edge, with a name and a distance | Something outside the picture. Its whole label can be clicked. The shape between the two says what it is. The distance to a trace or last known position is marked as approximate | Built |
| A house, a diamond, a triangle | Home, the task, a Raider. The triangle is hollow when nobody sees the Raider now | Built |
| Five blocks beside the odds | How good your chances are | Built |
| A yellow diamond with `!` | What the first evening needs now, above it and in place of its name | Built |
| An eye, open or struck out | The Raider you selected sees you, or not. Words stand there only for what lies between: *Watches you*, *Looks for you* | Built |
| A picture of a find, and a check mark | In the hangar: what it is, and that it is on the ship | Built |
| Shield, ship and thermometer | The three resource bars. Hatching on the shield shows capacity occupied by cargo. A plain dark part can recharge. `!` marks a depleted shield, critical hull or overheating. When towing, the shield is dim and has a warning. A cross at the shield shows the call-sign ship has none | Built |
| A number, `x`, `!`, a small arrow on an ability | Seconds until ready, target trouble, heat delay, queued action. A pointed-at ability explains its state in words | Built |
| Chevron below the ship | Friend | Proposed |
| Filled, half, crossed out, hollow slot | Working, damaged, off, empty | Proposed, with damage per slot |

**An icon takes the place of words (decided by Stefan, 1 January 2027).** It never comes on top of them, or the screen gets busier instead of clearer. The icons are in `Art/MvpUi.png`. Most of the others wait for a screen that needs them. One trap: the five bars named *Threat* mean danger, while the five blocks beside the odds mean your chances, so they cannot be swapped.

## The interface in flight

![The reference for the interface in flight](Images/study-interface-flight.png)

**This picture is the reference (decided).** The interface stays small: about 7% of the screen. The outline of your ship with its slots, shield, hull and heat is bottom left. The scanner is bottom right, an ellipse so that directions match the picture. An arrow at the edge points to anything important outside it.

**What the game shows now** is in the pictures of [03-Flying-and-Fighting.md](03-Flying-and-Fighting.md), and it differs:

| Place | In the game | In the reference |
|---|---|---|
| Upper left | The task, and below it, small, always *Unseen*, *You are watched* or *They see you*. Near a find or with cargo aboard, four cargo slots, the capacity of the shield, and which find G will drop | The task |
| Upper middle | One crew message or warning | Nothing |
| Upper right | Notes on the network | Nothing. A name and a bar stand at the Raider itself |
| Around your ship | While there is danger, three short resource bars with symbols and warnings. Point at a bar for its name and values. One action prompt tells you what to do. The arc of the guns while the attack is on | Nothing |
| At a Raider | Name, level, hull bar, whether it notices you, what it prepares, and a number for each hit. When it is selected, also an eye and the odds as five blocks. **C** opens beside it what else you know, and closes it again (decided, 2 January 2027). Anything else that you select says at once what it is | Name and hull bar |
| Lower middle | The known ability buttons with ready and blocked states, timers and a description when pointed at. A find shows where it fits, what it changes and the next shield capacity | Orders of the crew, while they run. They are gone: the crew takes no orders |
| Lower left | Shield, hull and heat with their names, and your level, as long as there is no danger. What you just learned | The outline of the ship with its slots |
| Lower right | The scanner (decided, 2 January 2027). While the box of Ines leads, only when a Raider is known | The scanner |

**The reason for the bars at the ship in a fight:** in an earlier fight the panels were in the corners, and you had to look away from the ship to read them. **Still missing from the reference** is the outline with slots. It waits for damage per slot.

**The scanner shows nothing that the player does not already know:** rocks, home, finds that float, friends, Raiders in sight as a cross, and a Raider that was lost as four dots at its last place. It is drawn from the same snapshot as the rest, so it cannot betray who hides. The quiet patches of the story ([12-Part-1.md](12-Part-1.md)) get their place there, and they still need the server.

**One action at a time (built).** A warning from the crew comes before an explanation or a new key. While F is held, its progress and instruction stay readable. In danger an in-reach find still shows its fit and shield price, and its longer description waits. The hold shows the last item picked up and the capacity it cost. Opening the detail of a find or ability makes other optional information yield. Edge arrows keep their distance labels clear of panels and one another. The first evening retains its guided box and introduces abilities as they are learned.

**What drawing the reference showed:**

- **A quiet patch is too hard to see.** There is one in the scanner of the picture, left of the middle, and it is nearly invisible. Moving noise will help, but the patch must be larger or the noise denser, because the first clue to the Quiet depends on it.
- **Text needs a dark backing** wherever it can lie over a planet or the outpost. Built: panels, and a dark pixel behind every letter.
- **A type of Raider should show its strong and weak side on its hull,** once it has such sides. None has now.

**The pointer** is an arrow, and a crosshair while the right button lets the mouse turn the ship.

**All windows at once is not the answer.** Drawn with every window that EverQuest has, the interface covered 25% of the screen in small letters. It fitted, but every window was at an edge, where you do not look in a fight. So only what you ask for opens.

**Proposed:** a log on the screen, three lines in small letters at the lower left that fade after a few seconds, and L for all of it. It earns its place after you lose: the last ten seconds answer *when you were hit, did you know why?* Now there is only the [file](17-Playing-and-Testing.md#the-log-of-the-fight). Also proposed: a very short stop of the picture on a heavy hit, and pieces that fly off.

## The other screens

| Screen | Holds | |
|---|---|---|
| Station | A picture of the room, the rooms and people on the left, the words on the right, a portrait with what somebody says, the task above it, what you want to know and what you know below ([11-Station.md](11-Station.md)) | Built |
| Hangar | The finds for each place, the ship as fitted, and what the selected find changes ([06-Finds-and-Fitting.md](06-Finds-and-Fitting.md)) | Built |
| Skills, on K | What the crew has learned, over the fight, which goes on ([05-Levels-and-Skills.md](05-Levels-and-Skills.md)) | Built |
| Universe map, on M | What you flew past and found in the region, over the flight, which goes on ([25-Universe-Map.md](25-Universe-Map.md)) | Built |
| Workshop and laboratory | Not drawn | Proposed |

A screen that shows too much is not helped by smaller letters. What to leave out stays the first question.

## Two alphabets

**One size, two alphabets (decided, built).** The large letters are for where you glance while flying, the small ones for where you read or compare.

| | Large | Small |
|---|---|---|
| For | The task, warnings, what the crew says, story, answers | Lists, values, item descriptions, names beside things, notes on the network |
| Height of a capital | 7 pixels | 5 pixels |
| Characters across the screen | about 120 | about 185 |
| Lines of text | 32 | 45 |

Both have lower case and a width per letter ([ADR-010](ADR/ADR-010-two-alphabets.md)).

**Can you read it?** Height of a capital, in pixels on the monitor and in minutes of arc, which is how large it looks to the eye. About 20 is a comfortable size for reading and 16 is the usual minimum.

| Monitor and distance | Large | Small |
|---|---|---|
| 24 inch, 1080p, 60 cm | 21 px, 33′ | 15 px, 24′ |
| 15.6 inch laptop, 1080p, 50 cm | 21 px, 26′ | 15 px, 19′ |
| 27 inch, 1440p, 60 cm | 28 px, 37′ | 20 px, 27′ |
| 27 inch, 4K, 60 cm | 42 px, 37′ | 30 px, 27′ |

**Weak points.** Five rows is little for a letter, so long story text in it is tiring. Whether the small letters stay readable while flying only a person can say. Portraits and the ship in the hangar stay as coarse as space outside.

**Language.** English first (decided). Another language can need a third more room, so no English text may fill its line. Accents need one or two rows more, which costs lines and higher letter cells.

### Considered

- **A finer layer for the interface** (960×540 over the same picture of space). It gives about the same room as small letters at the same size to the eye, with better formed letters and portraits. It lost because 1440p does not divide evenly, so every screen has to work at several sizes, two sizes of pixel stand next to each other, and at 1280×720 it falls apart. If portraits or the ship in the hangar should show more, it wins. Screens without space behind them could still get it later.
- **Large letters only.** Not enough room: a conversation covered 28% of the screen, against 17% in small letters.
- **A larger picture for everything.** The view and the ships are fine as they are.

## Sound and response

Every action gets one clear answer in picture and in sound, and important messages also work with the sound off. Sound comes from the place where it happens, and the engine of a Raider is heard only while it is seen ([ADR-009](ADR/ADR-009-sound.md)). Stefan has replaced most of the placeholder sounds by his own. Nobody has judged the five of 1 January 2027 by ear yet.

| Event | Picture | Sound | |
|---|---|---|---|
| Your ship is hit | The picture shakes, and the bars fall | A dull hit, from that side | Built |
| Your shot hits | Sparks, a flash, and a number | Impact | Built |
| The cannon is silent | Why, below the ship | None | Built |
| An attack is announced | A red mark in space, or an orange bar at the Raider | A warning from its place | Built |
| Overheated | The heat bar blinks | A hiss | Built |
| Burst, Vent, Jam | The ship jumps; the bars change; the attack stops | One sound at three pitches | Built |
| A find or the breaker is taken | It leaves space. A find appears in the hold, its slot is marked, and the shield capacity changes | The cable, and a chime of two notes | Built |
| A find is fitted, or put in storage | It moves in the hangar | Two clanks and a hum | Built |
| The power comes back | The lamps come on | The generator; inside a switch, three relays and machines that start | Built |
| The first Raider is destroyed | The camera stays with it | After the explosion, four notes that climb | Built |
| Something is destroyed | An explosion that lights the ships near it | A loud one, heard from far | Built |
| The side that was hit | A flash on that side, and the slot blinks in the outline | | Proposed |
| A new trait is learned | It appears letter by letter | A tone for each kind of trait | Proposed |
| Jammed scanner | Noise over the scanner | Loud static | Proposed |
| Coming home | The station from inside | Two clamps, air, and a chord; from then on you hear the outpost | Built |

**Space always has a soft background noise** (built). That is mood at first, and later the reason the Quiet can be noticed. The caller has no sound of its own yet.
