# MVP art assets

Base reviewed: `main` at `c90df0a60e8c79c5f304235085a0c2e2c0bbe89f`. MVP scope follows the first hour in `Design/12-Part-1.md`. What has been decided and built since is in `Design/02-Decisions.md` and `Design/18-Plan.md`.

Editable models and 2D atlases live here in `Art`. Production DDS files are in `OutpostCommander/Assets/Textures`. The actual game already implements salvage, finds, all four Wren fits, the two combat experiments and an audio bank. The new pack supplies the visuals for the remaining first-hour assets and the proposed interaction presentation. Their gameplay consumers can use the registered textures as they are developed.

## Surface assets

Every model has the object origin at the preview cell center. Ships share +X nose, +Z up, the existing isometric ray-renderer projection and 16 facings. State rows are rendered in order and the slice is `row * facings + facing`. The source and runtime texture use the same stem, and each object's preview is `Preview/<stem>.png`.

| Stem | Purpose | Cell (px) | Facings × rows = DDS slices | State / fit order | Status |
|---|---|---:|---:|---|---|
| `Wren` | Player and shared commanders | 112×80 | 16 × 12 = 192 | Starter, scanner, radiator, both; each off, small flame, full flame | Existing, validated |
| `Ram` | Armored Raider | 104×80 | 16 × 2 = 32 | Off, thrust | Existing, validated |
| `Lurker` | Ambush Raider | 96×80 | 16 × 2 = 32 | Off, thrust | Existing, validated |
| `Rock` | Rotating asteroid cover | 96×96 | 32 × 9 = 288 | Nine shapes, 32 consecutive rotation angles per shape | Animated |
| `Outpost` | Home, story states and power-up | 256×208 | 1 × 10 = 10 | Story states (0–2), beacon dark (3–4), full-power stages (5–7), emergency lamps (8–9) | Animated |
| `Wreck` | Farshield exploration wreck | 208×144 | 1 × 1 = 1 | Damaged Farshield hull | Existing, validated |
| `Finds` | The two first-hour equipment finds | 48×48 | 1 × 2 = 2 | Focused scanner, heat radiator | Existing, validated |
| `Freighter` | Supply convoy | 184×116 | 16 × 2 = 32 | Off, thrust | New, loadable and previewed |
| `Scout` | Unarmed Raider scout | 72×54 | 16 × 2 = 32 | Off, thrust | New, loadable and previewed |
| `EscapePod` | Flyable recovery pod | 56×44 | 16 × 2 = 32 | Off, thrust | New, loadable and previewed |
| `ScoutWreck` | Disabled scout and debris | 72×54 | 16 × 1 = 16 | Wreck | New, loadable and previewed |
| `Beacon` | Navigation/scanner beacon | 48×56 | 1 × 3 = 3 | Offline, active, damaged | New, loadable and previewed |
| `CargoCrate` | Floating salvage and debris | 48×48 | 1 × 2 = 2 | Crate, debris | New, loadable and previewed |
| `AccessCard` | Halden quest object and cache | 40×32 | 1 × 1 = 1 | Card | New, loadable and previewed |
| `WrenWreck` | Recoverable player wreck | 112×80 | 16 × 1 = 16 | Wreck | New, loadable and previewed |
| `RamWreck` | Disabled Ram | 104×80 | 16 × 1 = 16 | Wreck | New, loadable and previewed |
| `LurkerWreck` | Disabled Lurker and quest salvage | 96×80 | 16 × 1 = 16 | Wreck | New, loadable and previewed |

Scale follows the active game. The existing station's visible extent is about 166×136 pixels; all three states retain that footprint and the existing 256×208 cell. The freighter's visible hull is up to 141 pixels wide and its exhaust is included in the larger cell. Scout and pod are smaller than the Wren. The current Wren's fitted components are geometry in its existing four fits, so no additional attachment renderer is required. Wrecks preserve their originating hull, pivot and facing order while showing broken parts, shutdown and debris. The existing `Mine.blend` and preview remain authored source for a later equipment need.

## Ambient animations

