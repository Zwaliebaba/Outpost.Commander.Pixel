# Guide for whoever continues

Status: 2 January 2027. For a Claude or Codex session, or for several, that start without the conversation. Read [`AGENTS.md`](../../AGENTS.md) first: where the two differ, it wins.

## Where it stands

2 January 2027: all three stages are in `main`. Stefan has not played Stage 3 yet. Begin with [what Stage 2 built](README.md#what-stage-2-built) and the [report on Stage 3](ImplementationReport.md): both list where the game differs from these documents. The next task is his verdict. Whoever changes the model of the station or a wreck also looks at its circles in `GameCommon/Solids.cpp`, because ships stop there. To change a model of the home scene: edit `Art/Source/BuildHomeScene.py`, or `Art/Source/BuildShips.py` for the other ships and all wrecks of ships, run it with the name of the object, then `Tools/RenderSprites.py` on its `.blend`, and then `Tools/PaintOwnShips.py`.

## Start here

1. **Check the gate.** Stage 3 starts only after Stefan has approved it in his own words. A note of another agent is not an approval. Look at the table of decisions in [README.md](README.md): D1 to D9 are answered. A new answer goes into [../02-Decisions.md](../02-Decisions.md) before the code.
2. **Check the state:** `git fetch origin && git log --oneline origin/main..origin/feature/visual-transformation`. Each task has its number in the subject (*2.5 Station: ten frames*), so the log says what is finished.
3. **Merge `main` in** if it has moved. Never rewrite the branch: others may hold it.
4. **Take the next task** of [ImplementationRoadmap.md](ImplementationRoadmap.md) whose *After* is finished.
5. **When a task is done,** correct these documents in the same pull request. A document that describes yesterday is worse than none.

## What never happens

- No merge into `main` without Stefan's explicit word.
- No change in `NeuronCore`, `NeuronServer`, `GameCommon`, `GameLogic` or `OutpostServer`. If a task seems to need one, stop and ask.
- No number of the game changes: speed, damage, time, reach, radius.
- No larger target, no filter, no blur, no third library, no turning camera, no shadow on a ground.
- No figure that was not measured, and no *works* for what was only built.
- No violet before the device is found, and no picture that gives away a region, the Quiet or the crew.

## Roles and their files

One agent can hold several roles. **Two agents never hold the same file.**

| Role | Decides | Owns |
|---|---|---|
| **Lead** | Order, merges, questions to Stefan | `Design/VisualTransformation/README.md`, `ImplementationRoadmap.md`, `Design/02-Decisions.md` |
| **Art director** | Whether a picture follows [ArtDirection.md](ArtDirection.md). Says no | `ArtDirection.md`, `Art/Palette.json` |
| **Asset engineer** | How a model is built | `Art/` without the palette, `Tools/`, `OutpostCommander/Assets/Textures/`, `GameApp/GameTextures.*`, `AssetRedesign.md` |
| **Rendering engineer** | Palette slices, lights, background, camera | `NeuronClient/`, the background, light and camera files out of `BattleView`, `RenderingArchitecture.md` |
| **Interface engineer** | Flight display, scanner, screens | `GameApp/FlightDisplay.*`, `Scanner.*`, the views of the rooms, `Assets/Texts/`, `UIUXDesign.md` |
| **Tester** | Whether a criterion is met. Repairs nothing | `Tests/`, `AcceptanceCriteria.md`, `Images/Before` and `After` |

Until 2.2 is merged, `BattleView.cpp` belongs to the rendering engineer alone. `.vcxproj` and `.filters` are changed by whoever adds the file, and the lead solves the conflicts.

**Side by side is possible** for 2.5, 2.6 and 2.7 (after 2.4), and for 2.8 and 2.10 (after 2.2). Everything else is a chain. Three agents are as many as this work can use.

## One task from start to end

1. Say in one sentence what the player will see.
2. Write the test or the measurement that will show it, and run it on the old state.
3. Build it. For art: model, bake, and look at it **one to one**, among the other objects, before any detail.
4. Run the affected tests. At the end of the task once all suites and the three checkers.
5. Start the game and look. A green build says nothing about a picture.
6. Put a picture into `Images/After`, named after the task, and correct the documents.
7. Commit in small steps, art and its code together. Pull request into `feature/visual-transformation`, with the template.

**Brief for a helper:** the number of the task, the files it may change, the criterion, the command that proves it, and what it must return: files, measurement, picture, open questions. Look at the result yourself before it goes in.

## Commands

```powershell
# Bake one object, with Blender 5.2 or with: pip install "bpy==5.2.*"
blender --background Art\Outpost.blend --python Tools\RenderSprites.py
python Tools\PaintOwnShips.py       # After every change of Ram, Scout or Rock
python Tools\BakeSprites.py         # Interface and planet. Needs scipy

# The concept of Stage 1, into Images\After. Writes nothing else. About 10 seconds
python Design\VisualTransformation\Concept\DrawConcept.py
```

Build, test and measure: [AcceptanceCriteria.md](AcceptanceCriteria.md#what-only-stefan-can-check).

**Without Windows,** the parts that need no window can be built on Linux with `g++`, and the whole program with mingw and run under Wine with a software version of Direct3D 12. That was done for the pictures in *Before*. It shows pictures and proves no speed, no ARM64, no MSVC warning and no MsQuic.

## What is easy to get wrong

| | |
|---|---|
| A sprite stores the **number** of its material | New materials only at the end of `Palette.json` |
| Ships have 96 pictures: three engines, two lamps, sixteen facings | The same order in `GameTextures.h` and `Art/MvpAssets.md` |
| The Wren's fitted parts hold only the pixels that differ | New Wren, new `WrenFits`, in one commit |
| `OwnRam`, `DisguisedRam`, `Courier` and `Ice` are painted from others | Run `PaintOwnShips.py`, never edit them |
| The dish is a sprite of its own, and a test knows its place | Move both |
| The atlas generator writes three files | Commit only the one that was meant |
| Blender is right-handed, the game is not | `RenderSprites.py` mirrors Y. Do not do it again |
| Stefan decides from pictures, not from text | Show the picture first, in one sentence what it is, then ask |
| Adding explanations and panels has failed three times | Take something away first |

## Report at a gate

Finished work. Files and assets. Pictures before and after. Builds and tests with their result. Measurements against the baseline. Decisions taken. What is not finished or not checked. What comes next. Branch, last commit, pull request. What Stefan has to approve. Then stop.
