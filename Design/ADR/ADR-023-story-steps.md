# ADR-023: The step of the story follows from the story

1 January 2027. Accepted. Changed the same day for the [simple start](../22-Simple-Start.md), which is Stefan's choice. How it is made is chosen by Claude.

## Context

The start has six steps, and server and client both have to know which one a commander is in: the server to bring the first Raider and to keep the finds away, the client to show one thing at a time. `story.json` and the messages already say how much power there is, what has been looked at, and who has the caller ([ADR-017](ADR-017-story-of-one-commander.md)).

## Decision

- **`StepOf(story)` in `GameCommon` works the step out** each time. It is stored nowhere, so it can never disagree with the story. The only thing that had to be added is `hasReadLog`, because reading leaves no other trace. `story.json` is at version 5 and the messages at 17. Whoever had given the caller away in an older file has read the log.
- **The server guards what changes the game.** The finds in the wreck are not in the picture and cannot be taken before the evening is over. In red light and with a Raider at the door nobody goes in. `GoOn` is the one thing a commander can do inside, and it means what the step needs.
- **The server brings the first Raider** (`Battle::BringFirstRaider`), and no other comes before the evening is over. In that fight the dock hides nobody.
- **The client asks `FirstEvening.h`.** `IsLedByTheHand` says whether the box takes the place of the whole interface, `EveningOutside` and `EveningInside` say what is in it, and `EveningGoalOf` where the arrow points. All of it follows from the snapshot, so nothing has to be remembered.
- **What comes later stays in the code,** behind the steps `GiveCaller` and `WithCaller`. `StoryRun::LeaveCaller` is the only way to them, and nothing calls it but the tests.

- **The first trip is no step.** The step is `Open`, and the box leads as long as no find is at home or on the ship (`IsFirstTrip`). Which abilities are known follows in the same way from the number of Raiders destroyed (`IsKnown` in `AbilityTexts.h`). That only hides an ability from the player: the key works and the server accepts it.
- **The trail goes on in the same way.** Five steps follow after `Open`, one for each value of `Trail` ([ADR-029](ADR-029-warren.md)), and the box leads until the list in the stores is read.
- **Only the victory and the pages to read are remembered by the client,** because they are a few seconds of showing and change nothing.

## Consequences

- A new step needs something in the story that tells it apart.
- Code that nothing in the game reaches gets old. The tests keep it alive, and the next storyboard decides what returns.
- Two commanders in one round can be in different steps. Each sees the finds and the first Raider by their own step.
