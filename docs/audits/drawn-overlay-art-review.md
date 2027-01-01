# Drawn overlay art review — 2026-12-25 and 2026-12-26

Several scenes used shapes drawn by code, or pasted patches, on top of the pixel-art
backgrounds. This pass replaces them with native-size pixel art and checks each screen's
states against the story text.

The replacements were placed pixel by pixel at game size, using colors and pieces from the
backgrounds and item sheets already in `assets/`. They are not ImageGen output, so no
prompts exist for them. Layers that belong to one spot are screen layers in
`assets/items/frames.json`; see [the item art guide](../../assets/items/README.md).

## Screens

| Screen | Change | States checked |
| --- | --- | --- |
| Zork I Torch Room, Dome Room | One rope: knotted at the railing, hanging into the room below. | Tied, untied |
| Zork I Dam | Bolt and bubble share the panel's center line. | Bubble dark, glowing |
| Zork I Shaft Room, Drafty Room | Matching chain and basket. From below, the chain runs off the top of the view and is hidden while the basket is up. | Basket up, down |
| Zork I Maintenance Room | Painted buttons, broken pipe and rising water. | No leak, leak, water at 1, 2, 5, 9, 12 and 14 |
| Zork I Troll Room | The west hole is part of the wall. | Troll present |
| Zork II Guarded Room, Workshop | Two sides of one door. Its cobwebs are torn once it opens. | Shut, open; guardian awake, asleep |
| Zork II Menhir Room | The F sits in the carved circle; the glow follows the stone. | Standing, enchanted, floating, fallen, gone |
| Zork II Top and Bottom of Well | Bucket hangs from a rope; the etchings are cut into the stone. | No bucket, empty, with water, aboard |
| Zork II volcano ledges and balloon | Mooring wire, burner flame and two far ropes seen from the basket. | Narrow and Wide Ledge, moored or not, inside or outside, gnome's door open |
| Zork II balloon, unmoored | The braided wire is tied to the rim and hangs over the side; outside, its end lies on the ground. | Inside, outside, in the air; inflated, deflated |
| Zork II Dreary Room | The crack is part of the wall and lights the rock around it. | Door shut, open |
| Zork II Dusty Room | The brick and string sit in the box's hole; the burning end sparks. | Unlit, burning |
| Zork II fuse outside the box | The string trails from the brick's hole and sparks at its end. A string burning alone sparks too. | Brick with string, string alone; unlit, burning; several rooms |
| Zork II Cage | Bars and drifting gas. | Several gas phases, cage thrown aside |
| Zork II Machine Room | The flywheel turns. | Stopped, running |
| Zork II Crypt | The F is carved; its outline glows in the dark. | Lit, dark, door open |
| Zork II Landing | The barrier flows across the floor, then flares and fades at the end. | Barrier, flare, clear |
| Zork III Beam Room, Button Room | The beam stops at whatever lies in its path. | Clear; blocked by sword, lamp and lantern |
| Zork III mirror box | T-bar and arrow turn together; the poles and the pine panel move. | Eight headings, pole raised and lowered, panel open |
| Zork III Flaming Pit parapet | The dial's pointer follows its number. | 1–8 |
| Zork III Cliff, Cliff Ledge | One rope, tied at the tree and hanging to the ledge; tied to the chest, its end runs across the ledge and once round the chest. | Rope at the tree, with and without the chest, tied to the chest before the man comes |
| Zork III Royal Puzzle entrance | Sandstone floor in the shaft; the ladder shows on the way out. | Before and after leaving |
| Zork III Damp Passage, Water Slide, High Arch | Moss grows from the stone. | Default |
| Zork III Treasury | The second figure fades in as mist. | First figure, both figures |
| Zork III Jewel Room, 776 | The jewels lie on the pedestal instead of floating beside it. | All three, ring taken; door shut, open |
| Zork III Jewel Room, 948 | After the ring is stolen the story hides the cage, so the room is unfinished, with a bare pedestal and a wall plaque. | Before and after the theft |

## Second pass — 2026-12-26

