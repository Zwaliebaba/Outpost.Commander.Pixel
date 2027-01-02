# Acceptance criteria

Status: 2 January 2027. The baseline is **measured** at `d67d640`, and the criteria are **proposed**.

## The baseline, and how it was measured

| What | Value | How |
|---|---|---|
| Picture | 640x360, scaled by whole numbers | The real program at 1920x1080: of 230,400 blocks of 3x3 pixels none has two colors |
| Panels in a fight | median 10.7 to 11.1 %, 95th percentile 12.2 to 12.7 %, most 42.6 % with the help open | `BattleView::Build` over 14,400 frames of simulated fights, union of all panels with a ground |
| Sprites | mean 1,109 and 1,195, most 2,283 | The same |
| Lights | most 7 | The same |
| `Follow` and `Build` | median 25 to 28 µs, 99th percentile 40 to 44 µs | The same, `g++ -O2` in a container, two runs. Only for comparison |
| Textures | 74.17 MB, 31 of 64 places | Size of the files |
| Colors in one picture | 132 to 235 | 9 pictures of the real program |
| Pixels that are background | 54 to 73 %, 40 % with the help open | The same |
| Pixels with a color of the object palette, among the others | 4 to 48 %, lowest beside the planet | The same. It counts planet and interface as *outside*, so it only compares versions |
| Graphics time | **not measured** | No graphics card in the container |

**How the pictures in *Before* were made.** The unchanged source of `main`, built with mingw and run under Wine with a software version of Direct3D 12, played with real key presses. The line *Your own server does not run. You play alone* in them comes from that: Wine has no MsQuic. On Windows it is not there.

**What was not done in Stage 1:** no MSVC build, no test suite, no checker and no run on Windows or ARM64. Nothing in the program changed, so there was nothing for them to find.

## Stage 1

- [x] Nine documents, and pictures of the game as it is
- [x] A concept at 640x360, drawn with the real pipeline
- [x] No change outside `Design/`
- [ ] D1 to D9 answered by Stefan

## Stage 2

**Result on 2 January 2027.** Measured on the program under Wine, on the files and in tests. What is not in the list was not measured.

| # | Result | |
|---|---|---|
| A2 | 197 pixels | met |
| A3 | 0, 1,191 and 1,571 lit pixels, so 1.32 times | met |
| A4 | Wren 70 pixels wide, its areas differ by 22 %. Ram 67 pixels and 8 % | met |
| A7 | 0.5 to 11.1 % of the picture, in twelve pictures of two trips and a fight | met |
| A9 | Station and wreck baked again on the same computer: the same bytes. The others were not baked again | part |
| B1 | Text, panels, bars and scanner together: 6.1 % in the middle and 7.2 % at the 95th percentile of a fight in the open, 6.4 and 7.7 % in the Warren. Counted the same way as before, panels alone: 3.4 %, and it was 10.7 % | nearly |
| B5, C3, C5 | Tests in `ScannerTests` and `BattleViewTests` | met |
| C2 | No file of the fight or the server has changed | met |
| Scale | 640x360, 1280x720, 1920x1080, 2560x1440 and 3840x2160: each pixel is a whole block, and the picture has 98 colors | met |
| Sprites | 1,594 per frame in a fight and 2,763 at most, of 8,192. `main` has 1,181 and 2,202 | met |
| Lights | 7 at most, of 32 | met |
| Time to build a frame | 33 µs in the middle and 57 µs at the 99th percentile, and 32 and 54 on `main`, on the same computer | met |
| Textures | 74.4 MB, and 74.2 MB on `main` | met |
| Graphics time, Release, ARM64, two players over the network | | **open**, only Stefan can |

**Look.** Measured by a script on frames of the real program.

| # | Criterion | Number |
|---|---|---|
| A1 | Colors of a surface sprite without a light on it are in the palette, also when hit or a friend | 100 % |
| A2 | Station between 166 and 200 pixels wide. The mouth of the hangar is wider than the widest facing of the Wren | 197, 79 against 72 |
| A3 | Abandoned, Restored and Supplied differ in lit pixels (Amber, AmberDim, Lamp) | Abandoned 0. Restored at least 300. Supplied at least 1.25 times Restored (the concept has 1.12, so it does not pass yet) |
| A4 | Wren 66 to 72 pixels at its longest facing. All facings of a ship cover areas that differ by at most 25 % | |
| A5 | Filled in one color at one to one, Wren, Ram, Lurker and Freighter are told apart by a person who knows the game | 16 of 16 |
| A6 | Each rock covers the ellipse of its radius | at least 92 %, and at most 3 pixels outside |
| A7 | Planet: dither at most 3 pixels wide, share of the picture in flight | at most 12 % |
| A8 | In the red emergency light the hull is still nearer to slate than to pink: red minus blue, mean over the hull | at most 40 of 255 |
| A9 | Two bakes give the same bytes | 100 % of files |

