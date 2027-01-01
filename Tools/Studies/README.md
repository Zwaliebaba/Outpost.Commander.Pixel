# Picture studies

These scripts drew the pictures with which the look, the interface and the fight were worked out, before they were in the game. They are kept to draw a new study from, not because the game needs them. Nothing here ships.

    python Tools/Studies/Draw.py study4

That draws into `out/studies`, or into the folder that you give as a second argument. It needs numpy, Pillow and scipy. To use a new picture in the design, copy it to `Design/Images` yourself.

| Study | What it draws | In the design now |
| --- | --- | --- |
| `study` | The first two looks: a grid in space, and a planet's rings | No, the rings were rejected |
| `study3` | Open space, in flight and in the command pause | `study-space-flight.png` (here `space-fly.png`) |
| `study4` | The interface in flight and in the command pause | `study-interface-flight.png` |
| `wren` | The first Wren, built from voxels, in every direction | No, the Wren comes from Blender now |
| `study-fight` | The fight in which the nose follows the mouse | No, replaced by the one fight |
| `study-interface-room` | The same three screens with more and less room for the interface | No |
| `study-everquest` | The one fight with every EverQuest window, and with ours | No |
| `study-skills` | Practice in flight, and the skills screen | No, it is built |
| `study-finds` | The hangar with the finds, and the hold in flight | No, it is built |
| `study-items` | The Stores, the locker in flight, and a transfer between two ships | The three `study-items` pictures |

The studies build on each other: `study4` changes the source of `study3`, which needs `wren`, and the later ones start from `study-interface-room`, which reads `study4`. So a change in one of them shows in those after it. `study-fight` draws with an atlas that has left the repository, and `Draw.py` takes that from the history.
