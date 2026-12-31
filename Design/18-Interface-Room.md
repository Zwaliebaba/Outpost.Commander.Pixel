# Room for the interface

Status: **decided by Stefan**, 31 December 2026: two alphabets at 640×360, the small one for lists, values and item descriptions, the large one for story, crew talk and warnings. He wanted more room for the interface; how far you can see and the detail on the ships are fine. Both alphabets are in the game, see [ADR-010](ADR/ADR-010-two-alphabets.md).

![The game with both alphabets](Images/two-alphabets.png)

## The choice

**Keep one size and give the game two alphabets**: the large letters where you glance while flying, and a small one where you read or compare. Most of the shortage comes from the letters: the game now has only capitals, each six pixels wide. Lower case with a width per letter already reads easier, and a small alphabet doubles the room.

A separate, finer layer for the interface was the other candidate. It gives about the same room at about the same letter size, and costs more.

## Three ways, the same three screens

All three were drawn with the same content: in flight, a crew conversation and the hangar.

| | 1. Large letters | 2. Small letters | 3. Finer layer |
|---|---|---|---|
| World | 640×360 | 640×360 | 640×360 |
| Interface | 640×360 | 640×360 | 960×540, or 853×480 on 1440p |
| Height of a capital | 7 pixels | 5 pixels | 7 finer pixels |
| Characters across the screen | about 120 | about 185 | about 180, or 160 on 1440p |
| Lines of text | 32 | 45 | 49, or 43 on 1440p |
| Screen covered in flight, at 1080p | 16% | 11% | 8% |
| Screen covered by a conversation, at 1080p | 28% | 17% | 13% |

![The hangar panel in the three ways](Images/study-interface-room-hangar.png)

![The conversation in the three ways](Images/study-interface-room-talk.png)

Both pictures are cut from a 1920×1080 screen at real size. The portraits are placeholders.

## Can you read it?

Height of a capital, in pixels on the monitor and in minutes of arc, which is how large it looks to the eye. About 20 is a comfortable size for reading and 16 is the usual minimum.

| Monitor and distance | 1. Large | 2. Small | 3. Finer layer |
|---|---|---|---|
| 24 inch, 1080p, 60 cm | 21 px, 33′ | 15 px, 24′ | 14 px, 22′ |
| 15.6 inch laptop, 1080p, 50 cm | 21 px, 26′ | 15 px, 19′ | 14 px, 17′ |
| 27 inch, 1440p, 60 cm | 28 px, 37′ | 20 px, 27′ | 21 px, 28′ |
| 27 inch, 4K, 60 cm | 42 px, 37′ | 30 px, 27′ | 28 px, 25′ |

So 2 and 3 are the same size to the eye. The difference is shape: with seven rows a letter is better formed than with five.

## Why not the finer layer

- **It gives no extra room over small letters**, only nicer letters, thinner lines and more detail in portraits.
- **Every screen has to work at several sizes.** 1440p does not divide evenly, so the layout there is 853×480 instead of 960×540. With one size a screen is drawn and checked once.
- **Two sizes of pixel are visible next to each other**, most clearly where a panel lies over a ship.
- **In a window or on a display of 1280×720** the world is enlarged twice. The finer layer would then be enlarged once, with capitals of seven real pixels, or fall back to 640×360.

## What speaks against it

- **Five rows is little for a letter.** Long story text in it is tiring, so story and crew talk keep the large letters. Accents for other languages need one or two rows more, which costs lines.
- **Portraits and the ship in the hangar stay as coarse as the world.** If they should show more, the finer layer wins. The hangar and the star chart have no world behind them, so they could still get a finer grid later without mixed pixels.
- **It does not help a screen that shows too much.** In the hangar even the large letters fit, with room for text a third longer. What to leave out stays the first question.

## Where each alphabet goes

| Large | Small |
|---|---|
| The assignment, warnings, what the crew says, story, answers | Lists, item descriptions, values, notes on the network, names of wingmates |

## Not answered

The pictures above were drawn before the game had these letters, and they stand still. Whether the small letters stay readable while flying only shows in the game. A star chart and the outpost screens were not drawn.
