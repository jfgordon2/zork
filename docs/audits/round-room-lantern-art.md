# Round Room connected scenery and lantern review

The approved `Round-room-lantern-revised` study supplies the six visible art bands. The study preserves the stone layouts and adds a gentle, brighter yellow pool near the viewer. The light is baked into the backgrounds. The full-resolution East-West Passage study supplied the corrected left stair recess before the final crop.

The 240 × 76 bands occupy rows 10–85 of each 240 × 102 production PNG. Existing hidden rows are retained. The game displays the bands at screen rows 15–90.

## Room and route mapping

| Zork I room | Route to Round Room | Other story exits | Production background |
| --- | --- | --- | --- |
| 15 Round Room | Junction | N 175, E 205, S 228, W 130, SE 69 | `z1_round_room.png` |
| 130 East-West Passage | E to 15 | N/down 106, W 127 | `z1_east_west_passage.png` |
| 175 North-South Passage | S to 15 | N 106, NE 162 | `z1_north_south_passage.png` |
| 228 Narrow Passage | N to 15 | S 52 | `z1_narrow_passage.png` |
| 205 Loud Room | W to 15 | E 25, up 162 | `z1_loud_room.png` |
| 69 Engravings Cave | NW to 15 | E 11 | `z1_engraving_cave.png` |

The Loud Room's sound changes with story state and the platinum bar remains a separate movable sprite. Both sound states use the same background.

## Review results

| Check | Result | Evidence |
| --- | --- | --- |
| Native crop and lighting | Pass | Reviewed all six 240 × 76 bands and installed the approved pixels. |
| Focus on floor items | Pass | `audit_lantern_room_floor_focus` renders a sword on each background and checks its floor contact, enclosing gold corners and target ownership. The Loud Room right floor slot was moved clear of the stair foot. |
| Named scenery focus | Pass | Rendered and inspected the East-West stair recess, Loud Room stairs and cave engravings. Updated their anchors in `room_art.c` and added position assertions. |
| Buttons and story regression | Pass | `make test` passes. The replay audit checked 4,262 focused targets across 1,017 states with zero missing, out-of-band or mismatched boxes. |
| Visual evidence | Pass | Host renderer focus captures at native size, enlarged with nearest-neighbor scaling for review. Floor items are synthetic test placements. |
| Emulator screenshots | Unchecked | Focus evidence uses the shared game renderer on the host. No new mGBA captures were taken for this pass. |

To export the six floor-focus test images, create an output directory and run `ZORK_LANTERN_FOCUS_DIR=/path/to/output build/transcript-replay-test` after building `build/transcript-replay-test`.
