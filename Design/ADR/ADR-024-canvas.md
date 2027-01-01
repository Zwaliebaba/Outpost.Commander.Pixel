# ADR-024: One canvas in the engine, for letters, panels and buttons

1 January 2027. Accepted. That the canvas lives in `NeuronClient`, with a shared panel, button and row, is Stefan's choice. How it is divided is chosen by Claude.

## Context

`GameApp/Canvas` drew pictures, bars and letters for every screen. Above that nothing was shared: the station and the hangar each had their own rows, boxes and wrapped text, and in the hangar the row that lit up was one pixel lower than the row that took the click.

## Decision

- **`NeuronClient` has three parts.** `Alphabet` measures letters and breaks text into lines. `Canvas` collects the sprites of a frame. `Controls` draws what several screens have: `AddPanel`, `AddRow`, `AddButton` and `AddWrappedText`.
- **`GameApp` keeps what belongs to this game.** `GameCanvas` is the canvas with our textures by name, and it holds the colors and what they mean. The layout of `Interface.dds` stays in `GameTextures.h`. The screens and their texts stay where they were.
- **One `ScreenArea` for drawing and for clicking.** A control is drawn in an area, and the screen asks the same area whether it was clicked.
- **Nothing is remembered.** A screen says every frame what there is. There is no tree of windows, no callback and no layout that arranges itself.
- **`ClipTo` cuts off what lies outside an area,** on the processor, so that everything still goes to the renderer in one call. An enlarged picture is cut between its own pixels.
- **It is called a panel and not a window,** because `Neuron::Window` is the one of Windows.

## Consequences

- The station and the flight look exactly as before: 11,648 frames were compared, sprite by sprite. In the hangar the light behind the chosen find is one pixel higher, where the click is. Its text stands in the middle of it now.
- The panels of `BattleView` are still placed by hand. They change over when one of them has to change anyway.
- No screen clips yet. It is there for a list that is longer than its panel, and only tests use it.
- Which screen is open, and what Esc closes, is still decided in `Main.cpp`. A third screen that can be opened is the moment to change that.