| Screen | Change | States checked |
| --- | --- | --- |
| Zork III Key Room | The open manhole has a worn iron rim, and its stone shaft falls away into the dark. | Cover on, cover moved |
| Zork II Top and Bottom of Well | The water is a pool in the bottom of the bucket. | Outside and aboard, with and without cargo |
| Zork II Narrow Ledge | The coin lies on the floor by the archway, clear of the gnome, the balloon and the basket rim. | Gnome present; balloon away, deflated, inflated, moored, aboard |
| Zork II Tiny Room | The letter opener's handle comes out of the keyhole toward the viewer. | Door shut, open |

## Third pass — 2026-12-26

| Screen | Change | States checked |
| --- | --- | --- |
| Zork I river rooms, aboard the boat | The bow is one smooth tube over a slatted floor. Cargo is drawn at full size and overlaps when the boat is full. The label is a readable tag. | Label only, a few items, full load |
| Rooms with water, drops or a caged center | Dropped items stay on solid ground. `data/item-floors.tsv` gives the limits. | One, two and four items |
| Zork I Cyclops, Troll and Treasure Rooms | Dropped items stay clear of the figures. | One, two and four items |
| Any crowded floor | Extra items overlap at full size instead of shrinking to a few pixels. | Ten items |
| Zork II Dragon's Lair | The princess has the rock the story seats her on, and it stays after she leaves. | Seated, awake |
| Zork I Dam Base | The air pump rests on the mossy ledge. | With the boat inflated |
| Zork II Deep Ford | The ripples around the dead dragon are pixel art. | Default |

## Focus-box pass — 2026-12-27

Every focus box the screenshot gallery can show was checked against the art, and about 210
were moved or resized to frame the thing they name. Two pictures were added from existing
sprites: the window in the floor of Zork II's angled entry, and the crystal sphere lying on
the sand of the broken aquarium.

| Screen | Change |
| --- | --- |
| Zork I Reservoir rooms and Dam | The water box follows the full lake, or the stream or pool left after draining. |
| Zork I Clearing and Grating Room | The grating box fits the open, closed and seen-from-below pictures. |
| Zork II balloon rooms | The receptacle box and the kindling follow the basket, deflated or inflated. |
| Zork II Crypt | The secret door box is the same whether the door is shown lit, dark or open. |
| Zork III High Arch | After the quake the aqueduct box frames the arches still standing. |

Boxes for things with no exact edge, such as bank walls and moss, are unchanged.

The gallery's 541 states, covering 275 rooms, never showed 48 of the 388 fixed boxes. A later
check found:

- 8 can be selected in play. Seven now have a saved state under `checkpoints/`; the glacier is
  already captured by the frozen Ice Room replay.
- 9 belong to Zork III rooms 20, 48, 57 and 151, where no safe way to stop is known.
- 31 were for things no known state offers as a target, such as Zork I's songbird and Zork III's
  robot and fish. These entries were removed.

It led to these changes:

| Room | Change |
| --- | --- |
| Zork III Hallways 44, 54, 113, 169 and 224 | The view north follows the mirror box: a mirror, its open panel, a wooden wall or a clear corridor, as the story describes. A side of the box to the south shows its name only. |
| Zork III South Corridor | The bronze door is drawn while cell 4 is in place. |
| Zork III Dungeon Entrance | The wooden wall to the south shows its name only. |
| Zork II teapot | The water inside is framed on the teapot, not on the Circular Room's bucket. |
| Zork II Ice Room, Zork III Engravings Room, Ladder Top, Ladder Bottom, Narrow Rooms 48 and 151 | The glacier, secret door, ladder and Guardian boxes fit the art. |

## Beam blockers

The story stops the beam for any object dropped in the Beam Room. The scene used to show
this only for the sword. It now draws the first portable object there across the beam, in
both rooms that see it.

## Results

- mGBA 0.10.5 restored 125 prepared states on the rebuilt cartridge. The barrier, dark
  crypt, cage, ladder exit and both endings were also played with the tested button routes.
  Captures matched the renders of the same states, apart from animation frames taken at
  another moment.
- For the focus-box pass, mGBA 0.10.5 restored 144 of the 541 gallery states, chosen so that
  every changed box the gallery can show appeared at least once. R was pressed through each
  room's items, and all 225 captured boxes matched the renders exactly.
- Frame pacing in the animated rooms was the same as on the previous cartridge.
- The golden route trace changed only in its picture columns, and only in these rooms.
- `make test`, `make test-action-profiles`, `make test-roms` and `make rom-budget` passed.
