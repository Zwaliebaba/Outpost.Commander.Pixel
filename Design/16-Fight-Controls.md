# Steering a fight

> **Replaced on 31 December 2026.** There is one way to fight now, and Stefan settled it after playing: [13-First-Test.md](13-First-Test.md#what-is-settled). Do not build this one again without asking him. The mouse no longer steers. The analysis below is why it once did.

Status: analysis of 30 December 2026. **Stefan chose option A, and only that one**, so the three were not built side by side. It is built with everything under "What has to change in every option", except the short stop of the picture and the pieces that fly off. How it plays is in [13-First-Test.md](13-First-Test.md). The rest of this document is the analysis as it was before the choice.

## The short answer

Both versions had the same mistake: **they gave the player buttons to manage instead of a ship to fight with.** The first had four orders, the second four guns with a time to wait. The proposal is to let the mouse point the ship, the left hand dodge, and the danger show itself in space:

> The nose follows the mouse. W flies there, A and D slide sideways, Space is a short burst out of the way. The left button fires, and holding the right button charges one heavy shot.

![The Ram shows the path of its charge, the Wren slides out of it and keeps its nose on the target](Images/study-fight-controls.png)

And because two choices made from a description did not survive being played, **the next version should contain three ways of steering, to switch between during the same fight.** That is how turning with A and D was chosen, and it was the one control decision that lasted.

## What goes wrong now

The numbers come from the game's own rules, played by the automatic pilot in 40 fights per style. It steers without pause, so read them as an indication.

| What happens | Measured | Why it feels bad |
|---|---|---|
| **The choice between guns is not real** | Dodging and holding all four keys wins 37 of 40. Dodging and choosing wins 35 | You press whatever is ready. That is watching a clock, not fighting |
| **The left hand does two jobs** | 97% of the shots fall while the ship is turning | A and D need the same fingers as 1 to 4. You stop steering to shoot, or stop shooting to steer |
| **The right hand does nothing** | One click per target | The fastest and most exact thing on the desk is unused |
| **You cannot get out of the way** | 0.7 to 0.8 seconds to move one ship's width aside, 1.2 seconds to turn around | The ship must first turn, then fly. A dodge is a plan made a second earlier, not a reaction |
| **You shoot at what you cannot see** | 20% of the shots go to a target outside the screen | No hit to see, so no reward |
| **The eyes are in the wrong place** | The guns are in the lower right corner, the ship is in the middle, its state in the lower left | Reading the panel costs you the fight |
| **Danger is a word** | CHARGE! blinks above the Ram | It says that something comes, not where |

The first row corrects an earlier claim. [13-First-Test.md](13-First-Test.md) says that choosing guns matters, because one gun alone does worse than four. That is true, but it was the wrong comparison: four guns without choosing do just as well.

## What other games do

- **Path of Exile 2** let players walk with the keyboard and aim with the mouse for one class, and it worked so well that the studio [reworked the other classes to match](https://pcgamer.com/games/rpg/path-of-exile-2s-developers-ended-up-reworking-the-entire-games-combat-around-a-new-control-scheme-because-of-a-single-class). A reviewer puts the gain in [moving one way while attacking another](https://pcgamer.com/games/rpg/playing-path-of-exile-2-with-wasd-makes-it-feel-like-a-true-action-game-and-ill-never-be-able-to-go-back-to-my-mouse). The current fight allows that on paper, but asks one hand to do both.
- **Starsector**, the nearest relative with ships seen from above, turns with A and D as ours does, and has a second mode in which [the ship keeps facing the mouse and A and D slide around the target](https://fractalsoftworks.com/starsector-guide-first-mission-walkthrough). Its other guns are left to the crew.
- **Cosmoteer** began with orders only, and later [added direct flying](https://walternaterealities.itch.io/cosmoteer/devlog/82680/cosmoteer-01411-arcade-style-ship-controls), with sliding, mouse aiming and an option to face the mouse.
- **Nova Drift** steers [towards the mouse and refuses separate aiming on purpose](https://steamcommunity.com/app/858210/discussions/0/2969524117998397092), because the drift is the game. Some of its players still ask for it.
- **Hades** is praised for [dashing without limits, feedback on every hit and movements that show what an enemy will do](https://medium.com/@Nat.Rowley/how-hades-creates-a-responsive-underworld-915715a7c2a). Its successor is criticised where [the marked area does not match the attack](https://nex-3.com/blog/hades-ii-has-a-legibility-problem/). Marking danger is only half of it; the mark must be exact.

What they share: one hand moves, the other points, there are few buttons, and the difficulty is in the enemy instead of in the keyboard.

## Three ways to steer

| | **A. Fly to the mouse** (proposed) | **B. Fly one way, shoot another** | **C. Command the helm** |
|---|---|---|---|
| Mouse | Turns the ship | Turns the guns, all around | Picks an enemy and a maneuver: circle it, keep away, take cover |
| Keyboard | W forward, A and D slide, Space bursts away | W, A, S, D are directions on the screen, Space bursts away | Space bursts away; the ship flies itself |
| Shooting | In front, with some help | At the mouse | By the crew; you time the heavy shot |
| Feels like | Being the pilot | Being a hero in a ship | Being the commander |
| Strong | Where you point matters again, so flanks and armor do too | The quickest to learn | Few keys, calm, and forgiving when the server is far away |
| Weak | Flying away means not shooting | The ship becomes a person who walks; Stefan rejected these direction keys after flying them | You may end up watching |

**A is the proposal** because it repairs the most rows of the table above and keeps a ship a ship. It has weak points. It changes a decision: the mouse turns the ship instead of A and D. And both parts of it, aiming with the mouse and guns that point forward, were turned down on a card. They were never played, and never together, which is the reason to test it next to the others rather than to argue for it.

**C is the unusual one.** It fits a game with *Commander* in its name better than anything else here. It is in the test because it is the only option that could turn out much better or much worse than expected.

## What has to change in every option

Changing the keys alone will not save the fight. These four belong to all three:

1. **Danger is drawn in space.** A Ram marks the exact path of its charge before it comes, and a Lurker marks the line of its shots. Outside the mark is always safe. That turns dodging into something you can learn.
2. **Every attack leaves an opening.** A Ram that missed drifts with its flank open for two seconds; a Lurker that has fired must cool down in sight. So a fight becomes a rhythm: *read, dodge, punish.* Not more than two Raiders attack at the same time.
3. **One limit instead of four clocks.** All shots cost heat, and a hot ship is seen from further away. Firing or cooling down is then the only choice to watch, and it is already the idea behind this game. Heat is a ring around the mouse; shield and hull are two thin lines below the ship. The panels at the bottom go.
4. **Hits are felt.** A flash, a push, a very short stop of the picture on a heavy hit, and pieces that fly off. Today a hit is a few sparks.

**One slot, one key.** What you built into the ship puts one ability on E: a missile, a mine, a decoy. Two ships then fight differently, and that is a choice made in the hangar instead of under fire.

**The crew talks.** Suri calls what you cannot see: *behind you*, *it is overheating*, *now*. That gives them a visible part again without a single key.

## The test

One fight, three ways to steer, F1 to F3 to switch, and R to start again. The same Raiders with the same marks. Play each three times and answer:

1. After which one do you want to press R again?
2. When you were hit, did you know why, and what you should have done?
3. Did you look at the ship or at the edge of the screen?

What would prove the proposal wrong: if A feels like fighting the ship instead of the Raiders, because turning takes time and the mouse does not.

The automatic pilot can check three things beforehand: that a marked attack can always be dodged by somebody who reacts within a quarter of a second, that holding the button all the time loses, and that standing still loses.

**Checked for option A:** a mark can be dodged at a quarter of a second, and also at 0.45. Standing still loses 15 of 24 fights. Holding the button does **not** lose, it only takes longer.
