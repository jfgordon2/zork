# Moving art

Small loops for things the story describes as moving. Every loop runs on the clock in `scene_loop_step` (`src/room_visuals.c`), and a room without one never redraws on its own.

| Art | Moves when | Source |
| --- | --- | --- |
| Torch, Zork I and III | The torch is in view, on the floor or in its mount | ImageGen frames |
| Candles, Zork I | They are lit | ImageGen frames |
| Balloon burner, Zork II | The newspaper burns, seen from the basket or outside | ImageGen frames |
| Dam sluices, Zork I | The gates are open and the reservoir is still full | `tools/build_water_loops.py` |
| Aragain Falls, Zork I | Always, from its own room (with or without the solid rainbow), On the Rainbow, Canyon View and Rocky Ledge | `tools/build_water_loops.py` |
| Curtain of light, Zork II | Always in the Safety Depository | `tools/build_glow_loops.py` |
| Leak, Zork II | Always in the Pool Room; rings spread on the pool until it drains | `tools/build_glow_loops.py` |
| Glowing crack, Zork II | Always in the Dreary Room, brightening and dimming | `tools/build_glow_loops.py` |
| Fire pit, Zork III | Always from the Parapet and the North Corridor | `tools/build_glow_loops.py` |
| Crystals, Zork III | One glint at a time in the Crystal Grotto | `tools/build_glow_loops.py` |

- Each flame's first step is its original sprite. The other steps change only the flame's own pixels, and the item's focus box stays the same.
- ImageGen's frames of falling water shimmered in place, so the water keeps its scene's own pixels and lightens them in short bands that travel down each streak.
- The falls stay still where they are only a few pixels wide: End of Rainbow, the Shore and the river.
- The story calls for each of the last five: a "shimmering curtain of light", water flowing from a leak, a red glow from a crack, a pit filled with smoke and flame, and crystals that "glow and sparkle".
- The Parapet's dial never moves, so its numbers stay easy to read.
- The depository, pool, crack and fire loops only lighten and darken their scenes' own pixels. The glints are drawn.
- The diamond window in the oddly angled rooms stays still. Its brightness is the puzzle's clue.
- A flame scaled down inside a container or vehicle stays still.

`check_moving_art` in `tests/button_replay/routes.c` covers each state.

## Flame prompt

Each flame was made as an edit of a 2 by 2 sheet holding four copies of its crop from the game, enlarged with nearest neighbour.

> Turn the four copies into a four-frame looping animation, read left to right and then top to bottom. Animate only the flame: a small natural sway and a slight change of height, always attached to the same point and about the same size. Everything not named as moving must be identical in all four cells. Keep the same clustered pixel art on the same pixel grid, and the same palette. No flashing and no overall change of brightness.
