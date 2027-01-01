# The courier

Status: 1 January 2027. **Decided by Stefan: built as drawn, all eight screens together.** He rejected keeping the courier as a second ship. **Built on 1 January, and waits to be played.** It continues the story after [23-Where-To.md](23-Where-To.md) and is a simpler version of question 3 in [12-Part-1.md](12-Part-1.md#3-did-anybody-know). Spoilers for part 1.

**In short:** the courier on the list was on its way to Earth. You look for it in the dark part of the map, find out which of three wrecks it is, and read the letter it carried. Then you tow it home past two Raiders, and send it on. Only Ines talks, with one action at a time.

![The courier in eight screens](Images/courier-storyboard.png)

## The eight screens

| | You see | You do |
|---|---|---|
| 1 | Home. The courier was heading for Earth | M: open the map |
| 2 | The map, with a line into the part where nobody has been | Fly there |
| 3 | Three wrecks. Ines says what ours must be like: it was running when it was hit, so it does not tumble | Tab: look at each one, and fly to the right one |
| 4 | A small ship, hit from behind | Hold F: look inside |
| 5 | Halden's letter: the Raiders want what the crew knows about Earth | Hold F: tow the ship home |
| 6 | Two Raiders, while you are slow | F: let go and fight. Or pull on |
| 7 | The courier in the hangar, repaired | Click it: send it off |
| 8 | It flies on to Earth | The next question: *find our forty* |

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
- **The cable** is 85 units long. With it on, a ship flies at 40% of its speed and turns at 45%, without burst and **without shield**.
- **`F` does one thing at a time.** Look inside, tow, let go: for each the key has to be pressed again. Within 200 units of home the cable stays on, and `F` goes inside with the courier.
- **Two Raiders, a Ram and a Lurker, come once,** when the ship is more than 300 units from the wrecks and no other Raider is in sight. They have seen you already. Until then no other Raiders appear.
- **The courier waits** where you let it go, also when your own ship is destroyed. The screen and the map show where.
- **The planet** behind home is now rust and mauve, so nobody takes it for Earth.

### Let go or pull on

600 simulated journeys at 40% speed, and everybody brought the courier home:

| Answer | Towing | Lowest hull, average | Ships lost | Raiders destroyed |
|---|---|---|---|---|
| Pull on | 26 s | 42% | 6% | 0.1 |
| Let go, fight, come back | 47 s | 60 to 75% | 0 to 4% | 2 |

Pulling on is faster and costs hull. Fighting is slower and safer, and gives experience. **With the shield on, pulling on cost nothing** (97% of the hull was left), so there was no choice. At a third of the speed it cost too much: 11% lost their ship.

## Weak points

- **The fight is the safer answer for whoever fights well.** Then pulling on only saves time. Only a playtest shows whether anybody hesitates.
- **After a restart the courier lies at its first place again,** and not where you let it go.
- **Friends do not see each other's courier.** Everybody has their own story, so everybody has their own.
- **From where you stop, the Ram's wreck is partly outside the picture.** Its arrow is there, and Tab names it.

## How we know it works

Somebody who plays it for the first time opens the map without being told twice, can say why they chose that wreck, and hesitates for a moment in screen 6.
