# Moving art

Small loops for things the story describes as moving. Every loop runs on the clock in `scene_loop_step` (`src/room_visuals.c`), and a room without one never redraws on its own.

| Art | Moves when | Source |
| --- | --- | --- |
| Torch, Zork I and III | The torch is in view, on the floor or in its mount | ImageGen frames |
| Candles, Zork I | They are lit | ImageGen frames |
| Balloon burner, Zork II | The newspaper burns, seen from the basket or outside | ImageGen frames |
| Dam sluices, Zork I | The gates are open and the reservoir is still full | `tools/build_water_loops.py` |
| Dam Base, Zork I | Water comes over the dam or through its gates; the face is dry while a drained reservoir refills | `tools/build_water_loops.py` |
| Leaking pipe, Zork I | The Maintenance Room is flooding, until the water covers the pipe | `tools/build_glow_loops.py` |
| Aragain Falls, Zork I | Always, from its own room (with or without the solid rainbow), On the Rainbow, Canyon View and Rocky Ledge | `tools/build_water_loops.py` |
| Curtain of light, Zork II | Always in the Safety Depository | `tools/build_glow_loops.py` |
| Leak, Zork II | Always in the Pool Room; rings spread on the pool until it drains | `tools/build_glow_loops.py` |
| Glowing crack, Zork II | Always in the Dreary Room, brightening and dimming | `tools/build_glow_loops.py` |
| Dragon's smoke, Zork II | The dragon is in the room, resting or standing | ImageGen frames |
| Steam, Zork II | The Ice Room's glacier has melted | `tools/build_glow_loops.py` |
| Mist, Zork II | Always in the Cool Room, out of its west tunnel | `tools/build_glow_loops.py` |
| Glowing moss, Zork II | Always in the Great Cavern, Narrow Tunnel, Topiary (all three pictures), Formal Garden and North End of Garden | `tools/build_glow_loops.py` |
| Spin field, Zork II | Light turns around the floor of the room the field is in: the Carousel Room's floor ring, or the Low Room's floor once the triangular button sends it there. While the field turns the Carousel Room, the Low Room's carved gear turns with it. Everything turns four times as fast after the square button | `tools/build_glow_loops.py` |
| Machine Room tubes, Zork II | Always. The left tube glows while the field is in the Carousel Room and the right one while it is in the Low Room; the other is dark. They flicker faster after the square button, as the flywheel does | `tools/build_glow_loops.py` |
| Floating menhir, Zork II | Once it has been floated, rising and sinking two pixels | The game moves its sprite |
| Fire pit, Zork III | Always from the Parapet and the North Corridor | `tools/build_glow_loops.py` |
| Fog, Zork III | Always in the Foggy Room, drifting slowly | `tools/build_glow_loops.py` |
| Mist, Zork III | Always in the Barren Area and on the Cliff, through the gap in the ruined wall | `tools/build_glow_loops.py` |
| Torchlight, Zork III | The Engravings Room's secret door is open | `tools/build_glow_loops.py` |
| Glowing moss, Zork III | Always in the Crystal Grotto, behind the glints | `tools/build_glow_loops.py` |
| Crystals, Zork III | One glint at a time in the Crystal Grotto | `tools/build_glow_loops.py` |

- Each flame's first step is its original sprite. The other steps change only the flame's own pixels, and the item's focus box stays the same.
- ImageGen's frames of falling water shimmered in place, so the water keeps its scene's own pixels and lightens them in short bands that travel down each streak.
- The falls stay still where they are only a few pixels wide: End of Rainbow, the Shore and the river.
- The story calls for the older rooms' loops too: a "shimmering curtain of light", water flowing from a leak, a red glow from a crack, a pit filled with smoke and flame, and crystals that "glow and sparkle".
- The Parapet's dial never moves, so its numbers stay easy to read.
- The depository, pool, crack and fire loops only lighten and darken their scenes' own pixels. The steam and fog loops do the same. The glints, and the droplets and rings under the leaking pipe, are drawn.
- The diamond window in the oddly angled rooms stays still. Its brightness is the puzzle's clue.
- With the reservoir full and the gates closed, the story has water "pouring over the top" of the dam, and with the gates open it "rushes through" even when the reservoir is low. So the Dam Base is dry only when the reservoir is low and the gates are closed.
- The splash's droplets are no longer in `maintenance_flood.png`, so the still flood and the moving splash don't show them twice.
- The moss and torchlight are one picture each, at their brightest, which the game fades in and out over the scene.
- The Shallow Ford has only "dim light" in the story and no moss in its picture, so it stays still.
- The menhir's shadow stays on the floor, and its focus box covers the whole of its travel.
- The story tells of the spin field only by sound: "The whirring increases in intensity", "A dull thump is heard in the distance", and in the Low Room "your compass starts spinning wildly". The tubes and the turning light show the same state. Nothing marks the danger: the Low Room kills anyone who enters while the field there is fast.
- A flame scaled down inside a container or vehicle stays still.

`check_moving_art` in `tests/button_replay/routes.c` covers each state.

## Flame prompt

Each flame was made as an edit of a 2 by 2 sheet holding four copies of its crop from the game, enlarged with nearest neighbour.