**Interface.**

| # | Criterion | Number |
|---|---|---|
| B1 | Everything in the flight display, text included, without a dialog | at most 7 %, 95th percentile |
| B2 | With the dialog of Ines | at most 15 % |
| B3 | No two texts touch | 0 in 14,400 simulated frames |
| B4 | No sign by color alone | In gray, each state still has a word or a shape |
| B5 | The scanner shows only what the snapshot holds | A test with a hidden Raider: no mark |
| B6 | Every text fits, in the longest language that exists | the existing tests, for the new places |

**Motion.**

| # | Criterion | Number |
|---|---|---|
| C1 | A key acts in the same frame as before | 0 frames later |
| C2 | The same inputs give the same fight as before | equal snapshots for 200 simulated fights |
| C3 | Camera: change of speed per frame, backward steps | at most 2 pixels, 0 |
| C4 | The followed ship does not shake against the background | 0 single-pixel jumps back and forth at constant speed |
| C5 | With *Animation effects* off, the same warnings are on the screen | equal lists |

**Technical.** Budgets as in [RenderingArchitecture.md](RenderingArchitecture.md#budgets), no warning in the build, all suites pass (367 tests at the baseline, counted in the source), all three checkers clean, `git diff main` shows no file of `NeuronCore`, `NeuronServer`, `GameCommon`, `GameLogic` or `OutpostServer`.

**Regression.** One trip with real key presses and one fight per item: flying, the five abilities, shield, hull and heat, docking, taking a find, fitting it, the Ram from scrap, the steps of the story, a saved game from before, two players over the network.

**The one that counts.** Stefan plays from a dark station to full power and says whether he wants to come home.

## Stage 3

A1 to C5 hold for every screen and object. Also: budgets of Stage 3. Each region is recognized from one picture without texts (4 of 4). Each screen has a *before* and an *after*. Two players fight together for ten minutes without an error. `ImplementationReport.md` names everything that is not finished.

## New tests

With the Microsoft Native Unit Test Framework, in the DLL of the library concerned.

| Suite | Tests |
|---|---|
| `NeuronClientTests` | A sprite uses the palette slice that it names. An unknown slice is refused. A light never moves a color by more than the limit. The scene scales exactly at 640x360, 1280x720, 1920x1080, 2560x1440 and 3840x2160 |
| `GameAppTests` | Every material exists in every slice. Sizes of station, ships and hangar. Each state of the story chooses the right frame. Share of the panels. No text overlaps. Scanner: hidden Raider, edge, overlap. Camera: C3, C4. Less motion: C5 |
| `GameLogicTests` | None new. They pass unchanged, and that is the proof of C2 |

## What only Stefan can check

CI builds Debug for x64 only, and a container has neither Windows nor a graphics card. At the end of each stage, from the root of the repository, in *Developer PowerShell for VS 2026*:

```powershell
git fetch origin feature/visual-transformation
git switch feature/visual-transformation
git ls-files "*packages.config" | ForEach-Object { nuget restore $_ -PackagesDirectory packages }
msbuild OutpostCommander.slnx /p:Configuration=Debug   /p:Platform=x64   /m /v:minimal /nologo
msbuild OutpostCommander.slnx /p:Configuration=Release /p:Platform=x64   /m /v:minimal /nologo
msbuild OutpostCommander.slnx /p:Configuration=Release /p:Platform=ARM64 /m /v:minimal /nologo
vstest.console.exe (Get-ChildItem x64\Debug -Recurse -Filter *Tests.dll).FullName /Platform:x64
python Build\CheckFormat.py
python Build\CheckProjectFiles.py
python Build\RunClangTidy.py
```

**Graphics time,** before 2.1 and after each stage, on the same computer with Release:

1. Start PIX, *Launch Win32*, choose `OutpostCommander.exe`, and take a timing capture of 10 seconds: once beside the station, once in a fight, once in the Warren.
2. Write down the median and the 99th percentile of the graphics time per frame, the name of the graphics card and the size of the display.
3. Do the same on the ARM64 laptop.

**Display sizes:** at 1280x720, 1920x1080, 2560x1440 and 3840x2160 each pixel of the game must be a full square of 2, 3, 4 or 6. A screenshot and a zoom in Paint show it. On a display that is no whole multiple, the picture has a black border, as now.