`Rock.blend` uses 32 facings for each of its nine existing shapes. `Rock.dds` stores `shapeIndex * 32 + frame`. The game varies rotation period, phase and direction for each rock using the battle clock. The 96×96 cell, world position and collision circle are fixed. The same light and normal encoding is used at every angle.

`Outpost.blend` has the following ten rows, each rendered with one facing. Use zero-padded frame collection names to keep their alphabetical order.

| Slice | Picture |
|---:|---|
| 0 | Restored, antenna illuminated |
| 1 | Abandoned, all lights dark |
| 2 | Supplied, antenna illuminated |
| 3 | Restored, antenna dark |
| 4 | Supplied, antenna dark |
| 5 | Full power coming online, first hangar lamp yellow and second red |
| 6 | Full power coming online, both hangar lamps yellow |
| 7 | Full power coming online, both yellow hangar lamps and the first window |
| 8 | Emergency generator starting, first hangar lamp red |
| 9 | Emergency generator running, both hangar lamps red |

The first generator hold illuminates the emergency red lamps at 20% and 45% of actual work progress. While the replacement breaker is missing or aboard the ship, the red lights remain on with the existing red hangar illumination. Installing the breaker in the station restores full power. When the commander next goes outside, the yellow lamps and first window come on in three 0.4-second stages, and the powered mast then pulses for 0.4 seconds in each three-second cycle. The dock's existing 16 procedural lamps show a warm three-lamp chase when an empty ship approaches the fully powered station. The alternating yellow unload cue remains associated with carrying cargo.

Each rock's original angle and the first three station states retain their original texture bytes. The two expanded texture arrays add approximately 11.23 MiB of uncompressed payload and use the same material palette and DDS format. The Blender models, texture contract in `GameApp/GameTextures.h` and preview sheets agree on the slice order.

## Plain-color assets and atlases

| Texture | Dimensions and entries | Source and status |
|---|---|---|
| `Interface.dds` | 576×32, 1 slice | Existing `Tools/BakeSprites.py` — both alphabets, arrows, grid and ability icons |
| `Planet.dds` | 440×440, 1 slice | Existing `Tools/BakeSprites.py` |
| `MvpUi.dds` | 128×128, 1 slice, 64 16×16 entries | New `MvpUi.png` and `MvpAtlases.json` |
| `CrewPortraits.dds` | 192×96, 1 slice, 8 48×48 entries | New `CrewPortraits.png` — Ines, Renn, Suri, Marrow, Pim, three commander options |
| `MvpEffects.dds` | 256×192, 1 slice, 48 32×32 frames | New `MvpEffects.png` — six 8-frame families (shield impact, scan pulse, pickup, repair, boost and docking cue) |
| `Rooms.dds` | 320×180, 6 slices | `Tools/BakeRooms.py` — hangar, quarters, a shut door, the first two again without the breaker, and the hangar with the still of Marrow, for the screen of the station |
| `FirstEvening.dds` | 640×360, 2 slices | `Tools/BakeRooms.py` — the forty beds and the room of Commander Halden, as large as the screen |
| `Palette.dds` | 5×13, 1 slice | Existing `Palette.json`, unchanged material order and color steps |

`MvpAtlases.json` gives the exact label and rectangle for every icon, portrait and effect frame. The UI covers the original four items and blueprints, materials, access card, cargo, docking/repair, beacon/quest/own trace, affiliation and selection shapes, consider/hail/use, safe/live cursors, heat, visibility, scanner and neutral no-reading/jamming states, slot statuses, reusable panel parts, dialogue/keywords/loot/hangar, routes and rescue. The updated interaction proposal can use these without changing the existing two alphabets.

The procedural starfield, grid, real-time HUD, attack marks, current projectiles and bursts, dynamic point lights, friendly commander tint and audio bank already exist on main and remain part of the visual/feedback coverage. Additional escort, story/outpost states, pod/recovery, scanner windows, portrait/dialogue, item UI and asset-driven effects are available in the runtime registry for their planned gameplay consumers. The armor, heat, movement, physics, inventory and network rules are untouched.

## Reproduce the textures