> Turn the four copies into a four-frame looping animation, read left to right and then top to bottom. Animate only the flame: a small natural sway and a slight change of height, always attached to the same point and about the same size. Everything not named as moving must be identical in all four cells. Keep the same clustered pixel art on the same pixel grid, and the same palette. No flashing and no overall change of brightness.

## Smoke prompt

The first four frames of the sheet are used, as a soft grey layer.

> Edit image 1. It is a black sheet of 4 columns by 2 rows with no gaps: eight equal cells, read left to right and then top to bottom. Each cell is 32 by 48 art pixels, enlarged 12x, and one grey art pixel in each cell marks a dragon's left nostril, at column 26 and row 41 of the cell. Image 2 shows the same area of the game, for scale, lighting and pixel style only: do not copy the dragon into the sheet.
>
> Draw one thin wisp of smoke curling from the nostril, as an eight-frame looping animation for a 16-bit adventure game. It is a single continuous ribbon with two or three lazy S-shaped curls. In every frame the wisp starts exactly at the marked nostril pixel. It leaves to the left, clear of the dragon's face, then rises. It is 1 to 2 art pixels wide near the nostril and 3 to 5 near the top, and fades to nothing before it reaches the top or the sides of the cell. From one frame to the next the same curls move steadily up by about 4 art pixels while new ones form at the nostril, and frame 8 leads smoothly back into frame 1. The amount of smoke and its brightness stay the same throughout. It must be subtle, not a plume.
>
> Use only soft warm greys on a pure black (0,0,0) background: brighter grey means denser smoke. Use clustered pixel art on the same 12x pixel grid, with no blur, color, glow, sparks, dragon, scenery, borders, gutters, labels or text.

## Foggy Room and Dam Base prompts

Both are edits of the scene, enlarged with nearest neighbour. The Foggy Room (`z3_foggy_room.png`) uses the whole result.

> Edit the supplied 1440 × 612 panoramic cave bitmap in place. Preserve the full 40:17 canvas edge to edge, exact framing and every existing rock, path, shadow, light and opening in its original position. Keep the original chunky nearest-neighbor 6×6 pixel blocks of a 240 × 102 16-bit adventure game background. The sole change is clearly visible wispy fog suspended in the dank passage. Add several translucent cool pale grey-lavender veils in long, loose, mostly horizontal strands with gentle undulations, broken tapered ends and gaps of clear air. A few drift out from the wide left opening onto the dim purple landscape and the narrow dark north opening at center. Some float at waist height visibly crossing in front of the brown rock walls, others skim across the foreground path. Vary their length and density, with thin luminous centers fading through clustered pixel steps to transparent edges. Make the fog immediately legible even at 240 × 102, airy enough to see the rocks and path clearly through it. Cool the orange-brown stone very slightly only behind the mist. Leave all other pixels unchanged. No dense white clouds, smoke plumes, dust, outlines, overall haze, blur, new details, characters, objects, additional openings, text, labels or borders.

The dry Dam Base (`z1_dam_base_dry.png`) takes only the dam's face and waterline from the result. The rest is the original picture.

> Edit image 1, a scene from a 16-bit adventure game enlarged 6x with nearest neighbour: the foot of a great stone dam beside a river. In it, water pours down the bays between the dam's piers and throws up white spray. Show the same dam with its gates shut. No water falls anywhere: each bay between the piers shows a dry, dark, mossy stone wall with old water stains, and the arches along the top stay as they are. Remove all the spray and mist at the dam's foot, and let the calm dark river meet the stone at a clean waterline with only a faint reflection. The river, near masonry, paving, small puddle, cliffs and trees stay as they are.

## Secret door prompt

The stairs beyond the Engravings Room's secret door (`engravings_open.png`) used to look as if they climbed. Only the inside of the doorway comes from the result.

> Edit image 1, a scene from a 16-bit adventure game enlarged 6x with nearest neighbour (image 2 is the same scene at its real size, 240x76). It is a stone room whose carved north wall has a secret door standing open at the center. The story says: "Beyond the secret door are dark, forbidding stairs leading down to a passage below. Flickering torchlight illuminates the passage."
>
> The steps now painted in the doorway wrongly look as if they climb. Repaint only what is inside the doorway. The stairs drop away steeply right behind the threshold, so from this eye level no steps, treads or horizontal stripes are visible at all. Show the room's floor reaching the doorway and ending at a clean worn stone edge just inside it. Behind that edge is an open drop into darkness. Beyond the drop, show the passage's two side walls and its low stone ceiling slanting down and away from the viewer into the dark, so it clearly descends. A warm orange-amber torchlight rises from below: brightest low in the opening just above the floor's edge, touching the lower side walls and fading to deep shadow toward the top. No torch, flame or floor beyond the edge is visible. The light is modest and the passage feels dark and forbidding.
>
> Keep the exact framing, camera, architecture, colors, light and clustered 16-bit pixel art of image 1, on the same 6x pixel grid. Everything outside the doorway, and the doorway's own size, shape and position, must stay identical. No characters, items, new openings, railings, borders, labels or text.
