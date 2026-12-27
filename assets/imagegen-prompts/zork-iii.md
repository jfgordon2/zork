# Zork III ImageGen prompts

Consolidated Zork III prompt text and scene briefs follow.

Shared art direction and reused prompt groups are indexed in [Shared prompts and assets](shared.md).

## Backgrounds

Saved prompts, edits, and reconstructed scene descriptions are cataloged below. Reused prompt groups are in [Shared prompts and assets](shared.md).

### Background prompt mapping

Every Zork III background gap inventoried for this catalog now has either recovered prompt text elsewhere in this file or a clearly labeled reconstruction paired with its in-game room or state description. Reconstructed prompts are not presented as recovered historical prompts.


## Item sprites

- Prompt text is consolidated below and in [Shared prompts and assets](shared.md).
- [Item coverage notes](../items/ITEM_COVERAGE.md) records portable-object coverage and identifies code-drawn poses that have no ImageGen source.

## Encounter sprites

[Shared encounter prompts](shared.md#shared-encounter-prompts) and the [Zork III character and pose directions](#zork-iii-encounter-prompts) are cataloged here, including the man looking down from the cliff.

Historical visual references include the [Zork III encounter board](../../docs/art-history/encounter-options/imagegen-zork-iii.png) and [lineup study](../../docs/art-history/encounter-options/imagegen-lineup-iii.png). They provide design context; prompt text is cataloged in this file and `shared.md`.


## Consolidated prompt text

### Reconstructed backgrounds paired with in-game descriptions

These prompts were reconstructed from the production PNGs and bundled Zork III story. They are not recovered historical prompts. Room text below is copied from the game output.

#### `lake_shore.png`

- Room: Lake Shore.
- In-game description:
  > You are in a wide cavern on the north shore of a small lake. Some polished stone steps lead to the southeast and a sheer rock face prevents any movement around the lake to the southwest. The cavern is dimly lit from above.
- The production art was flipped left to right after generation. Facing the lake to the south, the steps to the southeast now sit on the left and the rock face to the southwest on the right.

> **Saved ImageGen prompt:** An atmospheric first-person 16-bit clustered pixel-art background for an authentic Game Boy Advance fantasy adventure. Landscape wide composition with the key props confined to the middle horizontal band so it reads at a 240 by 76 pixel viewport after cropping. Deliberate chunky, hand-clustered pixels, subdued early-1990s fantasy palette, readable shapes in deep shadow, no UI, text, letters, borders, numbers, watermarks, people, characters, or collectible props. North shore of a silent underground lake in an open wide cavern. At left a dark sheer basalt rock face meets still blue-green water, on the right polished ancient pale stone steps rise southeast. Ripples, dim cold diffused light from somewhere above, a small wedge of damp clear rock in the center foreground. Subdued slate cyan, deep indigo and gray with restrained pale reflections. No vessels or objects in the water.

#### `jewel_room.png`

- Room: Jewel Room.
- In-game description:
  > You are in a high-ceilinged chamber in the middle of which sits a tall, round steel cage, which is securely locked. In the middle of the cage is a pedestal on which sit the Crown Jewels of the Great Underground Empire: a sceptre, a jewelled knife, and a golden ring. A small bronze plaque, now tarnished, is on the cage.
- The cage, pedestal, and plaque are built into the background; the Crown Jewels are separate sprites placed inside the cage.
- The production art was flipped left to right after generation, so the west doorway sits on the left wall beside the cage.

> **Saved ImageGen prompt:** An atmospheric first-person 16-bit clustered pixel-art background for an authentic Game Boy Advance fantasy adventure. Landscape wide composition with the key props confined to the middle horizontal band so it reads at a 240 by 76 pixel viewport after cropping. Deliberate chunky, hand-clustered pixels, subdued early-1990s fantasy palette, readable shapes in deep shadow, no UI, text, letters, borders, numbers, watermarks, people, characters, or collectible props. High-ceilinged circular stone vault in a fallen underground empire. At center a tall round locked steel-bar cage, its lower bars and latch visible in the middle band, a low bare stone pedestal inside. A small blank tarnished bronze plaque is fastened to the cage. Side of room at right remains open and empty for game sprites, no machinery, people or jewels baked into background. Dim atmospheric amber reflected through dusty teal vault stone, large distinct shapes.

#### z3_aqueduct.png

- Room: Zork III room 203, Aqueduct. [Production reference](../z3_aqueduct.png).
- In-game description:
  > You are in a wide stone channel, part of the water supply system for the Great Underground Empire. The source of water was a waterfall to the south, which has long since dried up. Water flowed along the aqueduct to the north. This region is lit from above, although the source of light is not apparent.

> **Reconstructed ImageGen prompt:** Create the Aqueduct background for Zork III, room 203. Match the production reference's first-person view along a wide dry stone water channel inside the cavern. Block-paved channel floor runs north into a distant arched rock passage; low stone sidewalls border both edges and the high irregular limestone roof encloses the view. Keep the old waterfall/source to the south behind the viewer; the channel is dry now, with no standing or flowing water. Use dim cool overhead light with warm stone surfaces, detailed late-16-bit clustered pixels, native 240×102. Keep the continuous walkable channel and north passage within source rows 10–85. No bridges, extra exits, characters, portable objects, text, UI or border.

#### z3_barren_area.png

- Room: Zork III room 112, Barren Area. [Production reference](../z3_barren_area.png).
- In-game description:
  > You are west of the junction, where the rock-bound passage widens out into a large, flat area. Although the land here is barren, you can see vegetation to the west. South of here is a mighty wall of stone, ancient and crumbling. To the southwest the wall has decayed enough to form an opening, through which seeps a thin mist. A trail dips sharply into rocky terrain to the northwest.

> **Reconstructed ImageGen prompt:** Create Zork III room 112, Barren Area, matching the production image's broad, flat gray-violet rock clearing beneath an underground cavern roof. Show the enclosing ancient crumbling stone wall across the south side, with a narrow broken opening at the southwest/left and a faint thin mist seeping through it. Keep the northwest trail visibly dipping down over rough rock, the west edge showing a small hint of vegetation beyond the barren ground, and the eastward approach leading back toward the junction. Use the exact low first-person camera and quiet mauve-gray palette of the reference, detailed late-16-bit clustered pixels, native 240×102. The flat clearing remains walkable and open. No outdoor sky, added exits, buildings, people, props, text, UI or border.

#### z3_beam_room.png

- Room: Zork III room 6, Beam Room. [Production reference](../z3_beam_room.png).
- In-game description:
  > You are in the middle of a long north-south corridor whose walls are polished stone. A narrow red beam of light crosses the room at the north end, inches above the floor. The corridor continues north and south.

> **Reconstructed ImageGen prompt:** Create Zork III room 6, Beam Room, as a long polished-stone north-south corridor in detailed late-16-bit clustered pixel art. Match the production reference's centered, symmetrical view, warm amber-brown masonry, low coffered ceiling and long floor perspective. The far end has one square north doorway; keep a clear continuous walking floor from the foreground through the south entrance and toward that doorway. Leave the low crossing line at the north end unobstructed for the game's separately rendered red light-beam effect; do not paint a beam into this background. Native 240×102, key corridor geometry in rows 10–85. No extra passages, furniture, characters, loose objects, writing, UI or border.

#### z3_button_room.png

- Room: Zork III room 98, Button Room. [Production reference](../z3_button_room.png).
- In-game description:
  > You are at the southern end of a long hall. To the south, stairs ascend into darkness. To the north the corridor is illuminated by torches set high in the walls, out of reach. On one wall is a red button.

> **Reconstructed ImageGen prompt:** Create Zork III room 98, Button Room, matching the production reference's compact sandstone hall. The camera stands at the southern end: a short flight of broad steps rises toward darkness in the near foreground/south, while a level corridor continues north through a centered doorway. High wall torches cast warm amber light down the north passage; one small red button is mounted clearly on the right wall within reach. Preserve the low stone ceiling, block walls, floor plane and exact eye-level perspective. Detailed late-16-bit clustered pixels, native 240×102; keep the stairs, button and north doorway inside rows 10–85. No extra buttons, new exits, characters, props, text, UI or border.

#### z3_creepy_crawl.png

- Room: Zork III room 55, Creepy Crawl. [Production reference](../z3_creepy_crawl.png).
- In-game description:
  > You are in a dark and quite creepy crawlway with passages leaving to the north, east, south, and southwest.

> **Reconstructed ImageGen prompt:** Create Zork III room 55, Creepy Crawl, a dark natural cave junction matching the production reference. Use a low uneven limestone ceiling and rough fractured rock walls, with four distinct passage mouths leading north, east, south, and southwest. Keep each opening connected to the same dusty, stony floor; the southwest and near passages remain low and rough, while none is framed as a doorway. The central junction floor is broad enough to stand on and stays clear for separate dropped items. Deep charcoal, brown-gray and muted slate shadows with only faint ambient light, detailed late-16-bit clustered pixels, native 240×102 with every passage visible in rows 10–85. No extra routes, doors, water, creatures, props, text, UI or border.

#### z3_dead_end.png

- Room: Zork III room 86, Dead End. [Production reference](../z3_dead_end.png).
- In-game description:
  > You have come to the end of two adjoining passages to the west and the northwest.

> **Reconstructed ImageGen prompt:** Create Zork III room 86, Dead End, matching the production reference's small, rough rock chamber. Two adjoining tunnel mouths end here: one west/left and one northwest/back-left, with their mouths meeting the dusty stone floor. The opposite and right walls are solid irregular limestone and clearly mark this as the end of the routes; keep a simple open patch of foreground ground. Use a low cave ceiling, layered brown-gray stone and dim warm light, with detailed late-16-bit clustered pixels. Native 240×102; keep both passage mouths and their floor approaches inside rows 10–85. No other exit, stairs, doorway, characters, objects, text, UI or border.

#### z3_endless_stair.png

- Room: Zork III room 211, Endless Stair. [Production reference](../z3_endless_stair.png).
- In-game description:
  > You are at the bottom of a seemingly endless stair, winding its way upward beyond your vision. An eerie light, coming from all around you, casts strange shadows on the walls. To the south is a dark and winding trail. Your old friend, the brass lantern, is at your feet.

> **Reconstructed ImageGen prompt:** Create Zork III room 211, Endless Stair. Match the production reference's first-person position at the bottom of an immense stone stair that climbs, curves left and vanishes above into darkness. A sturdy low stone parapet follows the outer edge; tall close masonry and deep vertical shadow make the ascent feel endless. At the bottom, leave a continuous level landing that opens south into a dark winding trail. Eerie diffuse light falls from no visible lamp and casts long uneven shadows. The brass lantern at the player's feet is a separate game object; leave the near landing empty. Detailed late-16-bit clustered pixels, subdued slate with restrained amber light, native 240×102 with landing and first steps in rows 10–85. No other exits, people, props, text, UI or border.

#### z3_foggy_room.png

- Room: Zork III room 64, Foggy Room. [Production reference](../z3_foggy_room.png).
- In-game description:
  > You are in a dank passage filled with a wispy fog. A spooky passageway leads north and a wider path heads off to the south. To the west, the path leaves the rock and enters an eerie, shadowy land.

> **Reconstructed ImageGen prompt:** Create Zork III room 64, Foggy Room, matching the production reference's damp underground passage and first-person camera. Rough brown-gray rock walls and ceiling enclose a broad floor; wispy pale green-gray fog hangs across the middle distance without hiding the three routes. A narrow spooky passage leads north, a wider walkable path leaves south, and an opening to the west transitions from rock into shadowy land. Each route meets the same floor continuously. Use subdued lantern-compatible light and late-16-bit clustered pixels, native 240×102; preserve entrance silhouettes and fog placement within rows 10–85. No extra openings, people, creatures, props, text, UI or border.

#### z3_guardian_hallway_v3.png

- Rooms: Zork III Hallways 44, 54, 113, 169 and 224 when the mirror box is not in the next hallway north. [Production reference](../z3_guardian_hallway_v3.png).
- In-game descriptions:
  > Room 44: This is a part of the long hallway. The east and west walls are dressed stone. In the center of the hall is a shallow stone channel. In the center of the room the channel widens into a large hole around which is engraved a compass rose. On either side of you are identical stone statues holding bludgeons. They appear ready to strike, though, for the moment, they remain impassive. The corridor continues north and south.
  >
  > Room 113: This is a part of the long hallway. The east and west walls are dressed stone. In the center of the hall is a shallow stone channel. In the center of the room the channel widens into a large hole around which is engraved a compass rose. The corridor continues north and south.
  >
  > Room 224: This is a part of the long hallway. The east and west walls are dressed stone. In the center of the hall is a shallow stone channel. In the center of the room the channel widens into a large hole around which is engraved a compass rose. Somewhat to the south, identical stone statues face each other from pedestals on opposite sides of the corridor. The statues represent Guardians of Zork, a military order of ancient lineage. They are portrayed as heavily armored warriors clasping formidable bludgeons. The corridor continues north.
> **Reconstructed ImageGen prompt:** Create the shared long Hallway background used for Zork III rooms 44, 113 and 224. Match the production reference's straight eye-level view down a blue-gray dressed-stone corridor, with parallel walls and ceiling receding to a dark north passage. A shallow stone channel runs along the center of the floor and widens at mid-room into one large circular hole bordered by an engraved compass rose. Keep the paving continuous on both sides of the channel and around the hole. Leave the Guardian statue locations empty for the game's separate sprites: at the near sides for room 44 and farther south in room 224; room 113 has no visible statues. Detailed late-16-bit clustered pixels, cool indigo stone and native 240×102, important floor features in rows 10–85. No extra exits, baked-in statues, people, props, legible writing, UI or border.

#### z3_hairpin_loop.png

- Room: Zork III room 78, Hairpin Loop. [Production reference](../z3_hairpin_loop.png).
- In-game description:
  > You are at a sharp turn on a narrow and steeply sloping path, strewn with boulders of various sizes. The path climbs sharply toward a desolate plain to the southeast. Southwest of here the path winds down to the base of a cliff.

> **Reconstructed ImageGen prompt:** Create Zork III room 78, Hairpin Loop, matching the production reference's narrow dusty path cut into a steep barren mountainside. The path bends sharply around a high fractured rock spur: one branch climbs southeast toward a desolate higher plain, while the other winds southwest down toward the cliff base. Scatter a few fixed boulders along the slope without blocking the walking line. Show the steep drop beside the path and layered pale gray-violet rock, under a cold underground sky glow. First-person view, detailed late-16-bit clustered pixels, native 240×102; keep both route directions and floor contact readable in rows 10–85. No bridge, rails, extra routes, people, loose props, text, UI or border.

#### z3_high_arch.png

- Room: Zork III room 182, High Arch. [Production reference](../z3_high_arch.png).
- In-game description:
  > You are now on one of the tallest arches of the aqueduct, hundreds of feet above a rocky chasm. The immensity of the aqueduct project is apparent from here. Stone supports rise from the rock floor to form massive arches, which traverse the region from north to south. The water-carrying channel here is wide and deep. To the west and far below, you can make out a balcony which must command a wide view of the aqueduct.

> **Reconstructed ImageGen prompt:** Create Zork III room 182, High Arch, matching the production reference's exposed view along the top of an immense aqueduct. From a first-person eye-level view, follow a broad, deep stone water channel as it curves away across the top of the arch; keep the channel dry and the walkway clear. On the left, massive masonry arches and piers descend hundreds of feet to a jagged rocky chasm floor. A small balcony is visible far below to the west. Convey the aqueduct's height and scale with layered rock depth and warm stone against cool cavern shadows. Detailed late-16-bit clustered pixels, native 240×102, key geometry inside rows 10–85. No people, flowing water, extra bridges, props, text, UI or border.

#### z3_high_arch_broken.png

- Room/state: Zork III room 182, High Arch, after the earthquake clears global 66. [Production reference](../z3_high_arch_broken.png).
- In-game state text:
  > The channel ends abruptly to your north where a supporting pillar has crumbled, casting the arch into the chasm.

> **Saved ImageGen prompt:** Edit `z3_high_arch.png`. Zork III High Arch after an earthquake has broken the aqueduct. Keep the camera, cliffs, distant arches, tunnel, lighting and palette. The dry stone channel now ends at a collapsed span between the viewer and the far tunnel. Show the broken masonry in true thickness and perspective on both sides, with the rocky gorge far below in haze. Both parapets break off at the same gap, and the supporting arch beneath it is gone too. Keep the near floor solid and clear. Detailed late-16-bit clustered pixels, restrained edges, no bright outlines. Match the reference's 240x76 framing. No water, people, new bridges, text, UI or border.

#### z3_jewel_unfinished.png

- Room: Zork III room 179, Jewel Room in the past. [Production reference](../z3_jewel_unfinished.png).
- In-game description:
  > You are in a high-ceilinged chamber, in the center of which is a pedestal which is the intended home of the Crown Jewels of the Great Underground Empire: a jewelled knife, a golden ring, and the royal sceptre. The room is, by appearances, unfinished.
  > Through the door you can hear voices which, from their sound, belong to military or police personnel.
- The production art was flipped left to right after generation, so the doorway west sits on the left wall, matching the present-day Jewel Room.

> **Reconstructed ImageGen prompt:** Create Zork III room 179, the unfinished Jewel Room, matching the production reference's broad high-ceilinged chamber cut from warm gray-brown stone. Show rough, partly unfinished masonry and a recessed doorway at the back. Center one low, empty stone pedestal on the floor as the intended display place for the Crown Jewels. Keep the pedestal top bare: the jewelled knife, golden ring and royal sceptre are separate game sprites and must not be painted into the background. Suggest a large vaulted volume without adding decorative exhibits. Detailed late-16-bit clustered pixels, native 240×102, with the pedestal and clear walking floor in rows 10–85. No cage, characters, guards, other props, legible writing, UI or border.

#### z3_key_room.png

- Room: Zork III room 39, Key Room. [Production reference](../z3_key_room.png).
- In-game description:
  > You are between some rock and a dark place. The room is lit dimly from above, revealing a lone, dark path sloping down to the west.
  > To one side of the room is a large manhole cover.
  > The light from above seems to be focused in the center of the room, where a single key is lying in the dust.

> **Reconstructed ImageGen prompt:** Create Zork III room 39, Key Room, matching the production reference's low natural cavern with a rough dirt-and-stone floor. A single shaft of dim overhead light falls onto a dusty patch near the center. The ground slopes away into one dark path to the west, and a large round manhole cover sits off to one side. Leave the lit patch empty for the key sprite drawn separately by the game; do not paint a key. Use a subdued charcoal and brown palette with a restrained warm highlight in the light shaft. Detailed late-16-bit clustered pixels, native 240×102; keep the slope, cover and lit ground readable in rows 10–85. No extra passages, people, objects, writing, UI or border.

#### z3_lake_surface.png

- Room: Zork III room 184, On the Lake. [Production reference](../z3_lake_surface.png).
- In-game description:
  > You are floating on the surface of the lake. The water is ice cold and your ability to survive here for long is very questionable. A swim north puts you at your starting point. Conditions to the east are poor where the lake turns into swamp. The west and south shores are suitable for walking, however.

> **Reconstructed ImageGen prompt:** Create Zork III room 184, On the Lake, matching the production reference's first-person water-level view across a cold underground lake. Fill the foreground and middle distance with gently rippling blue-green water. A low rocky shoreline and wet stone shelves curve around the far side beneath a cavern roof with hanging stalactites; keep the lake broad and open rather than enclosing it like a small pool. Use cool teal reflections and deep slate shadows, with the cave formations legible at handheld scale. Detailed late-16-bit clustered pixels, native 240×102. No swimmer, boat, visible shore path that implies a direction not shown, items, text, UI or border.

#### z3_land_of_shadow_30.png

- Room: Zork III room 30, Land of Shadow. [Production reference](../z3_land_of_shadow_30.png).
- In-game description:
  > You are at the eastern end of a dark, featureless landscape of shallow hills. Paths to the east and southeast reenter the rock.

> **Reconstructed ImageGen prompt:** Create the eastern-end view of Zork III's Land of Shadow, room 30, matching the production reference. Show a dark, featureless underground plain of shallow lavender-gray hills and a fractured stone floor. Two separate dark paths enter the rock on the east and southeast sides, one opening set farther back than the other; do not make either path a built doorway. Keep the foreground broad and empty so the landscape feels quiet and exposed. Use a cold violet-blue cavern palette and dim even light, detailed late-16-bit clustered pixels, native 240×102. No sky, trees, characters, props, extra openings, text, UI or border.

#### z3_land_of_shadow_63.png

- Room: Zork III room 63, Land of Shadow. [Production reference](../z3_land_of_shadow_63.png).
- In-game description:
  > You are near the southern end of the land of shadow. The ground here is soft and spongy, and it becomes quicksand to the south. North and east of here are gentle, rolling hills. A gentle sea breeze wafts over a steeply sloping path to the west.

> **Reconstructed ImageGen prompt:** Create the southern-end view of Zork III's Land of Shadow, room 63, matching the production reference. A soft, dark gray-violet plain with shallow rolling hills stretches north and east. In the foreground the spongy ground slopes toward dangerous wet quicksand to the south, while a narrow steep path descends west toward the distant underground sea, whose cool turquoise edge and cavern cliffs appear along the left. Suggest a light sea breeze with faint atmospheric haze rather than visible wind effects. Detailed late-16-bit clustered pixels, native 240×102; keep the path and soft ground readable. No trees, sky, characters, equipment, props, text, UI or border.

#### z3_land_of_shadow_123.png

- Room: Zork III room 123, Land of Shadow. [Production reference](../z3_land_of_shadow_123.png).
- In-game description:
  > You are in a land of dark shadows and shallow hills, which stretch out in all directions. To the west, the land dips sharply.

> **Reconstructed ImageGen prompt:** Create Zork III room 123 in the Land of Shadow, matching the production reference's open, dark, featureless landscape. Shallow gray-violet hills and cracked rock stretch in every direction beneath an immense cavern ceiling. At the west edge the ground drops sharply over a broken cliff into a deep shadowed cleft; keep that drop readable on the left while preserving the broad rolling land across the center and right. Use cool indigo and lavender stone with dim diffuse cavern light. Detailed late-16-bit clustered pixels, native 240×102. No buildings, paths entering rock, trees, characters, props, text, UI or border.

#### z3_marble_hall.png and z3_marble_hall_prison_open.png

- Room: Zork III room 19, North Corridor. [Production references](../z3_marble_hall.png) and [open-door state](../z3_marble_hall_prison_open.png).
- In-game room description (the default look text):
  > This is a wide east-west corridor which opens onto a northern parapet at its center. You can see flames and smoke as you peer towards the parapet. The corridor turns south at either end, and in the center of the south wall is a heavy wooden door with a small barred window. The door is closed.
- State pairing: the second file is the same room after the cell-door object has been opened. It is a state edit, not a separate room description.

> **Reconstructed ImageGen prompt for `z3_marble_hall.png`:** Create Zork III room 19, North Corridor, matching the production reference's broad gray marble hall. The camera faces north toward a huge central arch opening onto a fiery parapet; show a band of flames and smoke beyond a low stone balustrade. The wide flagstone corridor continues east and west, with side passages turning south at either end. Centered in the south wall is a closed, heavy wooden cell door with a small barred window. Preserve the symmetrical arches, pale gray-green marble, and warm orange light from the flames. Detailed late-16-bit clustered pixels, native 240×102. No extra doors, people, portable objects, legible writing, UI or border.

> **Reconstructed edit prompt for `z3_marble_hall_prison_open.png`:** Edit the exact North Corridor background in `z3_marble_hall.png` for the state after the cell door is opened. Preserve the camera, firelit northern parapet, side arches, stone floor, palette, scale, and every surrounding pixel. Change only the centered wooden cell door: show it swung open to reveal the dim stone prison cell beyond, matching the production reference. Maintain a walkable threshold. Do not add figures or objects through the doorway. Detailed late-16-bit clustered pixels, same native 240×102 dimensions. No text, UI or border.

#### z3_museum_cleft.png

- Room: Zork III room 227, Museum Entrance, present era. [Production reference](../z3_museum_cleft.png).
- In-game description:
  > This is the entrance to the Royal Museum, the finest and grandest in the Great Underground Empire. To the south, down a few steps, is the entrance to the Royal Puzzle and to the east, through a stone door, is the Royal Jewel Collection. A wooden door to the north is open and leads to the Museum of Technology. To the west is a great iron door, rusted shut. To its left, however, is a cleft in the rock providing an exit from the museum.

> **Reconstructed ImageGen prompt:** Create Zork III room 227, the present-era Museum Entrance, matching the production reference's grand but aged stone hall. From the first-person viewpoint, show the central paved floor and the large stone doorway east toward the Jewel Collection. The north wall has an open wooden doorway toward the Museum of Technology; the west side has a monumental rusted iron door with a narrow natural cleft immediately to its left, visibly passable as the museum exit. A few broad shallow steps descend south toward the Royal Puzzle. Use green-gray carved stone, warm gold edge light and a high vaulted ceiling; preserve the distinct exits and connected floor. Detailed late-16-bit clustered pixels, native 240×102. No exhibits, characters, treasure, extra passages, readable signs, text, UI or border.

#### z3_narrow_corridor.png

- Room: Zork III room 159, Narrow Corridor. [Production reference](../z3_narrow_corridor.png).
- In-game description:
  > You are in a narrow north-south corridor. At the south end is a door and at the north end is an east-west corridor. The door is closed.
  > The dungeon master is quietly leaning on his staff here.

> **Reconstructed ImageGen prompt:** Create Zork III room 159, Narrow Corridor, matching the production reference's narrow, symmetrical north-south stone hallway. Pale polished marble walls and a tiled floor converge on a single closed wooden door at the south end; the north end opens into an east-west corridor behind the viewer. Keep the walking strip clear. The Dungeon Master is rendered by the game as a separate character sprite, so leave him and his staff out of the background. Detailed late-16-bit clustered pixels, native 240×102. No extra exits, people, props, lettering, UI or border.

#### z3_puzzle_room.png

- Room: Zork III room 194, Room in a Puzzle. [Production reference](../z3_puzzle_room.png).
- In-game description:
  > You are in a small square room bounded to the north and west with marble walls and to the east and south with sandstone walls.

> **Reconstructed ImageGen prompt:** Create Zork III room 194, Room in a Puzzle, as a small square empty chamber matching the production reference. Make the material boundary clear: cool pale marble forms the north and west walls; warmer ochre sandstone forms the east and south walls. Keep the straight joints and floor tiles simple and legible, with an unobstructed square stone floor and a single eye-level viewpoint. Detailed late-16-bit clustered pixels, native 240×102. No doors, passages, people, furniture, props, symbols, text, UI or border.

#### z3_royal_puzzle_entrance.png

- Rooms: Zork III rooms 84 and 143, Royal Puzzle Entrance. [Production reference](../z3_royal_puzzle_entrance.png).
- In-game description:
  > This is a small square room, in the middle of which is a round hole through which you can discern the floor some ten feet below. The area under the hole is dark, but it appears to be completely enclosed in rock. In any event, it doesn't seem likely that you could climb back up. Exits are west and, up a few steps, north.
  > Lying on the ground is a small note of some kind.
  > In room 143 the note is a separate game object drawn over the background.

> **Reconstructed ImageGen prompt:** Create the shared Royal Puzzle Entrance background for Zork III rooms 84 and 143. Match the production reference's compact square stone chamber: a large round opening occupies the central foreground, showing a dark enclosed shaft with a hint of the floor ten feet below. A short flight of steps rises to the north exit; a west exit opens at floor level. Use distinct warm sandstone blocks, stout side pillars, and a continuous floor around the opening. Leave the floor clear for the note sprite in room 143. Detailed late-16-bit clustered pixels, native 240×102. No ladder, extra exits, people, props, legible writing, UI or border.

#### z3_scenic_vista.png

- Room: Zork III room 124, Scenic Vista. [Production reference](../z3_scenic_vista.png).
- In-game description:
  > You are in a small chamber carved in the rock, with the sole exit to the north. Mounted on one wall is a table labelled "Scenic Vista," whose featureless surface is angled toward you. One might believe that the table was used to indicate points of interest in the view from this spot, like those found in many parks. On the other hand, your surroundings are far from spacious and by no stretch of the imagination could this spot be considered scenic. An indicator above the table reads "I".
  > Mounted on one wall is a flaming torch, which fills the room with a flickering light.

> **Reconstructed ImageGen prompt:** Create Zork III room 124, Scenic Vista, matching the production reference's cramped natural rock chamber. Show a single dark north doorway, a wall-mounted wooden map table angled toward the viewer, and a small indicator frame above it. A wall torch on the right casts flickering warm light over rough ochre and slate rock. The table surface should remain featureless for game-drawn indicator details. Preserve the intentionally unscenic, cramped scale and clear floor. Detailed late-16-bit clustered pixels, native 240×102. No scenic panorama, extra exit, people, other props, readable words, UI or border.

#### z3_technology_unfinished.png

- Room: Zork III room 66, Technology Museum in the past. [Production reference](../z3_technology_unfinished.png).
- In-game description:
  > You are in a large, unfinished room, probably intended to be a part of the Royal Museum.
  > Through the door you can hear voices which, from their sound, belong to military or police personnel.

> **Reconstructed ImageGen prompt:** Create Zork III room 66, the unfinished future Technology Museum as seen in the past, matching the production reference. Show a large, mostly bare stone room under construction: exposed timber scaffolding braces the walls, rough blocks and a few building materials sit at the sides, and the center remains open. Include the simple doorway through which indistinct voices can be heard, but show no people. Warm amber light over unfinished brown stone and timber, detailed late-16-bit clustered pixels, native 240×102. No completed museum exhibits, machinery, furniture, readable writing, text, UI or border.

#### z3_tight_squeeze.png

- Room: Zork III room 40, Tight Squeeze. [Production reference](../z3_tight_squeeze.png).
- In-game description:
  > This is a very low and narrow passage leading east to west.

> **Reconstructed ImageGen prompt:** Create Zork III room 40, Tight Squeeze, matching the production reference's very low natural passage. A cramped tunnel runs horizontally from east to west between rough layered rock walls, with an uneven stone floor and a ceiling so low that a person would have to crawl. Keep the tunnel's two directions visible and the center continuous. Use muted brown-gray limestone with dark creases and only faint cool light from beyond. Detailed late-16-bit clustered pixels, native 240×102. No doors, extra openings, people, objects, text, UI or border.

#### z3_timber_room.png

- Room: Zork III room 15, Timber Room. [Production reference](../z3_timber_room.png).
- In-game description:
  > This is a long and narrow passage, which is cluttered with broken timbers. A wide passage comes from the east and turns at the west end of the room into a very narrow passageway. From the west comes a strong draft.
  > There is a broken timber here.

> **Reconstructed ImageGen prompt:** Create Zork III room 15, Timber Room, matching the production reference's long timber-reinforced mine passage. Repeated heavy wooden posts and beams support the low rock ceiling. A wide east passage reaches the room and turns at the west end into a very narrow opening; suggest a strong draft coming from that west passage with a slight curl of dust, not a visible effect. Broken timber debris is piled along the edges, leaving a readable walkable center; leave one foreground spot clear for the separately rendered broken-timber item. Detailed late-16-bit clustered pixels, native 240×102. No people, tools, additional routes, text, UI or border.

- This background also serves Zork I room 8. Both descriptions specify a long timber passage turning into a very narrow west passage.
> **Revision prompt:** Preserve the timber framing, stone floor and warm lighting of the connected Drafty Room study. Cut a narrow human-height opening under the left part of the rear beam, with the floor continuing through the threshold and turning left behind the rock. Keep the rest of the rear wall solid. Leave loose broken timber to the game sprite.

#### z3_treasury.png

- Room: Zork III room 46, Treasury of Zork. [Production reference](../z3_treasury.png).
- In-game description:
  > This is a large room, richly appointed in a style that bespeaks exquisite taste. To judge from its contents, it is the ultimate storehouse of the wealth of the Great Underground Empire.
  > There are chests containing precious jewels, mountains of zorkmids, rare paintings, ancient statuary, and beguiling curios.
  > On one wall is an annotated map of the Empire, showing the locations of various troves of treasure, and of many superior scenic views.
  > On a desk at the far end of the room are stock certificates representing a controlling interest in FrobozzCo International, the multinational conglomerate and parent company of the Frobozz Magic Boat Co., etc.

> **Reconstructed ImageGen prompt:** Create Zork III room 46, Treasury of Zork, matching the production reference's sumptuous underground treasure chamber. Frame the far end with a monumental stone arch and dark doorway; dress both sides with chests, jewel glints, heaps of zorkmids, rare paintings, ancient statuary, and unusual curios. Put an annotated Empire map on one wall and a desk at the far end with small papers representing stock certificates; keep any writing abstract and illegible. Preserve the broad central flagstone floor and warm treasure-lit stone in late-16-bit clustered pixel art, native 240×102. No people, additional exits, readable text, UI or border.

#### z3_west_shore.png

- Room: Zork III room 140, Western Shore. [Production reference](../z3_west_shore.png).
- In-game description:
  > You are on the western shore of the lake. The ground here is quite hard, but a few sickly reeds manage to grow near the water's edge. The only path leads into the rock to the south.
- The production art was flipped left to right after generation: the water is now on the left and the path south on the right.

> **Reconstructed ImageGen prompt:** Create Zork III room 140, Western Shore, matching the production reference's rocky edge of an underground lake. A hard stone shelf fills the foreground and curves beside still blue-green water on the right. A few weak, sickly reeds grow at the water's edge. At the left, one dark path enters the rock to the south; do not add another shore route. Use cool teal water light against brown-gray cavern stone. Detailed late-16-bit clustered pixels, native 240×102. No boats, people, other plants, props, text, UI or border.

#### z3_ladder_top.png and z3_ladder_bottom.png

- Rooms: Zork III rooms 20, Ladder Top, and 57, Ladder Bottom. [Upper reference](../z3_ladder_top.png) and [lower reference](../z3_ladder_bottom.png).
- In-game descriptions:
  > Room 20: This is a very small room. In the corner is a rickety wooden ladder, leading downward. It might be safe to descend. There is also a staircase leading upward.
  > Room 57: This is a rather wide room. On one side is the bottom of a narrow wooden ladder. To the west and the south are passages leaving the room.

> **Reconstructed ImageGen prompt for `z3_ladder_top.png`:** Create Zork III room 20, Ladder Top, matching the upper view in the production pair. In a very small timber-braced mine room, show a rickety narrow wooden ladder descending through a square opening in the floor. A rough stone staircase rises away along one side. The ladder opening and stair route must not collide; use a consistent timber species, rail thickness and rung spacing that can match the lower-room view. Detailed late-16-bit clustered pixels, native 240×102, with the floor opening clearly visible. No people, tools, extra exits, text, UI or border.

> **Reconstructed ImageGen prompt for `z3_ladder_bottom.png`:** Create Zork III room 57, Ladder Bottom, as the matching reverse view of the same mine ladder. In a wider timber-braced mine chamber, show that exact narrow wooden ladder rising through a square ceiling opening; match the upper asset's wood color, rails, rung width and spacing. Leave clear mine floor around the ladder. Show the two passages leaving to the west and south on separate sides of the room. Detailed late-16-bit clustered pixels, native 240×102. No stairs, extra ladders, people, props, text, UI or border.

#### z3_mine_dead_end.png

- Room: Zork III room 138, Dead End in the mine. [Production reference](../z3_mine_dead_end.png).
- In-game description:
  > You have come to a dead end in the mine.
  > There is a small pile of coal here.

> **Reconstructed ImageGen prompt:** Create Zork III room 138, the mine Dead End, matching the production reference's short timber-supported tunnel that terminates at a solid rough-rock wall. Heavy mine posts and overhead crossbeams frame the enclosure; scattered broken timber and compacted earth line the edges. Preserve the small coal pile at the end as shown in the reference, without making it look like another passage. Warm dim mine light, detailed late-16-bit clustered pixels, native 240×102. No ladder, extra exits, people, tools, writing, UI or border.

#### z3_side_room.png

- Rooms: Zork III rooms 130 and 188, Side Room. [Production reference](../z3_side_room.png).
- In-game description (same in both rooms):
  > You are in a narrow room, lit from above. A flight of steps leads up to the north, and a metal door leads to the east.

> **Reconstructed ImageGen prompt:** Create the shared Zork III Side Room background for rooms 130 and 188, matching the production reference. Show a narrow sandstone room illuminated by one shaft of light from above. A short flight of stone steps rises at the north end; a single heavy closed metal door occupies the east wall. Keep the central stone floor open and the two exits distinct. Detailed late-16-bit clustered pixels, native 240×102. No extra doors, people, furniture, props, text, UI or border.

#### z3_water_slide.png

- Room: Zork III room 163, Water Slide. [Production reference](../z3_water_slide.png).
- In-game description:
  > You are near the northern end of this segment of the aqueduct system. To the south and slightly uphill, the bulk of the aqueduct looms ominously, towering above a gorge. To the north, the water channel drops precipitously and enters a rocky hole. The damp moss and lichen would certainly make that a one-way trip.

> **Reconstructed ImageGen prompt:** Create Zork III room 163, Water Slide, matching the production reference's steep aqueduct channel above a deep rocky gorge. From the northern end, show the water-carrying stone channel sloping down toward a dark natural hole in the rock; the channel's northward drop should look precipitous and one-way. The massive aqueduct rises uphill to the south, with a deep gorge visible beside it. Put damp moss and lichen along the slippery channel edges. Detailed late-16-bit clustered pixels, native 240×102; keep the drop and rock opening clear. No person, watercraft, railings, new routes, text, UI or border.

#### z3_water_slide_broken.png

- Room/state: Zork III room 163, Water Slide, after the earthquake clears global 66. [Production reference](../z3_water_slide_broken.png).
- In-game state text:
  > The southern part of the aqueduct system is inaccessable due to the collapse of one of the water-bearing arches.

> **Saved ImageGen prompt:** Edit `z3_water_slide.png`. Use `z3_high_arch_broken.png` as the reference for the same collapse seen from the other side. Zork III Water Slide after an earthquake has broken the aqueduct. Keep the camera, cliffs, rocky tunnel, moss, lighting and palette. The channel leading uphill and away on the left now ends at a collapsed span, with broken masonry in true thickness and perspective on both sides and the gorge below in haze. Both parapets break off at the same gap, and the supporting arch beneath it is gone too. Keep the near floor and the channel down into the tunnel solid and clear. Detailed late-16-bit clustered pixels, restrained edges, no bright outlines. Match the reference picture's framing and size. No water, people, new bridges, text, UI or border.

#### z3_damp_passage.png

- Room: Zork III room 93, Damp Passage. [Production reference](../z3_damp_passage.png).
- In-game description:
  > This is a particularly damp spot even by dungeon standards. You can see the junction to the west, and two similar passages to the east and northeast. A wide stone channel steeply descends into the room from the south. It is covered with slippery moss and lichen. The channel crosses the room, but the opening where it once continued north is now blocked by rubble.

> **Reconstructed ImageGen prompt:** Create Zork III room 93, Damp Passage, matching the production reference's wet stone aqueduct junction. A broad moss-covered channel descends steeply into the room from the south, crosses the floor, and ends north at a collapsed opening choked with rubble. Keep the west junction and two separate passages to the east and northeast readable around the crossing. Show damp green lichen along the channel and stone edges; the north channel is blocked and no water flows. Detailed late-16-bit clustered pixels, native 240×102. No extra routes, characters, props, writing, UI or border.

#### z3_prison_cell_bronze.png

- Room: Zork III room 204, Prison Cell with the bronze south door. [Production reference](../z3_prison_cell_bronze.png).
- In-game description:
  > You are in a bare prison cell. Its wooden door is securely fastened, and you can see only flames and smoke through its small window. On the south wall is a bronze door which seems to be closed.

> **Reconstructed ImageGen prompt:** Create Zork III room 204, the bare Prison Cell with its south bronze door, matching the production reference. Show a compact orange-brown stone cell from a first-person view, with a heavy closed bronze slab centered on the south wall and a small inset wooden door with a window on the adjoining wall as seen in the reference. Keep the bronze door clearly distinct from the secured wooden cell door; only faint firelight and smoke can be seen through the wooden door's small window. Leave the floor empty. Detailed late-16-bit clustered pixels, native 240×102. No people, extra furnishings, text, UI or border.

#### z3_shadow_cliff.png

- Room: Zork III room 170, Land of Shadow clifftop. [Production reference](../z3_shadow_cliff.png).
- In-game description:
  > You are standing atop a steep cliff, looking west over a vast ocean. Far below, the surf pounds at a sandy beach. To the south and east are rolling hills filled with eerie shadows. A path cut into the face of the cliff descends toward the beach. To the north is a tall stone wall, which ends at the cliff edge. It was obviously built long ago, and directly north is a spot where you could climb over the rubble of the decaying wall.

> **Reconstructed ImageGen prompt:** Create Zork III room 170, the Land of Shadow clifftop, matching the production reference's high western overlook above an underground ocean. Show a narrow switchback path cut into the cliff face, descending to a small sandy beach far below where pale surf hits the shore. Keep the ocean open across the left distance. On the north side, an ancient stone wall ends at the cliff edge and has a low rubble break that can be climbed over; rolling shadowed hills continue to the south and east. Cool violet-blue cavern light, detailed late-16-bit clustered pixels, native 240×102. No people, bridge, extra wall openings, sky, text, UI or border.

#### z3_land_of_shadow_69.png

- Room: Zork III room 69, Land of Shadow. [Production reference](../z3_land_of_shadow_69.png).
- In-game description:
  > You are in a shadowy land of low, rolling hills stretching out to the west and south. The land is bordered to the north by a massive stone wall. Ancient and weathered, the wall has crumbled enough at one point to permit passage.

> **Reconstructed ImageGen prompt:** Create Zork III room 69 in the Land of Shadow, matching the production reference's broad, dusky plain of low rolling hills. A massive ancient stone wall runs across the north edge; at one point it has crumbled into a single passable breach with fallen blocks at its base. The land continues west and south in shallow dark hills. Use cool indigo-violet stone and dim cavern light, keeping the breach obvious and the foreground open. Detailed late-16-bit clustered pixels, native 240×102. No doors, additional breaches, people, trees, props, text, UI or border.

#### z3_south_shore.png

- Room: Zork III room 216, Southern Shore. [Production reference](../z3_south_shore.png).
- In-game description:
  > You are on the south shore of the lake. Rock formations prevent movement to the west and thickening swamp to the east makes the going all but impossible. To the south, where the beach meets a rock formation, you can make out a dark passage sloping steeply upward into the rock.

> **Reconstructed ImageGen prompt:** Create Zork III room 216, Southern Shore, matching the production reference's low first-person view along the underground lake edge. Still teal water fills the right side; a hard stony beach and scattered sickly reeds occupy the foreground. Natural rock formations close off the west, and dense swamp reeds thicken toward the east. At the south, the beach meets a rock face with one dark passage sloping sharply upward into it. Detailed late-16-bit clustered pixels, native 240×102. No boats, people, other paths, signage, text, UI or border.

#### z3_mirror_hall_closed.png and z3_mirror_hall_open.png

- Rooms: Zork III Hallways 169, 113, 54 and 44 when the mirror box stands side-on in the next hallway north; the Guardians in 54 are separate sprites. The open view shows once the panel is opened. [Closed reference](../z3_mirror_hall_closed.png) and [opened-panel reference](../z3_mirror_hall_open.png).
- In-game story pairing, Hallway 54: “A large mirror fills the south side of the hallway.” The channel and compass hole are part of the background; the distant Guardian pair is rendered separately.
- In-game description (closed state):
  > This is a part of the long hallway. The east and west walls are dressed stone. In the center of the hall is a shallow stone channel. In the center of the room the channel widens into a large hole around which is engraved a compass rose.
  > The hallway continues to the south.
  > A large mirror fills the north side of the hallway.
- Open-state pairing: after the mirror panel is opened outward, the north opening reveals Inside Mirror 160; the hinged panel remains attached at the east jamb.

> **Reconstructed ImageGen prompt for `z3_mirror_hall_closed.png`:** Create the shared closed-mirror Zork III Hallway view used in rooms 54 and 169, matching the production reference. Show a blue-gray dressed-stone east-west hallway, viewed toward one large framed mirror that completely fills the far end wall. This is the south-side mirror from the Room 54 approach and the north-side mirror in Room 169. A shallow central floor channel widens around a circular hole bordered by a compass rose. Keep the east and west walls plain and the floor continuous. In room 54, the game adds the distant Guardians as separate sprites, so leave their positions unobstructed. Give the mirror a subtle angled reflection of the adjacent wall rather than a second corridor or the painted Inside Mirror room. Detailed late-16-bit clustered pixels, native 240×102. No people, baked-in Guardians, extra exits, additional mirrors, props, legible writing, UI or border.

> **Reconstructed edit prompt for `z3_mirror_hall_open.png`:** Edit the closed Hallway reference for the state after the mirror panel is opened outward. Preserve the corridor, stone channel, compass hole, lighting, palette, and perspective. Replace the reflective north-end panel with the actual view into Inside Mirror 160: a blue ceiling, mahogany left wall, pine right wall, and red-and-black far wall, with the stone threshold and channel continuing into it. Keep one wooden-backed hinged panel attached at the east jamb, folded flat against the east wall, resting on the floor, with a clear walkable opening. No reflection, second corridor, people, text, UI or border. Match native 240×102 and the same clustered-pixel style.

#### z3_mirror_hall_wood.png

- Rooms: Zork III Hallways 169, 113, 54 and 44 when the mirror box stands end-on (heading 0 or 180) in the next hallway north. [Production reference](../z3_mirror_hall_wood.png).
- In-game description:
  > The north side of the room is divided by a wooden wall into small hallways to the northeast and northwest.
- Edited from `z3_guardian_hallway_v3.png`, with both mirror hall views as references. Only the wall and its two passages come from the generated picture; the rest is the original hallway.

> Edit this exact Zork III hallway background by adding one wooden wall in the middle distance. Copy the source unchanged everywhere else. Preserve the source exposure and palette exactly, including the muted blue-gray stone, the subdued warm gray reflections and the navy shadows. Neither lighten nor darken the scene. Keep all original stone blocks, ceiling beams, floor tiles, channel and foreground compass rose in their exact positions with the same low-contrast texture. Avoid added speckle and high contrast edges.
>
> Looking north, the narrow end of a large freestanding wooden structure divides the corridor into two small hallways leading northwest and northeast. Show a solid rectangular wall facing us square-on, centered, 1.5 times wider than tall. On the native 240×102 grid its corners are (95,27) and (145,60). It spans three fifths of the hall at that depth. Its top almost meets a ceiling beam. The base sits directly on the floor across the channel with a short soft contact shadow. Leave two equally narrow walkable passages, one on each side, with visible strips of stone floor receding into the deep blue shadows between the wood and stone side walls.
>
> Aged brown vertical planks with restrained grain in broad pixel clusters, simple slender dark brown timber framing around the edges. Cool dim ambient light on muted walnut wood. No glowing orange. Plain continuous architectural partition without hardware, straps, hinges, handles, diagonal braces or decoration. No door, crate, sign or picture. Match the original detailed late-16-bit clustered pixel art, same square pixel grid and nearest-neighbor enlargement. Full 40:17 wide frame, all 102 rows, with the wall entirely inside gameplay rows 10–85. No UI, text, people, borders or new lights.

#### z3_narrow_mirror.png

- Rooms: Zork III Narrow Rooms 51, 119, 178 and 221. [East-mirror reference](../z3_narrow_mirror.png); west-mirror views are horizontal flips used by the game.
- In-game descriptions:
  > Room 51: You are in a narrow room, whose west wall is a large mirror. The opposite wall is solid rock. To the north is a large hallway.
  > Room 178: You are in a narrow room, whose east wall is a large mirror. The opposite wall is solid rock. To the north is a large hallway.
  > Room 119: You are in a narrow room, whose east wall is a large mirror. The opposite wall is solid rock. To the north and south are large hallways.
  > Room 221: You are in a narrow room, whose west wall is a large mirror. The opposite wall is solid rock. To the north and south are large hallways.

> **Reconstructed ImageGen prompt:** Create the base Zork III Narrow Room background for rooms 51, 119, 178 and 221, matching the east-mirror production reference. Show a narrow dressed-stone north-south corridor, with one large framed mirror on the east wall and uninterrupted plain rock on the opposite west wall. Keep the center floor open and show the north passage; for rooms 119 and 221, preserve a matching south passage behind the viewer. Do not add a floor compass, relief, symbols, or an opening in the solid wall. The west-mirror versions are generated by exact horizontal flip. Detailed late-16-bit clustered pixels, native 240×102. No statues, people, props, text, UI or border.

#### z3_narrow_mirror_guardians.png

- Rooms: Zork III Narrow Rooms 48 and 151. [East-mirror reference](../z3_narrow_mirror_guardians.png); room 151 uses its horizontal flip.
- In-game descriptions:
  > Room 48: You are in a narrow room, whose east wall is a large mirror. The opposite wall is solid rock. To the east and west are the Guardians of Zork, in perfect symmetry. From here, it's hard to tell which of the two is a reflection!
  > Room 151: You are in a narrow room, whose west wall is a large mirror. The opposite wall is solid rock. To the east and west are the Guardians of Zork, in perfect symmetry. From here, it's hard to tell which of the two is a reflection!

> **Reconstructed ImageGen prompt:** Create the Zork III Narrow Room with Guardian mirror illusion, matching the production reference. Preserve the base corridor: one large mirror on the east wall and plain solid rock opposite. Add one physical armored Guardian of Zork with a bludgeon on a pedestal on the west side, posed to face the mirror; the mirror shows its symmetrical reflection. It must read as one statue plus its reflection, not two independent statues. Keep the walking strip clear. Detailed late-16-bit clustered pixels, native 240×102; room 151 uses the exact horizontal flip with the mirror on the west. No extra statue, symbols, people, props, writing, UI or border.

#### z3_narrow_mirror_guardians_north.png

- Rooms: Zork III Narrow Rooms 58 and 161. [East-mirror reference](../z3_narrow_mirror_guardians_north.png); room 161 uses its horizontal flip.
- In-game descriptions:
  > Room 58: You are in a narrow room, whose east wall is a large mirror. The opposite wall is solid rock. Somewhat to the north, identical stone statues face each other from pedestals on opposite sides of the corridor. The statues represent Guardians of Zork, a military order of ancient lineage. They are portrayed as heavily armored warriors clasping formidable bludgeons.
  > Room 161: You are in a narrow room, whose west wall is a large mirror. The opposite wall is solid rock. Somewhat to the north, identical stone statues face each other from pedestals on opposite sides of the corridor. The statues represent Guardians of Zork, a military order of ancient lineage. They are portrayed as heavily armored warriors clasping formidable bludgeons.

> **Reconstructed ImageGen prompt:** Create the Zork III Narrow Room variant with the paired Guardians positioned to the north, matching the production reference. Keep the corridor's large framed mirror on the east wall and the opposite wall plain rock. Place exactly two matching armored Guardian statues with bludgeons on pedestals at the same distant northward depth, facing one another across the corridor; keep them far enough away to read as a paired group beyond the open central floor. Do not show a mirror reflection of either statue. Detailed late-16-bit clustered pixels, native 240×102; room 161 uses the exact horizontal flip. No other statues, floor compass, people, props, symbols, writing, UI or border.

#### z3_museum_cleft_open.png

- Room: Zork III room 227, present-era Museum Entrance with the eastern stone door open. [Closed reference](../z3_museum_cleft.png) and [open-state reference](../z3_museum_cleft_open.png).
- In-game room description:
  > This is the entrance to the Royal Museum, the finest and grandest in the Great Underground Empire. To the south, down a few steps, is the entrance to the Royal Puzzle and to the east, through a stone door, is the Royal Jewel Collection. A wooden door to the north is open and leads to the Museum of Technology. To the west is a great iron door, rusted shut. To its left, however, is a cleft in the rock providing an exit from the museum.
- State pairing: the open image shows the east stone door open to the Jewel Collection; all other exits match the closed-state room.

- In-game state event: “The door is now open.”

> **Reconstructed edit prompt:** Edit the exact Museum Entrance background in `z3_museum_cleft.png` for the state after its eastern stone door is opened. Preserve the same hall, camera, other doorways, west iron door and rock cleft, north wooden doorway, south steps, paving, lighting and colors. In the eastern stone doorway only, remove the closed slab and reveal the adjoining Jewel Collection beyond; keep the arch and threshold intact. Do not alter the other exits or add artifacts, characters, readable writing, UI or border. Match the production reference's late-16-bit clustered pixels and native 240×102 canvas.

#### z3_prison_cell_closed.png and z3_prison_cell_open.png

- Room: Zork III room 45, Prison Cell. [Closed reference](../z3_prison_cell_closed.png) and [open-cell-door reference](../z3_prison_cell_open.png).
- In-game description (closed state):
  > You are in a featureless prison cell. You can see through the small window in the closed door the parapet, and, behind that, smoke and flames rising from a fiery pit.
- State pairing: the open reference is the same cell after the wooden cell door swings open to the corridor and fire view. The separate bronze door on the south wall stays shut in both states.

> **Reconstructed ImageGen prompt for `z3_prison_cell_closed.png`:** Create Zork III room 45, Prison Cell, matching the production reference. Show a bare orange-brown stone cell from a first-person view. The heavy wooden cell door on the right wall is shut, with a small barred window that reveals only the parapet, smoke and flames beyond. Keep the separate bronze door centered on the south wall closed and bolted, with no furnishings in the cell. Detailed late-16-bit clustered pixels, native 240×102. No people, extra doors, props, writing, UI or border.

> **Reconstructed edit prompt for `z3_prison_cell_open.png`:** Edit the closed Prison Cell reference for the state after the wooden cell door is opened. Keep the bare stone cell, camera, lighting, palette and centered bronze south door unchanged. Swing only the wooden door on the right wall inward/out of the way to expose the adjoining corridor and firelit parapet beyond, matching the production reference. Leave a clear walkable opening and keep the bronze door closed. Do not add the Dungeon Master or any other person, props, text, UI or border; retain the native 240×102 canvas and clustered pixels.

#### z3_great_door.png

- Room: Zork III room 136, Great Door. [Production reference](../z3_great_door.png).
- In-game description:
  > You are in the southern half of a monumental hall. To the east lies a tremendous iron door which appears to be rusted shut.
- The view through the northern arch was recoloured after generation to the Royal Hall's pale marble, so the arch shows the hall it leads to.

> **Reconstructed ImageGen prompt:** Create Zork III room 136, Great Door, matching the production reference's southern half of a monumental underground hall. Use an imposing first-person view through a broad vaulted stone corridor, with a huge closed rusted iron door dominating the east wall at right. Keep the northern archway open as the way onward, and leave a narrow area of rough wall immediately beside the iron door where a natural rock cleft can be revealed in a later game state. Amber light grazes the old masonry; use detailed late-16-bit clustered pixels, native 240×102. No extra doors, furniture, people, props, lettering, UI or border.

#### z3_great_door_cleft.png

- Room/state: Zork III room 136, Great Door, after the earthquake opens the cleft beside the iron door. [Base reference](../z3_great_door.png) and [cleft-state reference](../z3_great_door_cleft.png).
- In-game room description and state message:
  > You are in the southern half of a monumental hall. To the east lies a tremendous iron door which appears to be rusted shut.
  > To the east, next to the great iron door, a cleft opens up, revealing an open area behind!

> **Reconstructed state-edit prompt:** Edit the Great Door scene so a narrow natural cleft has opened in the rock immediately beside the still-shut rusted iron door on the east wall. Through the cleft, reveal a dark open area beyond. Preserve the monumental stone hall, northern arch, floor, iron door, camera, warm lighting and palette from `z3_great_door.png`; alter only the small wall section next to the door. Match the production reference's late-16-bit clustered pixels and native 240×102 canvas. No new doorway elsewhere, no extra exits, characters, props, readable writing, UI or border.

#### z3_parapet.png

- Room: Zork III room 36, Parapet. [Production reference](../z3_parapet.png).
- In-game description:
  > You are standing behind a stone retaining wall which rims a parapet overlooking a fiery pit. It is difficult to see through the smoke and flame which fills the pit, but it seems to be bottomless. The pit itself is circular, about two hundred feet in diameter, and is fashioned of roughly hewn stone. The flames generate considerable heat, so it is rather uncomfortable standing here.
  > There is an object here which looks like a sundial. On it are an indicator arrow surrounding a large button. On the face of the dial are numbers 1 through 8. The indicator points to the number 1.
  > To the south, across a narrow corridor, is a prison cell.

> **Reconstructed ImageGen prompt:** Create Zork III room 36, Parapet, matching the production reference's close view across a circular fiery pit. A low rough-stone retaining wall with evenly spaced stone posts rims the drop; beyond it, thick smoke and towering orange-red flames fill an apparently bottomless cavern. In the foreground, leave a large plain circular stone sundial face integrated into the parapet; the game draws its numbers, indicator arrow and central button separately. The south route toward the prison cell is across a narrow corridor behind the viewpoint. Detailed late-16-bit clustered pixels, native 240×102, with the dial and fiery horizon readable. No people, extra props, written marks on the dial, text, UI or border.

#### z3_crystal_grotto.png

- Room: Zork III room 81, Crystal Grotto. [Production reference](../z3_crystal_grotto.png).
- In-game description:
  > This is a chamber of breathtaking beauty. Mighty stalagmites form crystalline-encrusted rock formations. Phosphorescent mosses, fed by a trickle of water from above, make the crystals glow and sparkle with every color of the rainbow. There is an opening to the west, and a man-made passage heads south.

> **Reconstructed ImageGen prompt:** Create Zork III room 81, Crystal Grotto, matching the production reference's naturally formed cavern of crystal-encrusted stalagmites. Large clusters of faceted crystals grow from rough stone columns and the cave walls, glowing in varied rainbow colors from phosphorescent moss fed by a thin trickle of water from above. Keep one natural opening to the west and one distinct man-made passage to the south; leave a clear stony path between them. Deep teal and violet shadows offset the luminous crystals. Detailed late-16-bit clustered pixels, native 240×102. No people, added crystals that block the path, loose treasure, text, UI or border.

#### z3_east_corridor.png

- Room: Zork III room 43, East Corridor. [Production reference](../z3_east_corridor.png).
- In-game description:
  > This is a hall with polished marble walls. It widens slightly as it turns west at its northern and southern ends.

> **Reconstructed ImageGen prompt:** Create Zork III room 43, East Corridor, matching the production reference's clean polished-marble hall. The corridor runs north-south through the center and widens slightly as it curves west at both ends; show the subtle bends without inventing a cross passage. Use pale gray-white marble walls, square floor tiles, and restrained gold trim with a clear uninterrupted walkable center. Detailed late-16-bit clustered pixels, native 240×102. No doors, furniture, people, props, text, UI or border.

### Background prompts and scene briefs from the scene-art guide

## Inside Mirror · `mirror_room_v2.png`

- In-game story pairing (room 160, Inside Mirror):

  > You are inside a rectangular box of wood whose structure is rather complicated. Four sides and the roof are filled in, and the floor is open.
  >
  > As you face the side opposite the entrance, two short sides of carved and polished wood are to your left and right. The left panel is mahogany, the right pine. The wall you face is red on its left half and black on its right. On the entrance side, the wall is white opposite the red part of the wall it faces, and yellow opposite the black section. The painted walls are at least twice the length of the unpainted ones. The ceiling is painted blue.
  >
  > In the floor is a stone channel about six inches wide and a foot deep. The channel is oriented in a north-south direction. In the exact center of the room the channel widens into a circular depression perhaps two feet wide. Incised in the stone around this area is a compass rose.
  >
  > Running from one short wall to the other at about waist height is a wooden bar, carefully carved and drilled. This bar is pierced in two places. The first hole is in the center of the bar (and thus the center of the room). The second is at the left end of the room (as you face opposite the entrance). Through each hole runs a wooden pole.
  >
  > The pole at the left end of the bar is short, extending about a foot above the bar, and ends in a hand grip. The pole has been dropped into a hole carved in the stone floor.
  >
  > The long pole at the center of the bar extends from the ceiling through the bar to the circular area in the stone channel. This bottom end of the pole has a T-bar a bit less than two feet long attached to it, and on the T-bar is carved an arrow. The arrow and T-bar are pointing west.

> Use case: illustration-story. Pixel art game backdrop, wide centered first-person interior view of a strangely complicated rectangular wooden chamber over a carved stone floor. Four painted wood walls, a red and charcoal section ahead, muted white and ochre nearby, polished contrasting hardwood at both ends, faded blue ceiling if visible. At waist height a wooden crossbar and two vertical poles, one short, one reaching to a dark engraved circular compass rose and stone channel below. Keep crossbar and carved floor near center, chunky readable 16-bit Game Boy Advance pixel art, restrained dusty green shadow and amber light, art cropped to 240 by 76 pixels. View of mechanical room interior, not a diagram. No text, letters, numerals, border, characters, UI or magic effects.

## Flathead Ocean · `flathead_ocean.png`

- In-game story pairing (room 181, Flathead Ocean; ship absent):

  > You are at the shore of an amazing underground sea, the topic of many a legend among adventurers. Few were known to have arrived at this spot, and fewer to return. There is a heavy surf and a breeze is blowing onshore. The land rises steeply to the east and quicksand prevents movement to the south. A thick mist covers the ocean and extends over the hills to the east. A path heads north along the beach.

> Use case: illustration-story. First-person environment backdrop for a handheld Game Boy Advance fantasy adventure in authentic clustered 16-bit pixel art. Compose as a landscape with the key features in the middle horizontal band for a centered 240 by 76 pixel in-game crop. Readable large silhouettes, purposeful chunky pixels, subdued colors, no letters, game interface, framing, watermark, or characters. A windswept beach at the edge of a vast underground ocean. Dark gray wet sand on the foreground right and a rolling shelf of frothy blue-green surf on the left, heavy pale mist concealing the horizon, hints of rising land and layered underground cliffs at the right. Old-school fantasy game mood, cold stormy teal and milk-blue haze, subtle froth and amber dune accents, legible large shapes. No boats, characters, or props in the backdrop.

## Flathead Ocean with Viking Ship · `flathead_ship.png`

- In-game story pairing (room 181, sailor visible state):

  > Passing alongside the shore now is an old boat, reminiscent of an ancient Viking ship. Standing on the prow of the ship is an old and crusty sailor, peering out over the misty ocean.

> Use case: precise-object-edit. Input image is the edit target. Add a single old Viking longship just offshore in the left third of this exact 16-bit pixel-art cavern beach, in profile, with a dark clinker-built hull, small muted russet sail and a tiny indistinct sailor at the prow. The ship should sit against the mist clearly readable in the central horizontal band at a 240 by 76 crop. Preserve existing camera, cave walls, beach, breaking waves, light, subdued cool palette, pixel clustering, and wide aspect ratio. Add no text, interface, lighting effects, or other objects.

## Royal Hall · `z3_royal_hall.png`

- In-game story pairing (room 116, Royal Hall):

  > This is the north end of a large hall with a vaulted ceiling. A long, tiled hallway leads north through a tall arch. Although the purpose of this room is unclear, there is a large rendering of the Royal Seal of Lord Dimwit Flathead carved on the wall.

Zork III room 116, the north end of a large vaulted marble hall. A long tiled hallway continues north through the central arch. Carve a large, recognizable Royal Seal of Lord Dimwit Flathead into the broad wall to the east/right of the arch. Keep the side wall wide enough to hold the full seal, the center path unobstructed, and the warm white marble with pale gray veining consistent with the connected Great Door and Crystal Grotto. No loose seal object, lettering, people, or extra doors.

## Zork III South Corridor · `z3_south_corridor.png`

- In-game story pairing (room 190, South Corridor):

  > You are in an east-west corridor which turns north at its eastern and western ends. The walls are made of the finest marble. Another hall leads south at the center of the corridor.

Room 190 is an open east-west marble corridor with a southbound hall joining at the center. From the south approach, the foreground floor continues into a clear T junction, with the east and west arms visible and bending north at their distant ends. Keep the center open; do not put a wall or island across the intersection, and do not invent a central north doorway. Match `z3_east_corridor.png` in pale lavender marble, gold inlay, pilaster scale and perspective. All thresholds meet the same floor plane.

### Bronze door · `z3_south_corridor_bronze.png`

- In-game story pairing (room 190 while the Parapet has cell 4 in place):

  > In the center of the north wall is a bronze door which is closed.

Edited from `z3_south_corridor.png`, with `z3_prison_cell_bronze.png` as the door reference. Only the door, its surround and its reflection come from the generated picture.

> Edit image 1 in place. Preserve the entire 1440×612 wide Zork III corridor, looking north, at its exact framing. Change only a tiny central section of the distant wall. Inset one closed human-height rectangular bronze door there, seen straight on. Use image 2 only for the central metal door design, with muted aged olive-brown bronze, small orderly rivets and one horizontal crossbar in relief, shaded in the corridor’s cool reflected light.
>
> The existing far wall’s horizontal gold bands are the alignment guides. Fit the door entirely between them. Keep the lower edge of the base molding perfectly straight across the entire wall including beneath the door. This line IS the threshold. The last solid row of door and jambs is native row 45 (bottom edge at y=276 of 612, 45% down the picture). Nothing projects below it. Floor starts at row 46. Door leaf about 12 pixels wide by 21 high on the native 240×102 grid, centered at x=120. Use the existing upper cornice as lintel, meeting slim shallow white-lilac marble jambs with fine gold trim. Allow only a faint broken reflection immediately below on polished marble. No step, platform, opening, glow or handle.
>
> Keep all other pixels unchanged, including pillars, side passages, tile seams, ceiling, lighting and empty left foreground. Match the original detailed late-16-bit clustered pixel art, sixfold nearest-neighbor square pixels, restrained contrast and clean low-noise shading. Game shows rows 10–85 but output the full frame. No people, UI, text, borders or new light sources.

## Zork III mirror Hallways · `z3_mirror_hall_closed.png` / `z3_mirror_hall_open.png`

- In-game story pairing (room 169, Hallway):

  > This is a part of the long hallway. The east and west walls are dressed stone. In the center of the hall is a shallow stone channel. In the center of the room the channel widens into a large hole around which is engraved a compass rose.
  > The hallway continues to the south.
  > A large mirror fills the north side of the hallway.

The scene has two story states selected by Zork III global 107, which tracks whether the panel has been opened by the Beam Room button. The panel is not a Z-machine OPEN object, so its `ATTR_OPEN` flag is not the state source. `z3_mirror_hall_closed.png` shows a large reflective mirror filling the north end wall, with an angled reflection of the dressed-stone side wall. `z3_mirror_hall_open.png` shows the actual Inside Mirror room through the opening: blue ceiling, mahogany left panel, pine right panel and red/black far wall. The single hinged panel stays attached at the east jamb and folds flat against the east wall, wooden back toward the viewer, touching wall and floor. Both states preserve the dressed-stone hallway, shallow channel and foreground compass rose. No loose panel, visible hinges, pocket-door track, or invented corridor beyond the room.

## Land of Shadow · `land_of_shadow.png`

- In-game story pairing (shared base art, rooms 23, 134, and 186):

  **Room 23**
  > You are at the southern end of a shadowy land. The ground here is quite soft, and the area is surrounded by quicksand on most sides. North of here is a terrain of shallow hills.

  **Room 134**
  > You are in a dark and shadowy land. All around you are gentle hills and eerie shadows. Far above, shrouded in mist, you can barely make out the ceiling of the enormous cavern that spans this entire land.

  **Room 186**
  > You are in an ominously dark land of rolling hills. The ground becomes softer to the south.

> Use case: illustration-story. A first-person production background for an atmospheric Game Boy Advance fantasy adventure, 16-bit clustered pixel art. Panorama composed to read at 240 by 76 pixels. Broad readable forms, rich color, fore-, middle-, and background layers. Keep the lower half clear for separate game sprites and omit all people and creatures, text, lettering, HUD, logos, and borders. Land of Shadow, a cold featureless underground landscape of shallow rolling hills on a vast limestone cavern floor. Close fractured slate ground slopes down into a valley with faint layers of dusky lavender and iron blue ridges and a barely visible distant cavern cliff. Foreground cool and unobstructed. Dim natural cold light sufficient to read the scene at handheld size. No people, trees, sky, moon, lights, equipment, or flowing water.

## Dungeon Entrance · `dungeon_entrance.png`

- In-game story pairing (room 105, Dungeon Entrance):

  > You are in a north-south hallway which ends, to the north, at a large wooden door.
  > The corridor continues south.
  > The wooden door has a barred panel in it at about head height. The door itself is closed.

> Use case: illustration-story. Use the reference only for the cold indigo masonry and chunky authentic 16-bit pixel-art rendering. Draw a new first-person panorama for a Game Boy Advance game, looking down a short underground hallway at a massive, fully closed wooden dungeon door with a small square gap covered in iron bars at head height. Show the entire door near the center-left, around x=88 of a 240 pixel frame, as a clear shape in a stepped heavy blue-gray stone arch. Warm antique oak panels with black iron hinges, faint cool bounce light around rim, well-worn flagstones. Narrow shadows on both sides. The barred aperture is empty and black. Put the major details in the central horizontal band and keep the upper right corner quiet to allow for game compass. Wide composition for 240 by 76 visible pixels. No statues, figures, text, HUD, labels, border or logos.

## Junction · `junction.png`

- In-game story pairing (room 217, Junction):

  > You are at the junction of a north-south passage and an east-west passage. To the north, you can make out the bottom of a stairway. The ways to the east and south are relatively cramped, but a wider trail leads to the west.
  > Standing before you is a great rock. Imbedded within it is an Elvish sword.

Style references `stairway.png` and `cavern.png`.

One wide background for the Junction immediately south of the Endless Stair in Zork III, in the same first-person GBA pixel-art world as the references. New room composition. View from the south approach with three CLEAR separate destinations visible: at back center-left the foot of a low rough staircase receding upward to the NORTH (match the cool slate rock and low uneven steps in the first reference), on the east/right a cramped low fissure, and toward the west/left a broader uneven trail receding horizontally into shadow. The south passage is the player's viewpoint. This meeting of passages is a natural rocky fork, with rough broken stone and irregular silhouettes, no formal row of arches. Keep a patch of mostly level bare rocky ground forward and slightly right of screen center, with muted warm gray-brown lighting and sparse broad shadows. That patch is reserved for a separate large boulder sprite and must stay empty. Leave space to see around the eventual boulder and keep all exit thresholds visually legible. No boulder or sword in the image. A few flat floor rocks only along walls. Take the cool charcoal/slate-blue and slate-green stone palette from the stairway, with warmer bronze grazing the bare stone floor as if from the player's lantern. First-person at eye level with a slight downward tilt and a prominent foreground floor. Restrained clustered 16-bit pixel art with deliberate colored edge highlights, large readable planes, no fine noise. Very wide frame composed at about 2.35:1, with all important stairs, exits and the ground plane in the middle 75 percent of the height. Fill the frame. No lettering, HUD, borders, torches, characters, symbols or objects for the player to pick up.

## Aqueduct View · `z3_aqueduct_view.png`

- In-game story pairing (room 75, Aqueduct View):

  > This is a small balcony carved into a near-vertical cliff. To the east, stretching from north to south, stands a monumental aqueduct supported by mighty stone pillars, some of which are starting to crumble from age. You feel a sense of loss and sadness as you ponder this once-proud structure and the failure of the Empire which created this and other engineering marvels. Some stone steps lead up to the northwest.

Zork III room 75. The northwestern exit is a short flight of worn stone steps climbing from the left end of the balcony walkway. Steps join the floor and cliff continuously, with no gap or floating path. Keep the aqueduct and gorge view dominant and preserve the low parapet along the rest of the balcony.

## Royal Museum · `technology_museum.png` and `museum_entrance.png`

Style references `jewel_room.png` and `hall.png`. Both use the following shared prompt.

Create one wide production pixel-art background for Zork III on Game Boy Advance. Match the supplied Jewel Room's ancient Great Underground Empire architecture and coherent late 16-bit art: muted petrol greens and cold blues, old stone, warm ochre edge glints, shaded rock interlocking in deliberate clusters. First-person eye-level camera tilted slightly downward, with a generous well-defined continuous stone floor in foreground to support a movable sprite layered by the game. Composition approximately 2.35:1 with key features within middle 75% height and foreground floor filling at least the bottom third. Game crop is only 240x76, so separate side silhouettes and details. No visible people, lettering, visible torches, captions, UI, borders or foreground props. No golden time machine, throne or chair anywhere, since the game's time machine is rendered separately.

### Technology Museum

- In-game story pairing (rooms 5 and 176, Technology Museum):

  **Room 5**
  > This is a large hall which hosted the technological exhibits of the Great Underground Empire. A door to the south is open.

  **Room 176**
  > This is a large hall which hosted the technological exhibits of the Great Underground Empire. A door to the south is open.
  > A strange grey machine, shaped somewhat like a clothes dryer, is on one side of the room. On the other side of the hall is a powerful-looking black machine, a tight tangle of wires, pipes, and motors.
  > A plaque is mounted near the door. The writing is faded, however, and cannot be made out clearly. The two machines seem to be in bad shape, rusting in many spots.
  > Directly in front of you is a large golden machine, which has a seat with a console in front. On the console is a single button and a dial connected to a three-digit display which reads 948. The machine is suprisingly shiny and shows few signs of age.

Zork III rooms 5 and 176. Face south from inside the Museum of Technology toward its open southern doorway into the Museum Entrance. Show that doorway clearly, with a matching pair of warm-oak leaves standing at either jamb. Through it show the compact entrance hall, reversed from the view in `museum_entrance.png`: the eastern stone doorway is screen-left; the western rusted iron door and narrow cleft are screen-right. The threshold is level, and paving connects continuously into the hall. At the far south end of the entrance hall, show the steps down toward the Royal Puzzle; do not put steps at the doorway. Keep the squat rusty-gray dryer-shaped exhibit on the left and the low black machine with exposed copper pipes, wires and motors on the right. Leave the center floor open for the separately rendered golden time machine. Add the faded unreadable plaque beside the south door. No extra long corridor, extra exhibits, furniture, people, legible writing, or golden machine baked into the background. The old version showed an invented distant arch; `technology_museum_before_south_door_revision.png` is retained in the retired-backgrounds folder for comparison.

### Museum Entrance

- In-game story pairing (room 173, Museum Entrance):

  > This is the entrance to the Royal Museum, the finest and grandest in the Great Underground Empire. To the south, down a few steps, is the entrance to the Royal Puzzle and to the east, through a stone door, is the Royal Jewel Collection. A wooden door to the north is open and leads to the Museum of Technology. To the west is a great iron door, rusted shut. To its left, however, is a cleft in the rock providing an exit from the museum.

The Museum Entrance, a distinct crossing with a clear tiled floor and several marked-by-architecture exits, viewed from the south. Across the lower foreground show a few broad shallow stone steps descending toward the Royal Puzzle; the upper riser joins the room floor, and the steps stay visible inside the 240x76 game crop. Directly ahead north, a wide timber door opens inward, with a glimpse of the side alcoves of a dim cool-toned antique exhibit hall. To the east/right, a heavy stone doorway gives access to the jewel collection; its slab is recessed into the wall and visually subtle enough to work in either open or closed states. Left/west in the far side wall, a much darker recess has a great rusted iron door and a narrow dark natural cleft immediately to its left. Keep the open floor and all thresholds readable. No artifacts or rusted machinery in this room. Keep the south-entry steps identical in the eastern-door-open and eastern-door-closed images; only the eastern doorway state changes.

### Museum Entrance with eastern door open · `museum_entrance_open.png`

- In-game state pairing (room 227, Museum Entrance; east stone door opened):
- State event: “The door is now open.”

  > This is the entrance to the Royal Museum, the finest and grandest in the Great Underground Empire. To the south, down a few steps, is the entrance to the Royal Puzzle and to the east, through a stone door, is the Royal Jewel Collection. A wooden door to the north is open and leads to the Museum of Technology. To the west is a great iron door, rusted shut. To its left, however, is a cleft in the rock providing an exit from the museum.

Edit this exact wide pixel-art Museum Entrance backdrop for its open eastern door state. Keep the same distinct room, camera, foreground paving, south-entry steps, geometry, stone colors, stone arch profiles and all shadows as the closed-door version. Preserve the left rusted metal door and cleft, and preserve the central north doorway and its background corridor. In the RIGHTMOST STONE ARCH ONLY, remove the upright rectangular stone door slab that fills it (the eastern door has swung open out of view). Leave the arch itself unchanged. The opening reveals a small dark cool-blue glimpse of a taller vaulted chamber beyond, with a faint indirect warm bounce near its flagstone threshold. Do not draw a golden machine, chair, set of jewels, cage, people, words, UI, or other new object. Keep the output at the same aspect ratio and continue the precise chunky 16-bit clustered pixel art of the supplied image.

### Water Slide · `z3_water_slide.png`

- In-game story pairing (rooms 163, 203, and 93; dry channel):

  **Room 163, Water Slide**
  > You are near the northern end of this segment of the aqueduct system. To the south and slightly uphill, the bulk of the aqueduct looms ominously, towering above a gorge. To the north, the water channel drops precipitously and enters a rocky hole. The damp moss and lichen would certainly make that a one-way trip.

  **Room 203, Aqueduct**
  > You are in a wide stone channel, part of the water supply system for the Great Underground Empire. The source of water was a waterfall to the south, which has long since dried up. Water flowed along the aqueduct to the north. This region is lit from above, although the source of light is not apparent.

  **Room 93, Damp Passage**
  > This is a particularly damp spot even by dungeon standards. You can see the junction to the west, and two similar passages to the east and northeast. A wide stone channel steeply descends into the room from the south. It is covered with slippery moss and lichen. The channel crosses the room, but the opening where it once continued north is now blocked by rubble.

Zork III room 163 shows the dry channel again. The Aqueduct (203) says the channel "has long since dried up", and the Damp Passage (93) at the bottom shows it dry. The wet redesign `z3_water_slide_v2.png` is kept in `../../docs/art-history/encounter-options/retired-backgrounds/`.

### Story-match edits (Nov 19–20)

- `z3_damp_passage.png`: the channel's northern opening is filled with rubble, which the story says blocks it. The rock is taken from `z3_water_slide.png`; the mossy, damp channel continues from the Water Slide view.
- `z3_prison_cell_bronze.png`: Prison Cell 204. This is `z3_prison_cell_closed` with the far south-wall door recoloured as bronze.
- `z3_shadow_cliff.png`: Land of Shadow 170, looking west over the ocean. A cut switchback descends from the clifftop to the sandy beach far below; the ruined north wall ends at the edge.
- `z3_mirror_hall_open.png` (formerly `z3_mirror_hall_v3.png`): Hallway 169 with the mirror panel moved aside. Its wooden back leans against the east wall, revealing the red/black and blue interior of Inside Mirror 160. The former reflective drafts are in `../../docs/art-history/encounter-options/retired-backgrounds/`.

The Nov 20 art and boat-overlay follow-up was captured in mGBA; see `qa/mgba-room-gallery/capture-results.csv` and `docs/audits/visual-consistency-review.md`.

### Zork III Underwater Lake · `z3_underwater.png`

- In-game story pairing (room 12, Underwater):

  > You are below the surface of the lake. It turns out that the lake is quite shallow and the bottom is only a few feet below you. Considering the frigid temperature of the water, you should probably not plan an extended stay. The lake bottom is sandy and a few hearty plants and algae live there.

> First-person underwater view for Zork III room 12, in the same detailed late-16-bit clustered pixel art as the connected Lake and shore scenes. The upper edge is an uninterrupted rippling turquoise water surface viewed from below, with soft light shafts descending through clear water. Do not show an overhead cave ceiling or rocks across the top. Natural eroded rock banks frame only the left and right edges and slope down into a broad shallow sandy bottom. Sparse aquatic plants and algae attach to the side banks and sand. Keep the central sand open for the separate amulet cue. Match the connected rooms' natural ochre-gray cavern rock, turquoise water, subdued contrast, and pixel cluster scale. No masonry, arch, doorway, tunnel, built structure, collectible, fish, characters, text, UI, border, or caption. Native background 240×102; keep story-relevant features in the visible rows 10–85.

### Engravings Room

- In-game story pairing (room 172, Engravings Room):

  > You are in a room with passages heading southwest and southeast. The north wall is ornately carved, filled with strange runes and writing in an unfamiliar language.

> One first-person Zork III Engravings Room background in the existing 16-bit GBA pixel style. Native 240×102 panorama, major features rows 10–85. The north wall is an extensive solid surface filled with old engraved, weathered ornamental geometric markings that faintly catch the light; no modern readable text. There are openings leaving southwest and southeast seen at the extreme sides. Make an obvious quiet stone corner on screen left at x50–82 where the wall joins the floor about y72–77, for an old man sprite who is huddled on the floor there. Open foreground paving, aged stone in slate and moss, a little amber grazes the tilted carved wall. Camera at eye level, crisp restrained chunky 16-bit clusters. The reference is only art style. No people, furniture, lettering, carved faces, statues, loose props, HUD or effects.

### Cliff Top · `cliff_top.png`

- In-game story pairing (room 109, Cliff):

  > This is a remarkable spot in the dungeon. Perhaps two hundred feet above you is a gaping hole in the earth's surface through which pours bright sunshine! A few seedlings from the world above, nurtured by the sunlight and occasional rains, have grown into giant trees, making this a virtual oasis in the desert of the Underground Empire. To the west is a sheer precipice, dropping nearly fifty feet to jagged rocks below. The way south is barred by a forbidding stone wall, crumbling from age. There is a jagged opening in the wall to the southwest, through which leaks a fine mist. The land to the east looks lifeless and barren.
  > A rope is tied to one of the large trees here and is dangling over the side of the cliff, reaching down to the shelf below.
  > It seems as if somebody has been here recently, as there is some fresh bread lying beneath one of the other trees.

> Create the matching UPSTAIRS view from the top of the EXACT underground cliff shown in the supplied Zork III Cliff Ledge artwork. Preserve that scene's pale fractured gray-beige rock geology, cool charcoal cave shadows, and pale shafts of overhead sunlight. In the story this is a rare oasis within an immense underground cavern. A hole in the cave roof high overhead lets in bright daylight. A few giant trees, with thick roots and sparse green canopies, cluster around that one patch of daylight. Keep the rock, airspace, and sheer drop the dominant visible shapes. On the left, a sharp broken cliff lip falls away to jagged rocks in the same deep chasm as the reference. The player stands on the flat upper stone terrace in the foreground. The right side opens to barren cave terrain. A crumbling stone wall across the back with a small jagged break and faint mist. Place one huge tree on a stable ledge just back from the left precipice. Keep the center-right side of the foreground terrace open around x=128 y=76 of a 240×102 logical canvas, for a separate man sprite and chest. Logical GBA 240×76 game crop inside the 240×102 first-person composition, muted authentic 16-bit pixel clusters with strong ground-plane readability, subtle light shafts chiefly over the rock edge. No outdoor forest vista, sky horizon, people, ropes, portable props, lettering, border, or game UI.

### Cliff Base

- In-game story pairing (room 73, Cliff Base):

  > You are at the base of a steep cliff. Directly above you is a wide ledge and far above that some natural sunlight can be seen. To the northeast is a steeply climbing path and the ground becomes sandy toward the south.

> Draw one companion first-person Cliff Base backdrop for this SAME underground cliff, viewed from the bottom looking toward the steep face. The first image is the rock shelf looking across the gulf, the second is the terrace above. Preserve the rocks' gray beige angular layered geology and the slant of dusty pale sunlight. Near left and center rises a high sheer cliff; a wide jagged stone shelf projects directly above the viewer and casts a shadow, and high above it faint daylight streams from the hole in the cavern roof. A steeply climbing sloped rocky route goes up and away to the right (northeast). At the lower margin the ground turns subtly sandy, suggesting the underground beach to the south. No trees on the ground at the base, just a few hints of roots silhouetted far above at the edge. Wide logical 240×102 crop for 16-bit GBA Zork, readable simple pixel clusters, flat foreground to ground any sprites. No people, rope, chest, water in foreground, logos, or game UI.

## Approved scenery updates · 2026-11-20

The approved scenery is stored in these production assets:

- `z3_great_door.png` (room 136): the monumental hall has the north arch and east rusted iron door described by the story; its focus anchors follow the two openings.
- `z3_land_of_shadow_69.png` (room 69): low western and southern hills meet a massive northern wall with a passable rubble gap. It has its own scene mapping; room 170 continues to use `z3_shadow_cliff.png` for the ocean cliff.
- `z3_south_shore.png` (room 216): the lake shore now includes the dark passage sloping up into the southern rock. Dropped-item anchors remain on the beach.

## Cliff Ledge · `cliff_ledge_upper_shelf.png`

- In-game story pairing (room 218, Cliff Ledge):

  > This is a rock-strewn ledge near the base of a tall cliff. The bottom of the cliff is another fifteen feet below. You have little hope of climbing up the cliff face, but you might be able to scramble down from here (though it's doubtful you could return).
  > A long piece of rope is dangling down from the top of the cliff and is within your reach.
  > A large chest, closed and locked, is lying among the boulders.

The Man on Ledge state uses this alternate background. It preserves the lower foreground shelf for the player and chest, and adds a distinct higher shelf at the cliff edge for the distant man. The upper ledge is part of the background art, not a character-height offset, so the encounter sprite reads as standing on rock rather than pasted onto the cliff face. This state-specific scene is selected only while the man is present.

### Zork III mine scene brief

These scenes follow the story route rather than serving as isolated catalog illustrations. IDs 20 and 57 are the two views joined by the ladder (Ladder Top `down` ↔ Ladder Bottom `up`); ID 138 is the mine dead end south of the bottom. Compare the ladder views together whenever either asset changes.

| Room ID | Asset | Story geometry |
| --- | --- | --- |
| 20 | `z3_ladder_top.png` | Very small upper room, a rickety wooden ladder descends through a floor opening; a staircase rises away. |
| 57 | `z3_ladder_bottom.png` | Wider lower room, the same ladder rises through a ceiling opening; west and south passages leave across the mine floor. |
| 138 | `z3_mine_dead_end.png` | Mine dead end with a small coal pile and no invented exit. |
| 130 / 188 | `z3_side_room.png` | Narrow room lit from above, north steps and east steel door; shared by two story IDs with the same description. |

## Pair acceptance

- The top and bottom use the same timber species/color, rail thickness, rung width and spacing rhythm, and rectangular opening construction.
- From the top the ladder visibly descends into the floor; from below the same ladder rises through the ceiling. Its projected location can shift with viewpoint, but the opening, rails, and direction must describe one continuous structure.
- Keep the ladder opening clear of the stair route and both rooms' walkable floors. The lower view retains readable west/south passages.
- Keep the shared rough mine stone and timber support style in the adjoining dead end without implying it is another ladder room.

These four 240×102 backgrounds were generated as one restrained 16-bit clustered-pixel set. For future edits, use both ladder images as references in the same edit and preserve the geometry above. User-facing placement notes and screenshots are maintained in the Zork III re-audit.

### Zork III mirror-room brief

## Hallway 169 and the Inside Mirror entrance

Hallway 54 uses the closed mirror view with the Guardian pair overlaid at a distant
scale. Hallway 169 shares the dressed-stone walls, floor channel, and compass rose of
plain Hallway 113. Artwork in room 169 follows Zork III global 107, which tracks the panel state. The
panel is not a Z-machine OPEN object, so its `ATTR_OPEN` flag is not reliable here:

- **Closed:** `z3_mirror_hall_closed.png` shows one large reflective mirror filling the
  north end wall. Its angled glass reflection suggests the side wall rather than a
  second corridor or the painted Inside Mirror room.
- **Open outward:** `z3_mirror_hall_open.png` shows the actual Inside Mirror 160 through
  the opening, not a reflection or invented hallway. The single hinged panel remains
  attached at the east jamb and folds flat against the east wall with its wooden back
  visible. It rests on the floor, leaves a clear route, and has no visible hinge hardware.

The opened state is verified in the route transcript: after the Beam Room button is
pressed, global 107 is set, room 169 says the mirror is mounted on a panel which has
been opened outward, and north then enters Inside Mirror 160. In that opening preserve
the blue ceiling, mahogany
left side, pine right side, and red/black far wall from `mirror_room_v2.png`. The corridor
threshold and stone channel continue into the room.

## Narrow Room variants

The story uses several room IDs with the same title but different mirror orientation and Guardian descriptions. Keep one camera and architecture across them; vary only the mirror side and the statues the text describes.

| Room ID | Mirror side | Guardian text | Scene |
| --- | --- | --- | --- |
| 48 | East | One statue and its reflection appear in perfect symmetry | `z3_narrow_mirror_guardians.png` |
| 51 | West | No statues; north hallway | Horizontally flipped `z3_narrow_mirror.png` |
| 58 | East | Two matching statues on pedestals, somewhat to the north | `z3_narrow_mirror_guardians_north.png` |
| 151 | West | One statue and its reflection appear in perfect symmetry | Horizontally flipped `z3_narrow_mirror_guardians.png` |
| 161 | West | Two matching statues on pedestals, somewhat to the north | Horizontally flipped `z3_narrow_mirror_guardians_north.png` |
| 178 | East | No statues; north hallway | `z3_narrow_mirror.png` |
| 119 | East | Opposite solid-rock wall; north and south hallways | `z3_narrow_mirror.png` |
| 221 | West | Opposite solid-rock wall; north and south hallways | Horizontally flipped `z3_narrow_mirror.png` |

## Acceptance rules

- The large framed mirror is on the side named by the room text. West-side scenes are exact horizontal flips of the corresponding east-side art.
- The wall opposite the mirror is continuous plain rock. It has no carved relief, mural, floor compass, opening, or invented symbol.
- In rooms 48 and 151, show one physical Guardian and its mirror image; do not draw two independent statues. In rooms 58 and 161, show the two described statues at matching depth on opposite sides of the northern corridor.
- Keep the corridor open and the statues on their described supports. The repeated Guardian design follows the approved statue sprite/background model in `guardians.png`.
- Focus anchors for the mirror, panel, and described Guardian group remain inside the scene crop and do not cover story text or the walkable center floor.

This set was revised after comparing the exact Release 25 descriptions with the native GBA crop. The earlier background had carved circles opposite the mirror and an unmentioned floor compass; both were removed. Catalog-only previews must issue `look` before taking the screenshot so the text and room artwork belong to the same room. These previews show scene matching; they do not establish that a room is reachable.

### Zork III encounter prompts

### Zork III

#### Dungeon Master · `assets/encounter-options/imagegen-sprites/master.png`

- In-game story pairing, room 1: “The dungeon master is quietly leaning on his staff here.”

> One 48×50 elderly human Dungeon Master, ochre-brown hooded robe, one wooden staff, one plain book tucked under the arm, and a clean white beard. Maintain figure scale and eye-level viewpoint.

Append the human face and proportions paragraph.

#### Old man · `assets/encounter-options/imagegen-sprites/old_man.png`

- In-game story pairing: room 231's object list identifies the Old Man; the prompt's two seated frames show his awake and sleeping states.

> Two 48×36 seated human frames. Left awake, right asleep, wearing the same patched olive cloak. Same frail elderly man, clear head silhouette, same scale and length of gray beard. Keep the same large cloak and lap clusters and preserve the pose scale. On the right let the head slump and close eyes. Keep the 7–8 pixel head and 3–4 pixel visible hands of the standing cast even while seated, with compact connected skin-tone planes.

#### Hooded figure · `assets/encounter-options/imagegen-sprites/hooded.png`

- In-game story pairing: the recurring Hooded Figure (#110), shown standing and kneeling during the player's encounters with it; the story does not give this figure a face or personal name.

> Two isolated human poses, 44×46 standing and 46×36 kneeling. The same figure, same muted slate cloak and face hidden by hood, same one narrow sword held down in both. Keep a 7–8 pixel implied head size, consistent hand size and costume folds between states; use navy recesses and blue-gray rim-light planes. The hood conceals all facial detail, no glowing eye marks.

#### Man at the cliff · `assets/encounter-options/imagegen-sprites/cliff_man.png`

- In-game story pairing, Cliff (room 109): after the player climbs up, the man gives them “a plain wooden staff” and begins examining his valuables.

> One 48×50 weathered human cliff climber in muted chestnut work clothes and a short leather cap, with a single rope coil slung over a shoulder. Rugged boots, slight asymmetry in stance and compact facial hair.

Append the human face and proportions paragraph.

#### Viking sailor · `assets/encounter-options/imagegen-sprites/sailor.png`

- In-game story pairing, Viking Ship (room 181):
  > Passing alongside the shore now is an old boat, reminiscent of an ancient Viking ship. Standing on the prow of the ship is an old and crusty sailor, peering out over the misty ocean.

> **Reconstructed ImageGen prompt:** Create one isolated transparent 48×50 Zork III Viking sailor sprite from the production reference. Show an old, crusty seaman in a weathered blue-gray sailor cap and muted slate seafaring clothes, with a lined face, short gray beard, sturdy boots, and a compact upright stance. Use the shared human construction and late-16-bit pixel style, with warm upper-left highlights and cool sea-gray shadows. Full figure, front three-quarter view, feet on one baseline. No ship, mast, sea, rope, gift, floor, cast shadow, text, UI or border; genuine transparent alpha. The renderer places this figure on the ship's prow while the room story says he peers over the misty ocean.

#### Guardians of Zork

- In-game story pairing, Hallway (room 48): “To the east and west are the Guardians of Zork, in perfect symmetry. From here, it's hard to tell which of the two is a reflection!”

> Two matching carved stone guardians in 40×60 cells, mirrored inward. Each has a small attached plinth, worn angular ancient armor and one raised club. Keep silhouettes, human joint placement, plinth height, club scale and camera angle matched. Style stone with three gray-blue colored planes, sparse chips, no gradients and no metallic sheen.

The Zork III room contains the approved pair, baked into the two alcoves. The review board shows the unscaled source sprites beside the finished room. [Guardians background](../guardians.png) · [Zork III comparison](../../docs/art-history/encounter-options/imagegen-zork-iii.png)

### Man looking down from the cliff

- In-game story pairing, Cliff Ledge (room 218): the player stands below the cliff, with the man on the upper ledge looking down at them in this alternate state.

> Draw one new isolated sprite of the rope-bearing brown-capped man in the first reference. Keep his costume, beard, satchel, shoulder rope, and chunky 16-bit Zork GBA art as the references. For this scene the player is on a shelf well BELOW him and he peers DOWN at them from a higher rocky ledge. Turn the man slightly to screen left toward the lower screen center. Show a clear bent neck and lowered nose, sloped cap angle, upper body pitched a little forward so the eye line visibly descends, with feet braced at uneven legs against the edge. Whole figure. The second image is the lighting and context reference only. Arrange a very distinct simple silhouette, as this becomes 15–18 pixels high in the actual game. Single full-body figure, genuine alpha, no scenery, ledge, text, or duplicated persons.

### Zork III item prompts

#### Zork III sprite prompt crosswalk

This maps every Zork III room-item art entry to its prompt source. Shared links go to literal prompt text consolidated in `shared.md`. “Code-drawn” means the sprite is authored in `src/room_visuals.c`, not missing ImageGen documentation.

| Story object / object ID | Art frame | In-game story text or state | ImageGen prompt source or status |
| --- | --- | --- | --- |
| Torch (#18) | `torch.png` | Room 124: “Mounted on one wall is a flaming torch, which fills the room with a flickering light.” | Shared prompt: [Fixtures and long items](shared.md#fixtures-and-long-items), item 5 |
| Vial (#22) | `vial.png` | Room 22: “The vial contains: A heavy but invisible liquid.” | Shared prompt: [Cliff and museum](shared.md#cliff-and-museum), item 4 |
| Strange key (#13) | `strange_key.png` | Room 39: “The light from above seems to be focused in the center of the room, where a single key is lying in the dust.” | Zork III prompt block below |
| Cloak (#59) | `cloak.png` | Story object/state: the cloak (#59); no separate first-look line is recorded in the room description. | Shared prompt: [Cliff and museum](shared.md#cliff-and-museum), item 3 |
| Pile of assorted valuables (#26) | `new_props.png` → Valuables | Cliff, room 109: the man says he will not need the plain wooden staff and “begins examining his valuables.” | Reconstructed prompt block below; original atlas prompt is not preserved |
| Chest (#65, closed/open) | `chest.png` | Room 218: “A large chest, closed and locked, is lying among the boulders.” | Shared prompt: [Cliff and museum](shared.md#cliff-and-museum), items 1–2 |
| Very ancient book (#77) | `book_white.png` | Room 77: “There is an old book here.” | Shared prompt: [White book](shared.md#white-book) |
| Broken staff (#83) | code sprite | Object/state: broken staff (#83); code-drawn, with no ImageGen prompt. | Code-drawn; no ImageGen prompt applies |
| Golden amulet (#90) / Shiny object (#129) | `z3_amulet.png` | Room 12: “You reach the shiny object. It is a simple golden amulet!” | Reconstructed prompt block below; one art pose serves both story objects |
| Piece of waybread (#99) | `waybread.png` | Room 109: “There is some fresh bread lying beneath one of the other trees.” | Shared prompt: [Tabletop items](shared.md#tabletop-items), item 5 |
| Golden ring (#111) | `z3_golden_ring.png` | Room 179 names “a golden ring” as one of the Crown Jewels intended for the pedestal. | Reconstructed prompt block below |
| Gold machine (#122) | `machine.png` | Room 176: “Directly in front of you is a large golden machine, which has a seat with a console in front.” | [Revised time machine prompt](#revised-time-machine) |
| Brass lantern (#126, off/on) | `lantern.png` | Room 211: “Your old friend, the brass lantern, is at your feet.” | Shared prompt: [Lantern and tools](shared.md#lantern-and-tools), items 1–2 |
| Hood (#148) | code sprite | Object/state: hood (#148); code-drawn, with no separate first-look sentence recorded. | Code-drawn; no ImageGen prompt applies |
| Broken timber (#158) | code sprite | Room 15: “There is a broken timber here.” | Code-drawn; no ImageGen prompt applies |
| Broken lantern (#145) | `broken_lantern.png` | Object/state: the broken lantern (#145). | Shared prompt: [Broken lantern](shared.md#broken-lantern) |
| Water (#164) | `new_props.png` → Water | Room 164: “There is some water here.” | Shared: [Water sprite prompt](shared.md#water-sprite); the atlas reconstruction is also retained below |
| Burned torch (#168) | code sprite | Object/state: burned torch (#168); code-drawn, with no separate first-look sentence recorded. | Code-drawn; no ImageGen prompt applies |
| Warning note (#171) | `green_note.png` | Room 143: “Lying on the ground is a small note of some kind.” | Shared prompt: [Green note](shared.md#green-note) |
| Jewelled knife (#174) | `knife_jewelled.png` | Room 179 names “a jewelled knife” as one of the Crown Jewels intended for the pedestal. | Zork III prompt block below: Jeweled knife |
| Sceptre (#180) | `sceptre.png` | Room 179 names “the royal sceptre” as one of the Crown Jewels intended for the pedestal. | Reconstructed Zork III prompt block below; the shared file preserves the original group-prompt component |
| Oil lamp (#185) | code sprite | Object/state: oil lamp (#185); code-drawn, with no separate first-look sentence recorded. | Code-drawn; no ImageGen prompt applies |
| Great rock (#146, embedded/empty) | `sword_rock.png` | Room 217: “Standing before you is a great rock. Imbedded within it is an Elvish sword.” | [Embedded sword group](#household-items-and-the-embedded-sword) and [rock-removal edit](#rock-after-the-sword-is-removed) |
| Sword (#202) | `sword.png` | Room 217: “Imbedded within it is an Elvish sword.” | Shared prompt: [Lantern and tools](shared.md#lantern-and-tools), item 3 |
| Wooden staff (#213) | `staff.png` | Room 1: “The dungeon master is quietly leaning on his staff here.” Room 109: the man gives the player “a plain wooden staff.” | Shared prompt: [Fixtures and long items](shared.md#fixtures-and-long-items), item 4 |
| Frobozz Magic Grue Repellent (#195) | `repellent.png` | Room 192: “A spray can is in the corner. In large type is the legend ‘Frobozz Magic Grue Repellent.’” | Shared prompt: [Grue repellent](shared.md#grue-repellent) |
#### z3_amulet.png

- Story pairing: Zork III room 12, Underwater. The game first calls it a shiny object, then identifies it on pickup:
  > Something sparkling in the sand catches your eye for a moment.
  > You reach the shiny object. It is a simple golden amulet!

> **Reconstructed ImageGen prompt:** Create one isolated transparent sprite for the simple golden amulet in Zork III. Match the production reference's compact pendant silhouette: a small, plain oval gold medallion with a simple raised center and a modest loop at the top. Use warm golden highlights and deeper bronze shading in clear late-16-bit pixel clusters. Keep the silhouette readable at roughly 16×14 native pixels. One amulet only, no chain, gemstones, ornate lettering, hand, floor, cast shadow, backdrop, text, UI or border; genuine transparent alpha.

#### z3_golden_ring.png

- Story pairing: Zork III room 179, Jewel Room.
  > You are in a high-ceilinged chamber, in the center of which is a pedestal which is the intended home of the Crown Jewels of the Great Underground Empire: a jewelled knife, a golden ring, and the royal sceptre. The room is, by appearances, unfinished.

> **Reconstructed ImageGen prompt:** Create one isolated transparent sprite for the Golden Ring, one of the Crown Jewels in Zork III. Match the production reference's small, plain gold band: a slightly oval ring seen at a shallow downward three-quarter angle, with a clear open center, warm yellow-gold upper edge and deeper bronze inner shadow. Keep the shape simple and legible at roughly 14×10 native pixels. No gemstone, hand, finger, box, pedestal, floor, cast shadow, backdrop, lettering, UI or border; genuine transparent alpha.

#### sceptre.png

- Story pairing: Zork III room 179, Jewel Room; the room description names “the royal sceptre” as one of the Crown Jewels intended for the pedestal.

> **Reconstructed ImageGen prompt:** Create one isolated transparent sprite for the royal sceptre in Zork III. Match the saved group-prompt component and production art: a slim ceremonial gold rod with a tapered shaft, a small flared end carrying a restrained blue-green enamel accent, and a pointed opposite tip. Lay it nearly horizontal in a shallow downward three-quarter view so the silhouette reads at 24×9 native pixels. Use warm gold upper highlights, bronze undersides, and deliberate late-16-bit pixel clusters. One sceptre only; no hand, coffin, pedestal, floor, cast shadow, backdrop, lettering, UI or border. Genuine transparent alpha.

#### new_props.png — Valuables and Water cells

- Story pairing for Valuables: on the Cliff (room 109), after the player climbs the rope:
  > The man removes the last few valuables from the chest and prepares to leave. "You've been a good sport! Here, take this, for whatever good it is! I can't see that I'll be needing one!" He hands you a plain wooden staff from the bottom of the chest and begins examining his valuables.
- Story pairing for Water: the Zork III portable object is named “Water”; the room-item system uses this small pose for a carried or dropped quantity.

> **Reconstructed ImageGen prompt for the Valuables cell:** Create one isolated transparent sprite for a small pile of assorted valuables in Zork III, matching the production reference's compact cell from `new_props.png`. Build a low heap of mixed gold and silver coins, a few small jewelry pieces, colored gemstones and one bright red jewel; keep the silhouette horizontal, crowded, and readable at 19×15 native pixels. Use restrained gold and bronze shine with a few clear gem colors, in deliberate late-16-bit pixel clusters. One pile only. No bag, person, chest, floor, cast shadow, backdrop, readable writing, UI or border.

> **Reconstructed ImageGen prompt for the Water cell:** Create one isolated transparent sprite for a small quantity of Water, matching the production reference's shallow blue puddle shape from `new_props.png`. Use a low, irregular rounded pool with a pale cyan upper highlight and deeper blue-gray underside; keep it compact and legible at 17×8 native pixels. Deliberate late-16-bit pixel clusters. No bottle, container, hand, floor, cast shadow, backdrop, text, UI or border; genuine transparent alpha.

## Household items and the embedded sword

Standalone transparent sprite sheet for a handheld adventure in late 16-bit pixel art. Horizontal strip of five isolated cutouts on one floor plane, with wide transparent gaps. Native GBA view reference: detailed stone, warm lantern lighting, dark copper, soft colored shadows, clear pixel clusters, restrained edges, front three-quarter fixed camera at a slight downward tilt, consistent with a classic 1990s pixel-art adventure. The small art must read at 12-34 actual game pixels. No text, captions, panels, UI, background, subdivisions, characters, and no cast shadows outside the silhouettes. Draw from left to right: (1) at the Junction in Zork III, a wide rough squat slab-like gray-brown boulder, with one old silver Elvish sword embedded almost vertically in the top with its compact brass crossguard and leather grip above the rock; the entire rock and embedded weapon form ONE cutout, sword visible in silhouette, no pedestal; (2) a round dry glass bottle with short neck and small cork, with faint blue water visible through its bottom half; (3) the same glass bottle empty, identical silhouette and cork; (4) a tied, elongated brown lunch sack of worn paper with folded creases, long and low on a table; (5) one tiny closed antique bronze oil lamp, shaped like an elongated teardrop with a pointed spout to its left and curved handle on the right, grounded in three-quarter view. Every cutout should have visible deliberate chunky pixels rather than high-res random texture. Keep all five art silhouettes fully separated and genuinely transparent.

## Rock after the sword is removed

Create one isolated transparent PNG sprite based on the FIRST cutout (the chunky gray-brown boulder with an Elvish sword) in the supplied sheet. Preserve the rock's same flattened irregular silhouette, footprint, broad warm gray top, sunken dark left facets, mottled gray-brown clefts, late 16-bit pixel clusters, and lighting from the upper left. Remove the sword completely, leaving an unobtrusive narrow dark indentation where it was embedded. Draw very nearly the same boulder in the same angle and proportions, as a before/after state on the GBA. The rock alone, centered, nothing else from the source sheet. No floor, text, drop shadow, UI, or backdrop. Real transparent alpha.

## Revised time machine

Style references `assets/jewel_room.png` and `docs/art-history/encounter-options/imagegen-human-lineup.png`. This pose is used through the museum route.

Standalone transparent sprite of Zork III's movable golden time machine for the supplied museum room in a 16-bit fantasy adventure. Follow the described object literally: relatively large surprisingly shiny gold machine, a low open mechanical seat with a simple dark plum cushion, and a distinct squat instrument console directly in FRONT of the seat with one red button, one dark round dial and one recessed small three-digit amber display. This is museum technology built to be pushed as one unit. The seat and console sit together on a compact broad low chassis with two dark-bronze feet or short rollers on the same ground plane. No circular hoop, canopy, throne back, scrolling filigree, central arch, hanging parts or tall outline. Show the front and side, with the console at front-left, the viewer looking slightly down matching the foreground stone floor perspective in the supplied image. The seat has a believable room-facing entry on its nearest side and is visibly accessible. Main forms in warm bronze, tarnished shaded gold and selective bright warm pale gold, colored edges and no hard black outline. Few deliberate large pixel clusters that will survive downscaling to around 45x32 game pixels. No prop except the golden machine, no shine outside the silhouette, no visible readable letters, no floor or cast shadow. Real transparent background.

## Jeweled knife

Asset: `knife_jewelled.png`.

> Use case: illustration-story. Asset type: one isolated in-game item sprite for the Zork trilogy GBA adventure. Create a compact jeweled knife that reads as one of the Crown Jewels: a restrained but unmistakably precious short knife, pale steel blade pointing left, slim gold guard, dark burgundy grip, one clear ruby set in the pommel and tiny jewel accents along the hilt. Slight downward three-quarter view, laid nearly horizontal on its side as if resting on a surface. Match detailed late-16-bit pixel art: deliberate clustered pixels, clear material planes, warm upper-left highlights, cool muted shadows, colored edges, very little black linework. Keep the knife silhouette broad and readable at roughly 24 by 9 native pixels; the subject should fill most of the image. Real transparent alpha. One object only. No blood, hands, floor, cast shadow, backdrop, text, UI, border, extra blades, or decorative aura.

## Strange key

Asset: `strange_key.png`.

> Use case: illustration-story. Asset type: one isolated small Zork III portable item sprite. Draw one visibly STRANGE old key, distinct from an ordinary delicate gold key: dark aged bronze and pewter metal, a narrow shaft with an asymmetrical forked bit, and a small off-center crescent-shaped bow with one broken-looking notch. It should look functional but uncanny, not jeweled or ornate, laid diagonally almost flat in a shallow downward three-quarter view. Match detailed late-16-bit adventure pixel art: deliberate clusters, warm upper-left glints, cool slate shadows, colored edges, very little black linework. Keep a clear small silhouette readable at roughly 14 by 10 native pixels, filling most of the image. Real transparent alpha. One key only. No ring of keys, no lock, hand, floor, cast shadow, glow, text, UI, border, or backdrop.

## Room sprite overlays

These separate transparent assets are layered over Zork III scene backgrounds. The reconstructed prompts below describe the existing production sprites and pair them with the relevant story text or state.

### Moss and lichen · `assets/items/high_arch_moss.png`

- Story pairing: High Arch (room 182) describes the wide, deep water-carrying channel. The adjacent Aqueduct room (203) says, “It is covered with slippery moss and lichen.” The captured High Arch target list names this sprite “Moss and lichen”; its room text has no separate moss sentence.
- The isolated patch is 13×17 pixels and is placed against the High Arch stonework.

> **Reconstructed ImageGen prompt:** Recreate the tiny Zork III aqueduct moss patch from the production reference as one isolated transparent 13×17 pixel sprite. Show a compact vertical clump of damp green moss and small pale lichen tufts, with a few irregular leaves and connected shadow clusters so it reads as growth attached to stone. Use muted olive, deep green and yellow-green highlights, restrained cool shadows, and crisp late-16-bit pixel clusters. No stone wall or channel, pot, soil, water, floor, cast shadow, text, UI or border; genuine transparent alpha.

### Key Room manhole cover · `assets/items/key_room_manhole.png`

- Story pairing, Key Room (room 39):
  > To one side of the room is a large manhole cover.
- When opened, the story says, “The cover is moved a bit to one side, revealing a small hole leading into darkness.” The renderer reuses this sprite in the moved state and draws the dark opening separately.

> **Reconstructed ImageGen prompt:** Recreate the Zork III Key Room manhole cover from the production reference as one isolated transparent 26×11 pixel sprite. Show a low, wide oval iron cover viewed from slightly above, with a dark charcoal rim, subdued brown-gray metal, and a few short concentric grooves across its surface. Keep the oval horizontal, compact, and readable at native size with deliberate late-16-bit pixel clusters. Draw the closed cover only; the game shifts it for the open state and draws the hole separately. No floor, hole, wall, hand, cast shadow, text, UI or border; genuine transparent alpha.

### Technology Museum exhibits in the past · separate sprites

- Story pairing, unfinished Technology Museum (room 66): “You are in a large, unfinished room, probably intended to be a part of the Royal Museum.” The captured room text does not name the exhibits individually. In the later Technology Museum (room 176), the story identifies a strange grey machine shaped like a clothes dryer, a powerful-looking black machine made of wires, pipes and motors, and a faded plaque near the door. The renderer uses these three sprites as overlays in the earlier room.

#### Grey machine · `assets/items/museum_grey_machine.png`

> **Reconstructed ImageGen prompt:** Create one isolated transparent 37×32 pixel Zork III museum exhibit sprite matching the production reference: a squat, rusty-gray machine shaped somewhat like a clothes dryer, with a heavy rounded rectangular cabinet, one large circular front drum and a short dark foot or base. Use tarnished gray-brown metal, muted copper rust, a dark drum opening, and a few broad pixel clusters that remain legible at native size. No room, floor, cast shadow, operator, cables, readable labels, text, UI or border; genuine transparent alpha.

#### Black machine · `assets/items/museum_black_machine.png`

> **Reconstructed ImageGen prompt:** Create one isolated transparent 47×30 pixel Zork III museum exhibit sprite matching the production reference: a low, powerful-looking black machine built from a dense tangle of dark metal motors, short pipes and exposed copper wires. Keep the silhouette horizontal and mechanically crowded, with a few warm copper highlights and slate-blue reflections against near-black machinery. Use deliberate late-16-bit clusters and preserve clear gaps between the major parts at native size. No room, floor, cast shadow, operator, readable labels, text, UI or border; genuine transparent alpha.

#### Faded museum plaque · `assets/items/museum_plaque.png`

> **Reconstructed ImageGen prompt:** Create one isolated transparent 18×10 pixel mounted museum plaque for Zork III, matching the production reference. Show a tiny aged bronze-brown rectangular plate with a narrow raised border, dark tarnish, and several indistinct faded marks that cannot be read. Keep its face compact and front-facing with crisp pixel clusters and no legible letters. No wall, screws beyond tiny attachment dots, cast shadow, UI or border; genuine transparent alpha.

### Room 8 blurred exit · `assets/items/room8_exit.png`

- Story pairing, Room 8 (room 192):
  > The only apparent exit, to the east, seems to be a blur and a loud, whirring sound resounds through the rock.

> **Reconstructed ImageGen prompt:** Recreate the Zork III Room 8 east-exit effect from the production reference as one isolated transparent 49×52 pixel sprite. Show an irregular vertical oval of turbulent gray-blue motion blur, with layered slate, muted teal and pale gray streaks spiraling around a darker center. It should read as a blurred passage or unstable doorway, not a solid portal or object, and remain clear at native size. No doorway frame, wall, floor, person, creature, sound symbols, text, UI or border; genuine transparent alpha.

### Scenic Vista indicator · `assets/items/vista_indicator.png`

- Story pairing, Scenic Vista (room 124): “An indicator above the table reads ‘I’.” It flickers and changes to “II” after time passes; other states read “III” and “IV”.
- The sprite sheet has five 13×9 cells: an unknown marker, then the exact Roman numerals I, II, III and IV. The renderer selects the cell for the current story state.

> **Reconstructed ImageGen prompt:** Recreate the Zork III Scenic Vista indicator strip from the production reference as five separate transparent 13×9 pixel cells, in this exact order: unknown marker, I, II, III, IV. Use small centered amber-gold pixel glyphs with consistent baseline, spacing, height, and brightness on transparent backgrounds. The Roman numerals must be exact and legible at native size; use no extra symbols, words, plaque, room, wall, shadow, UI or border. Keep the cells separate with no overlap and crisp late-16-bit pixel clusters.

### Scenic Vista mounted torch · `assets/items/vista_torch.png`

- Story pairing, Scenic Vista (room 124): “Mounted on one wall is a flaming torch, which fills the room with a flickering light.”
- The room uses a separate 7×19 torch sprite; the prose for the full chamber is paired with `z3_scenic_vista.png` above.

> **Reconstructed ImageGen prompt:** Recreate the tiny Zork III wall-mounted torch sprite from the production reference as one isolated transparent 7×19 pixel cutout. Show a narrow dark bronze wall bracket holding a short upright wooden torch with a small golden-orange flame at the top. Use a few bright amber pixels and deep brown-red shadow clusters, with a clear vertical silhouette at native size. No wall, room, floor, cast shadow, extra flame effects, text, UI or border; genuine transparent alpha.

The grouped item-sheet prompts for objects reused across games are copied into shared.md.

## Museum architecture revision

The connected museum views share door apertures and materials. The game draws the
exhibits and collectible jewels separately. The following mapping supersedes the
older reconstructed prompts for these backgrounds.

| Rooms | Backgrounds and state |
| --- | --- |
| 28 | `z3_museum_entrance_unfinished` has unfinished paving and masonry. |
| 173 | `museum_entrance` has an intact west wall. |
| 227 | `z3_museum_cleft` shows the earthquake cleft beside the iron door. |
| 28, 173, 227 | The closed north door is sampled from `z3_museum_wood_closed`. The open east stone doorway is sampled from `museum_entrance_open` or `z3_museum_cleft_open`. |
| 66, 5, 176 | `z3_technology_unfinished`, `z3_technology_open`, and `z3_technology_later` show the open south doorway. `technology_museum` supplies the closed door. |
| 179, 16, 103 | `z3_jewel_unfinished` and `z3_jewel_museum` show the closed west stone door. `z3_jewel_unfinished_door_open` and `z3_jewel_door_open` supply the retracted-door views. |

### Generation directions

- Entrance, rooms 28/173/227. Preserve the camera, arch positions, thresholds and south steps. Use rough chisel marks and partly dressed paving for the unfinished entrance. Keep the west wall intact until the earthquake cleft appears.
- North wooden door. Edit the entrance view to close the central doorway with two warm oak plank leaves, a center seam and two iron straps. Fill the entire aperture to the apex and curved corners of the existing inner stone arch. Leave only a thin contact shadow, with no distant lights or room visible above the door. Use the technology-side door as the material reference. Fit the generated door to the existing frame.
- Closed-door refinement for rooms 28, 173 and 227. The shared `z3_museum_wood_closed` aperture is updated in place. The open north doorway and the east door state overlays remain unchanged. [Imagegen source and edit record](../../docs/art-history/museum-entrance-door.md).
- Technology, rooms 66/5/176. Preserve the hall and the south doorway in both eras. Show rough stone before completion. Leave the center floor clear for the separately rendered time machine, with the grey exhibit on the left, black exhibit on the right and plaque beside the doorway. Close the south doorway with the same rounded oak leaves.
- Stone door, entrance and jewel sides. Retract the stone slab sideways into the wall. Leave a clear arched gap and continuous threshold with a view into the adjoining room. Remove projecting slabs, hinges and wedges. Preserve the arch, floor and other exits. The unfinished jewel view shows rough stone beyond the opening.

All edits use the existing 240 × 102 backgrounds and their 240 × 76 visible crop.

### Great Door cleft continuity

Zork III room 227 connects west to room 136 after the earthquake. The
Museum Entrance shows the cleft left of the iron door, and the Great Door
shows the reverse approach to its right. The closed and open Great Door
backgrounds share the same iron door and surrounding hall. The museum cleft
also remains identical with the eastern stone door open or closed.

The ImageGen edits used the existing `z3_great_door_cleft` and
`z3_museum_cleft` backgrounds as opposing references. The Great Door prompt
requested a walkable irregular rock opening beside the closed iron door,
matching the museum cleft's height, jagged silhouette and continuous floor.
The museum edit requested the reverse shape with green-gray masonry and warm
light. Both edits preserved the rooms' camera and surrounding architecture.
Selected areas were reduced to native size and blended into the original
backgrounds. The Great Door's closed wall uses the same revised door placement.
For the closed Great Door state, ImageGen filled the cleft on the revised open
view with fitted ochre blocks and aligned mortar courses. That wall section
replaces only the blank right edge; the door and the rest of the hall remain
fixed. See `qa/museum-cleft-review.png` for the mGBA views.

The central arch in both Great Door states leads north to Royal Hall (116).
An ImageGen edit used `z3_royal_hall.png` as the reference for the view through
the arch. It requested warm white veined marble, a continuous tiled floor,
the long gallery, a distant north arch, and the carved seal on the right wall.
Only the arch opening was blended into the two Great Door backgrounds.
Door interiors are composited into fixed frames. The gallery captures for this
revision are checked separately from the source images.

The [mGBA review sheet](../../qa/museum-architecture-review.png) shows the nine
museum rooms from restored checkpoints at the full 240 × 160 screen size.
The controller-route tests and golden trace cover the revised focus order.