Every surface uses the accepted `RenderSprites.py` camera, shared material list, base light and encoded normal channels. There are 22 ordinary texture IDs and one palette. All new textures are uncompressed DX10 `R8G8B8A8_UNORM`, one mip level. World surface R is material (0 empty), G is base light, B/A encode normal; plain-color textures use ordinary RGBA. No palette materials were added or reordered.

From the repository root with Blender 5.2 on Windows:

```powershell
$blender = 'C:\Program Files\Blender Foundation\Blender 5.2\blender.exe'
$objects = 'Rock','Outpost','Freighter','Scout','EscapePod','ScoutWreck','Beacon','CargoCrate','AccessCard','WrenWreck','RamWreck','LurkerWreck'
foreach ($object in $objects) {
    & $blender --background "Art\$object.blend" --python Tools\RenderSprites.py
    if ($LASTEXITCODE -ne 0) { throw "Bake failed: $object" }
}
```

The existing surface models can be baked with the same command. Editable `.blend` sources are authoritative. `Art/Source/BuildMvpShips.py` provides reproducible authoring of the three new spacecraft and scout wreck; call Blender with `--background --python Art/Source/BuildMvpShips.py -- <Art directory>` to regenerate those models if desired. `Art/Source/GenerateMvpAtlases.py` regenerates the original editable 2D atlases, their layout JSON and inspection previews. Bake the new source atlases separately with Pillow and the development dependencies of `BakeSprites.py` installed:

```powershell
python Art/Source/GenerateMvpAtlases.py  # optional, to regenerate editable PNG sources
python Tools/BakeMvpAtlases.py          # converts the three current PNG atlases into game DDS files
```

No art tools are required for a normal game build. The texture descriptions in `GameApp/GameTextures.cpp` make slice counts and encoded texture type explicit. Each texture has the executable's MSIX/build content registration and corresponding GameApp test-copy entries in both project and filter files.

## Inspect in the real game

`--art-preview` is a read-only art inspection mode of the game executable, using the same D3D12 sprite renderer and texture loader as gameplay:

```powershell
& .\x64\Debug\OutpostCommander\OutpostCommander.exe --art-preview
& .\x64\Debug\OutpostCommander\OutpostCommander.exe --art-preview Freighter 8 lit
```

Home returns to the native-scale fleet lineup. Up/Down selects a texture, Left/Right selects its picture, Space animates the slice sequence, L toggles a local point light, and Esc closes the inspector. F11 changes the game's display size. The normal executable launch continues to start the salvage test.

Inspection images in `Art/Preview` include `MvpLineup.png` (native-size DDS-decoded asset comparison), `MvpFacings.png` (ordered facing sheets), `MvpInGameLineup.png` and `MvpInGameLighting.png` (captured from the running game), and `MvpInGameAtlases.png` (the three plain-color atlases rendered by the game).

## Validation

- All 11 new or extended surface textures were baked in sequence using Blender 5.2.3 LTS and the existing renderer. Every one matches its independently staged output byte-for-byte. The existing palette and restored outpost slice are byte-identical to base main. A repeated beacon bake reproduced both DDS and preview exactly.
- All 23 production DDS headers, dimensions, expected slice counts, encoded payload sizes and material/normal ranges were independently checked. Each surface slice is nonempty with transparent borders. The three RGBA atlas DDS payloads match the source PNGs exactly. The 120 named atlas rectangles are unique and in bounds.
- Debug|x64 solution build and unsigned MSIX packaging passed. All 23 DDS files and the existing audio/runtime files were verified in the MSIX and Visual Studio deployment recipe. The GameApp rendering tests pass, including native art-preview type and slice checks, actual GPU-rendered differences for every added texture and a lit/unlit lineup comparison.
- Launched the built Windows game, inspected all 13 new texture pages, three Outpost states, fleet lineup, lit/unlit Freighter, UI, portraits and effects, and entered the normal salvage and fighting gameplay. Independent visual QA found coherent native-scale appearance and no loading or visual blocker. The freighter lighting capture responds to a local point light with the same geometry and a directional warm highlight.
- Local network-suite caveat: Windows has UDP port 50438 in its excluded range 50365–50464, so the existing real-QUIC loopback test cannot start its listener on this host. All other current local tests passed. No networking implementation or test was changed for the art pack.
