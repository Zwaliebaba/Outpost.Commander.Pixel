# ADR-022: The step of the story follows from the story

1 January 2027. Accepted. That the start goes step by step is Stefan's choice. How it is made is chosen by Claude. What the steps are is in [21-Clear-Start.md](../21-Clear-Start.md).

## Context

The start has seven steps, and server and client both have to know which one a commander is in: the server to keep the finds fastened, the client to show one thing at a time. `story.json` and the messages already say how much power there is, what has been looked at, and who has the caller ([ADR-017](ADR-017-story-of-one-commander.md)).

## Decision

- **`StepOf(story)` in `GameCommon` works the step out** each time. It is stored nowhere, so it can never disagree with the story. `story.json` stays at version 3 and the messages at 15, and a story from before the steps has a step at once.
- **The server guards what changes the game:** finds in the wreck come loose with full power, nothing can be looked at in red light, and the caller can only be given away at its own step. A find that has already drifted from the wreck can always be taken.
- **No Raider comes by itself while a commander in the round has no light.** Finds taken by others still call one.
- **The client hides what has no use yet,** and never decides anything by that. `StationView` asks the step what to show, and plays what people say as a list of lines. A click goes on, and the list starts again when the commander comes in again. So nobody has to store which line was heard.

## Consequences

- A new step needs something in the story that tells it apart. For a step that leaves no trace there, a field and a new version of the file would be needed.
- A scene cannot continue where it was left. With at most three lines that costs two clicks.
- Two commanders in one round can be in different steps. A find that one of them cannot take yet is there for the other.
