# Zork II ImageGen prompts

Consolidated Zork II prompt text follows. Recovered prompt bodies and reconstructed descriptions are stored in this Markdown catalog.

Shared art direction and reused prompt groups are indexed in [Shared prompts and assets](shared.md).

## Backgrounds

Saved scene prompts, completion edits, item prompts, and reconstructed descriptions are cataloged below.

### Reconstructed scene prompts

The original generation text is not preserved for several production backgrounds. Their **reconstructed prompts** are in the consolidated records below; these were written from the production PNG and bundled story, and are not claimed to be the original generation text.

### Additional production scene files

The following reconstructed prompts document additional existing state art.
- `z2_murky_room.png` — derived from `aquarium_broken.png` by image compositing, not an independent ImageGen background; its Room 237 story text and construction notes are below.

## Item sprites

The 36 cataloged item prompts and the saved blue-label prompt are copied below and paired with game story descriptions or explicit object/state notes. The shared-art crosswalk below pairs reused sprites with their Zork II story text. Later completion edits remain under [Completion and final-edit prompts](#completion-and-final-edit-prompts); shared item prompt bodies are consolidated in [Shared prompts and assets](shared.md).

The item sections below cover the 36 cataloged assets and the separately saved blue label. The shared-art crosswalk maps the remaining Zork II item sprites to their common prompt and story text.

### Shared item sprite story crosswalk

These Zork II items reuse prompt groups consolidated in `shared.md`. Local item prompts are paired in the item sections below. Items with no standalone ImageGen prompt have an explicit state note.

| Story object / object ID | Art frame | In-game story text or state | Shared prompt source |
| --- | --- | --- | --- |
| Dragon statuette (#3) | `statuette.png` | Room 81: “Nestled in the chest is a wrought gold statuette of a dragon.” | [Curios](shared.md#curios), item 3 |
| Matchbook (#23) | `matchbook.png` | Room 23: “There is a matchbook saying ‘Visit ZORK I’ here.” | [Lantern and tools](shared.md#lantern-and-tools), item 5 |
| Wizard’s wand (#24) | `wand.png` | Room 18: “The Wizard of Frobozz is here, eyeing you warily.” The renderer places the wand at his hand; the trophy room also describes old wands on a rack. | [Workshop implements](shared.md#workshop-implements), item 4 |
| Ruby sphere (#29) | `sphere.png` | Room 29: “There is a beautiful red crystal sphere here.” | [Workshop implements](shared.md#workshop-implements), item 1 |
| Clear sphere (#31) | `sphere.png` | Room 31: “There is a clear crystal sphere lying in the sand.” | [Workshop implements](shared.md#workshop-implements), item 1 |
| Blue sphere (#33) | `sphere.png` | Room 59: “In the center of the table sits a blue crystal sphere.” | [Workshop implements](shared.md#workshop-implements), item 1 |
| Black sphere (#36) | `sphere.png` | Room 36: “There is a strange black sphere here.” It can later sit on the black obsidian stand. | [Workshop implements](shared.md#workshop-implements), item 1 |
| Four lettered cakes (#35, #83, #103, #147) | `cake.png` | Tea Room, room 190: the table lists cakes frosted with red, orange, blue, and green letters. | [Tabletop items](shared.md#tabletop-items), item 4 |
| Glass vial (#42) | `vial.png` | Pool Room, room 82: “A stoppered glass flask with a skull-and-crossbones marking is here. The flask is filled with some clear liquid.” | [Cliff and museum](shared.md#cliff-and-museum), item 4 |
| Leaflets (#55, #220) | `leaflet.png` | Story object/state: folded leaflet. The room listing does not supply a separate first-look sentence for these placements. | [Tabletop items](shared.md#tabletop-items), item 3 |
| Rotten chest (#81) | `chest.png` | Dragon’s Lair, room 201: “A rotten old wooden chest is in one corner among the debris.” | [Cliff and museum](shared.md#cliff-and-museum), items 1–2 |
| Ruby, diamond, sapphire, and obsidian stands (#89, #99, #219, #197) | `stand.png` | Workroom, room 94: “In the center of a relatively clear area of the bench are affixed three stands - ruby, sapphire, and diamond - which form a triangle.” Room 197 places a black sphere on the black obsidian stand. | [Workshop implements](shared.md#workshop-implements), items 2–3 |
| China teapot (#107) | `teapot.png` | Room 16, tea table list: “A china teapot.” | [Tabletop items](shared.md#tabletop-items), item 1 |
| Gold key (#127) | `key.png` | The renderer places the key at the unicorn’s mane. Room 26 says: “There is a beautiful unicorn here cropping grass.” | [Workshop implements](shared.md#workshop-implements), item 5 |
| Blue label (#138) | `blue_label.png` | The label is picked up from the hot-air balloon basket; room 169 describes the basket, closed fuel receptacle, and dangling braided wire. The item has no separate first-look sentence in the room description. | Saved prompt copied in the Blue label section below |
| Brass lantern (#149) | `lantern.png` | Room 51: “A strangely familiar brass lantern is lying on the ground.” | [Lantern and tools](shared.md#lantern-and-tools), items 1–2 |
| Zorkmid bills (#179) | `bills.png` | Room 179: “200 neatly stacked zorkmid bills are here.” | [Curios](shared.md#curios), item 5 |
| Newspaper (#181) | `newspaper.png` | Room 16, tea table list: “A newspaper.” | [Tabletop items](shared.md#tabletop-items), item 2 |
| Water (#186, #215) | `new_props.png` → Water | Rooms 186 and 215: “There is some water here.” | [Water sprite](shared.md#water-sprite) |
| Elvish sword (#223) | `sword.png` | Room 51: “A sword of Elvish workmanship is on the ground.” | [Lantern and tools](shared.md#lantern-and-tools), item 3 |

## Encounter sprites

[Shared encounter prompts](shared.md#shared-encounter-prompts) and the [Zork II character and pose directions](#zork-ii-encounter-prompts) are cataloged here, including the princess, sea serpent, dragon, and Cerberus continuity notes.

Historical visual references include the [Zork II encounter board](../../docs/art-history/encounter-options/imagegen-zork-ii.png), [lineup study](../../docs/art-history/encounter-options/imagegen-lineup-ii.png), [dragon study](../../docs/art-history/encounter-options/imagegen-dragon.png), and [robot study](../../docs/art-history/encounter-options/imagegen-robot.png). They provide design context; prompt text is cataloged in this file and `shared.md`.


## Consolidated prompt text

### Background generation and edit prompts

#### z2_crypt.png

- Rooms: 125
- Status: Reconstructed from the production PNG and bundled story; historical prompt not preserved. [Production reference](../z2_crypt.png).
- In-game story description: Crypt
  > The room contains the earthly remains of the mighty Flatheads, twelve somewhat flat heads mounted securely on poles. While the room might be expected to contain funerary urns or other evidence of the ritual practices of the ancient Zorkers, it is empty of all such objects. There is writing carved on the crypt. The only apparent exit is to the north through the door to the anteroom. The door is open.

> **Reconstructed ImageGen prompt:** Illustration-story, Zork II room 125, Crypt. Create one first-person underground crypt in detailed late-16-bit clustered pixel art, muted blue-gray and warm stone-brown palette, restrained colored edges and limited black outlines. Native 240×102; keep key architecture in source rows 10–85. Match the production reference: a low rectangular stone chamber, close side walls, a heavy coffered stone ceiling, broad flagstone floor, and two orderly groups of six somewhat flat carved stone heads mounted on poles along the south wall, divided by a plain central panel with the carved writing kept too small to read. The camera faces south; the open north door to the anteroom is behind the viewer. Preserve the central panel as the concealed south-wall door, shut and inconspicuous in this state. The foreground floor is continuous and empty. No visible light source, loose treasure, characters, portable items, UI, captions or border. Do not add any open passage, furniture or architecture absent from the reference.

#### z2_well_bottom.png

- Rooms: 119 (Circular Room)
- Status: Preserved generation or final edit prompt

- In-game story pairing (bundled story text):

  > This is a damp circular room, whose walls are made of brick and mortar. The roof of this room is not visible, but there appear to be some etchings on the walls. There is a passageway to the west.
  > There is a wooden bucket here, 3 feet in diameter and 3 feet high.

> Use case: illustration-story. One production background for Zork II, matching the references' late 16-bit hand-clustered pixel-art style, restrained colored edges without black ink outlines, atmospheric muted earth and slate tones, first-person camera. Single ultra-wide 2.35:1 scene, reduced to 240x102 in the game. Keep the important shapes between logical rows 10-85 and leave genuinely walkable foreground floor near rows 75-84 for dropped items. Strong readable landmarks at actual handheld scale. Lantern-compatible ambient illumination from the viewer outside frame unless stated otherwise. No HUD, borders, captions, logos, visible carried lamp, characters, creatures, or portable objects: these are drawn separately by the game. Bottom of a deep narrow circular brick-and-mortar WELL, not a grand hall. Camera inside its small round foot chamber. Damp curved brick wall and faint abstract etchings. The roof is lost in darkness above. A WEST opening at left. Leave the round floor center-right empty for a separate three-foot wooden bucket sprite. Glimpse dark shaft walls continuing up at top. Slate brick, damp amber-brown mortar.

#### z2_well_top.png

- Rooms: 8 (Top of Well)
- Status: Preserved generation or final edit prompt

- In-game story pairing (bundled story text):

  > You are at the top of the well. Well done. There are etchings on the side of the well. There is a small crack across the floor at the entrance to a room on the east, but it can be crossed easily.

> Use case: illustration-story. One production background for Zork II, matching the references' late 16-bit hand-clustered pixel-art style, restrained colored edges without black ink outlines, atmospheric muted earth and slate tones, first-person camera. Single ultra-wide 2.35:1 scene, reduced to 240x102 in the game. Keep the important shapes between logical rows 10-85 and leave genuinely walkable foreground floor near rows 75-84 for dropped items. Strong readable landmarks at actual handheld scale. Lantern-compatible ambient illumination from the viewer outside frame unless stated otherwise. No HUD, borders, captions, logos, visible carried lamp, characters, creatures, or portable objects: these are drawn separately by the game. Top landing of the SAME narrow circular brick-and-mortar well. Camera on a compact upper brick landing looking obliquely DOWN into a round open shaft at left-center, brick courses continuing below; faint wall etchings. An EAST doorway at right toward a warm tea room. A SMALL shallow crack runs across that threshold, easily stepped over by a normal human. Walkable foreground stone on both sides, reserve clear near-right landing for items. A stout timber hoist spans the shaft: its two feet rest on the far leftmost and rightmost edges of the stone curb, with a level crossbeam, centered pulley, and rope descending into the opening. Do not show a bucket; the moving bucket is drawn separately.

#### z2_posts.png

- Rooms: 122 (Posts Room)
- Status: Preserved generation or final edit prompt

- In-game story pairing (bundled story text):

  > This is an enormous room, in the center of which are four wooden posts delineating a rectangular area, above which is what appears to be a wooden roof. In fact, all objects in this room appear to be abnormally large. To the east is a passageway. There are large gaping chasms to the west and northwest.

> Use case: illustration-story. One production background for Zork II, matching the references' late 16-bit hand-clustered pixel-art style, restrained colored edges without black ink outlines, atmospheric muted earth and slate tones, first-person camera. Single ultra-wide 2.35:1 scene, reduced to 240x102 in the game. Keep the important shapes between logical rows 10-85 and leave genuinely walkable foreground floor near rows 75-84 for dropped items. Strong readable landmarks at actual handheld scale. Lantern-compatible ambient illumination from the viewer outside frame unless stated otherwise. No HUD, borders, captions, logos, visible carried lamp, characters, creatures, or portable objects: these are drawn separately by the game. Shrunken first-person view UNDER the exact greenish oak oblong tea table in the style reference. Its FOUR enormous squared wooden legs now resemble tall wooden posts, the underside of the table forms a vast dark wooden ceiling, all furniture gigantic. The stone floor's normal cracks now form deep gaping narrow chasms toward WEST and NORTHWEST at left. At right a small mousehole in the masonry has become a walkable eastern tunnel. No normal-size table, chairs or household objects.

#### z2_closet.png

- Rooms: 54 (Dingy Closet) and 106 (Cage state)
- Status: Preserved generation or final edit prompt

- In-game story pairing (bundled story text):

  > Room 54: This is a dingy closet adjacent to a larger room to the north. Chiselled into a wall are these words:
  >
  >      Protected by
  >        FROBOZZ
  >  Magic Alarm Company
  >   (Hello, footpad!)
  >
  > There doesn't seem to be any footpad here, however.
  > There is a beautiful red crystal sphere here.
  >
  > Room 106: You are trapped inside a solid steel cage.

> Use case: illustration-story. One production background for Zork II, matching the references' late 16-bit hand-clustered pixel-art style, restrained colored edges without black ink outlines, atmospheric muted earth and slate tones, first-person camera. Single ultra-wide 2.35:1 scene, reduced to 240x102 in the game. Keep the important shapes between logical rows 10-85 and leave genuinely walkable foreground floor near rows 75-84 for dropped items. Strong readable landmarks at actual handheld scale. Lantern-compatible ambient illumination from the viewer outside frame unless stated otherwise. No HUD, borders, captions, logos, visible carried lamp, characters, creatures, or portable objects: these are drawn separately by the game. Dingy tiny brick storage closet adjoining an abandoned mechanical machine room. A single doorway leading SOUTH on the left rear, a scuffed low stone pedestal at right for a separate red crystal sphere. Plain unadorned low masonry ceiling and close-set walls. Keep a broad empty flat floor for a robust robot and a steel trap cage to be drawn by the game, centered around x=130. No robot, sphere or cage in this clean base scene.

#### z2_narrow_tunnel.png

- Rooms: 168
- Status: Reconstructed from the production PNG and bundled story; historical prompt not preserved. [Production reference](../z2_narrow_tunnel.png).
- In-game story description: Narrow Tunnel
You are standing at the southern end of a narrow tunnel where it opens into a wide cavern. The cavern is dimly illuminated by phosphorescent mosses clinging to its high ceiling. A deep ravine winds through the cavern, with a small stream at the bottom. The walls of the ravine are steep and crumbly. A foot bridge crosses the ravine to the south.

> **Reconstructed ImageGen prompt:** Illustration-story, Zork II room 168, Narrow Tunnel. Create a first-person view from the mouth of a narrow natural tunnel opening onto a much wider underground cavern. Match the production reference's broad limestone arch framing a winding ravine, moss-lit cavern roof, small stream far below, steep crumbly ravine walls, and a narrow crossing bridge visible in the middle distance. The route from the viewer emerges onto a stable rock shelf; show the ravine as a deep drop rather than a walkable floor. Dim teal-green phosphorescent moss supplies the cavern's distant light. Detailed late-16-bit clustered pixels, colored stone edges, subdued slate/earth palette, restrained black outlines. Native 240×102, important forms in rows 10–85. No outdoor sky, extra bridges or ledges, people, creatures, portable objects, text, UI or border.

#### z2_foot_bridge.png

- Rooms: 21
- Status: Reconstructed from the production PNG and bundled story; historical prompt not preserved. [Production reference](../z2_foot_bridge.png).
- In-game story description: Foot Bridge
You are standing on a crude but sturdy wooden foot bridge crossing a deep ravine. The path runs north and south from here.

> **Reconstructed ImageGen prompt:** Illustration-story, Zork II room 21, Foot Bridge. Match the production reference: a crude but sturdy narrow timber footbridge seen from its south end, its deck running straight away from the viewer toward a dark tunnel at the north end. Wooden side rails and repeated upright supports follow the ravine edges; the bridge is visibly supported above a deep rocky gorge with a stream below. The deck joins the near landing continuously and the far landing at the tunnel, with no gap or floating structure. First-person eye-level camera centered on the north–south path. Detailed late-16-bit clustered pixel art, subdued moss green, slate rock and weathered brown timber; native 240×102, keep bridge, both landings and approach in visible rows 10–85. No extra paths, stairs, people, carried lamp, objects, text, UI or border.

#### z2_shallow_ford.png

- Rooms: 53
- Status: Reconstructed from the production PNG and bundled story; historical prompt not preserved. [Production reference](../z2_shallow_ford.png).
- In-game story description: Shallow Ford
You are at the southern edge of a great cavern. To the south across a shallow ford is a dark tunnel which looks like it was once enlarged and smoothed. To the north a narrow path winds among stalagmites. Dim light illuminates the cavern.

> **Reconstructed ImageGen prompt:** Illustration-story, Zork II room 53, Shallow Ford. Create the southern edge of a large underground cavern. Match the production reference's broad rock chamber, shallow stream crossing across the foreground/middle, a dark smoothed tunnel on the far bank to the south, and a narrow northbound path winding between stalagmites. Keep water shallow enough to wade and make the north path and south tunnel visibly distinct; all routes meet the rocky floor without a ledge or drop. Dim cave illumination, with moss-like cool highlights and warm brown stone. First-person view, detailed late-16-bit clustered pixels, restrained outlines, native 240×102 and important access geometry in rows 10–85. No forest, sky, deep lake, extra exits, people, objects, text, UI or border.

#### z2_dark_tunnel.png

- Rooms: 158
- Status: Reconstructed from the production PNG and bundled story; historical prompt not preserved. [Production reference](../z2_dark_tunnel.png).
- In-game story description: Dark Tunnel
This is a dark tunnel with dim light to the northeast. The tunnel is smooth but dusty and filled with twigs and leaves, debris which becomes deeper as the tunnel branches into a wide corridor leading southwest and a narrower one leading southeast.

> **Reconstructed ImageGen prompt:** Illustration-story, Zork II room 158, Dark Tunnel. Match the production image: a low, smoothly worked but dusty underground passage with a wide branch receding toward the southwest/left and a narrower branch bending away toward the southeast/right. The branches divide naturally at the middle distance; show dry leaves and twigs gathered along the floor, deeper in the branching corridor, while leaving a readable walking strip. A faint cool glow from the northeast is the only visible light cue; farther recesses remain dark. First-person camera at the junction, low rock ceiling and continuous dusty floor through both openings. Late-16-bit clustered pixel art, subdued brown-gray stone and muted blue shadow, native 240×102 with entrances and floor in rows 10–85. No extra tunnel, door, stairs, characters, props, text, UI or border.

#### z2_garden_north.png

- Rooms: 234
- Status: Reconstructed from the production PNG and bundled story; historical prompt not preserved. [Production reference](../z2_garden_north.png).
- In-game story description: North End of Garden
This is the northern end of a formal garden. Hedges hide the cavern walls, and if you don't look up, the illusion is of a cloudy day outside. The light comes from a large growth of glowing mosses on the roof of the cave. A break in the hedge is almost overgrown to the north. A carefully manicured path leads south. In the center of a rosebed is a small open structure, painted white. It appears to be a gazebo.

> **Reconstructed ImageGen prompt:** Illustration-story, Zork II room 234, North End of Garden. Recreate the production composition as a formal garden hidden inside a cavern: carefully clipped tall hedges conceal the cave walls, a pale gravel path leads from the foreground through a break in the hedge at the far north and continues south past a central rosebed, and a small white open-sided gazebo stands in that bed. Pink roses border the path. Above, suggest cloudy daylight as an illusion beneath the cavern roof, with a high growth of glowing moss providing the actual dim light; no open outdoor sky. First-person camera centered on the path, eye-level. Preserve clear walkable gravel continuously to and through the northern hedge gap. Late-16-bit clustered pixels, rich hedge greens, soft rose pinks and subdued cave tones, native 240×102, key path/gap/gazebo in rows 10–85. No table contents, people, portable items, extra paths, text, UI or border.

#### z2_gazebo.png

- Rooms: 16
- Status: Reconstructed from the production PNG and bundled story; historical prompt not preserved. [Production reference](../z2_gazebo.png).
- In-game story description: Gazebo
This is a gazebo in the midst of a formal garden. It is cool and restful here. A tea table adorns the center of the gazebo.
Sitting on the table is:
  A china teapot
  A place mat
  A newspaper
  A letter opener
  A matchbook

> **Reconstructed ImageGen prompt:** Illustration-story, Zork II room 16, Gazebo. Create the interior of the small white open-sided gazebo in the formal garden. Match the production image's light painted posts and arches, delicate latticework and carved trim, low balustrade, flowering rose vines, and view through the arches toward dim green cavern garden. A modest round tea table stands at the center, as a fixed room furnishing; leave its tabletop available for separate teapot, place mat, newspaper, letter opener and matchbook sprites. Preserve visible plank floor around and in front of the table for dropped items. First-person eye-level camera, no walls enclosing the gazebo. Detailed late-16-bit clustered pixels, cream paint, warm wood floor, rose pink and hedge green, native 240×102 with scene details in rows 10–85. No extra furniture, people, additional exits, text, UI or border.

#### z2_stream_path.png

- Rooms: 212
- Status: Preserved generation or final edit prompt
- In-game story description: Path Near Stream
The path follows the south edge of a deep ravine and heads northeast. A tunnel heads southwest, narrowing to a rather tight crawl. A faint whirring sound can be heard in that direction. On the east is a ruined archway choked with vegetation.

> Use case: precise-object-edit. Change ONLY the SMALL dark crawlway at the far RIGHT of this Zork II ravine-path image. It is currently an implausibly tiny animal hole. Enlarge it into a HUMAN CRAWLWAY: approximately THREE FEET HIGH and THREE FEET WIDE, half the clear height of the large six-foot human tunnel in the middle, and large enough for an adult on hands and knees with a backpack. It must be visibly LARGER than the current hole, about 26 pixels wide and 20 pixels high in the final 240x102 composition. Its floor must be FLUSH with the adjacent main path, with a continuous dirt strip leading into its interior. No raised sill, no trench or drop into it. Keep a rough rock lintel and low natural ceiling. Leave the large central passage, right ruined arch, stream far below at left, camera, continuous path, geology, colors, light and 16-bit clustered pixels unchanged. The whole setting remains UNDERGROUND, no sky or forest. No people, props or UI.

#### z2_pearl_room.png

- Rooms: 38
- Status: Reconstructed from the production PNG and bundled story; historical prompt not preserved. [Production reference](../z2_pearl_room.png).
- In-game story description: Pearl Room
This is a former broom closet. The exits are to the east and west.
There is a pearl necklace here with hundreds of large pearls.

> **Reconstructed ImageGen prompt:** Illustration-story, Zork II room 38, Pearl Room. Depict a tiny former broom closet of plain fitted stone, matching the production reference: close low masonry ceiling, simple block walls, and a broad empty flagstone floor. Two ordinary adult-sized arched openings face one another at left and right, representing the west and east exits; both meet the same continuous floor with no raised sill. Keep the room undecorated and leave the center floor empty for the separate pearl-necklace sprite. First-person eye-level camera, cramped symmetrical composition, detailed late-16-bit clustered pixels, muted warm gray-brown stone and restrained colored edges. Native 240×102, keep both openings and floor visible in rows 10–85. No broom, furnishings, extra doors, characters, text, UI or border.

#### z2_pool.png

- Rooms: 82
- Status: Reconstructed edit recipe; native PNG is authoritative.
- In-game story description: Pool Room
This is a large room, one half of which is depressed. Salty water flows from a large leak in the ceiling. The only exit is to the west.
The leak has submerged the depressed area in a pool of tears. There is a hazy something at the deepest part of the pool.
A stoppered glass flask with a skull-and-crossbones marking is here. The flask is filled with some clear liquid.

> Edit the dry-basin view: fill its depression with shallow blue-green salt water. Preserve the ceiling leak, western exit, camera, walls and floor. No window, candy, cake, flask or props.

#### z2_low_room.png

- Rooms: 187
- Status: Reconstructed from the production PNG and bundled story; historical prompt not preserved. [Production reference](../z2_low_room.png).
- In-game story description: Low Room
You are in a circular room with a low ceiling. There are exits to the east and southeast.
There is a robot here.
There is a green piece of paper here.

> **Reconstructed ImageGen prompt:** Illustration-story, Zork II room 187, Low Room. Match the production reference: a compact round underground chamber with a conspicuously low curved stone ceiling, close-set block walls and a broad level flagstone floor. Show exactly two arched exits on the right half of the view, one in the far wall and one turning through the right wall, for the east and southeast routes; each passage meets the floor continuously and has ordinary adult clearance. Keep the center and near floor clear for the separately drawn robot, paper and dropped items. First-person camera, warm dim lantern-compatible light, late-16-bit clustered pixels, muted earth stone. Native 240×102, architecture in rows 10–85. No stairs, furniture, extra openings, people, robot, paper, text, UI or border.

#### z2_cobweb_corridor.png

- Rooms: 206
- Status: Preserved generation or final edit prompt
- In-game story description: Cobwebby Corridor
A winding corridor is filled with cobwebs. Some are broken and the dust on the floor is disturbed. The trend of the twists and turns is northeast to southwest. On the north side of one twist, high up, is a narrow crack.
There is a coil of black, braided string here.

> Use case: precise-object-edit. Repair the architecture of this exact 240x102-style Zork II COBWEBBY CORRIDOR. Keep the same winding underground masonry corridor, subdued lantern palette, eye-level camera and clustered 16-bit style. The story describes ONE winding corridor trending northeast/southwest, with cobwebs, disturbed floor dust, and a NARROW CRACK high up on the north side of one twist. The large LEFT arched opening must extend ALL THE WAY DOWN to the continuous corridor floor: REMOVE all solid masonry below its opening. Draw the existing dusty paving continuously from the foreground through the left arch and into its passage, at the same floor level, with a visible floor strip inside the arch. No raised sill, solid wall beneath the doorway, inaccessible platform or floating path. The SMALLER upper arch just to its right is wrongly a door: replace that entire small elevated arch with a very thin irregular vertical ROCK CRACK, clearly too narrow to be a human entrance, as specified by the story. The main corridor turns away to the right on the same continuous floor. Do not add more doors or stairs. No people, portable objects, text, UI or borders.

#### z2_guarded_room.png

- Rooms: 28
- Status: Reconstructed from the production PNG and bundled story; historical prompt not preserved. [Production reference](../z2_guarded_room.png).
- In-game story description: Guarded Room
This room is cobwebby and musty, but tracks in the dust show that it has seen visitors recently. At the south end of the room is a stained and battered (but very strong-looking) door. To the north, a corridor exits.
Imbedded in the door is a nasty-looking lizard head, with sharp teeth and beady eyes. The lizard is sniffing at you.

> **Reconstructed ImageGen prompt:** Illustration-story, Zork II room 28, Guarded Room. Recreate the production layout: a musty gray-green masonry chamber, dusty continuous stone floor with a few disturbed tracks, a clear adult-sized corridor arch at the north/left, and one strong stained oak door at the south end, centered in the far wall. The door is battered but structurally sound, with dark vertical planks and plain iron bands; leave its central round inset unobstructed for the separately rendered living lizard head. The corridor threshold meets the chamber floor with no step or wall beneath the opening. First-person eye-level camera, subdued lantern light, cobweb hints in upper corners, detailed late-16-bit clustered pixels. Native 240×102, important route and door in rows 10–85. No other doors, characters, props, text, UI or border.

#### z2_topiary.png

- Rooms: 218
- Status: Reconstructed from the production PNG and bundled story; historical prompt not preserved. [Production reference](../z2_topiary.png).
- In-game story description: Topiary
This is the southern end of a formal garden. Hedges hide the cavern walls and mosses provide dim illumination. Fantastically shaped hedges and bushes are arrayed with geometric precision. They have not recently been clipped, but you can discern creatures in the shapes of the bushes: There is a dragon, a unicorn, a great serpent, a huge misshapen dog, and several human figures. On the west side of the garden the path leads through a rose arbor into a tunnel.

> **Reconstructed ImageGen prompt:** Illustration-story, Zork II room 218, Topiary, south end of the formal garden. Match the production reference: an underground garden framed by a high canopy of glowing moss, with geometric clipped hedges and flower beds lining a central pale gravel path. Shape the bushes into recognizable but clearly leafy topiary forms: dragon, unicorn, long serpent, huge misshapen dog and several human silhouettes. At the west/left, a rose-covered arbor frames the tunnel entrance; keep its path open and flush with the garden path. The main path continues toward the north through a hedge opening. First-person eye-level camera, no outdoor sky, subdued green cave light and pink roses, detailed late-16-bit clustered pixel art. Native 240×102; keep the path, arbor and exits in rows 10–85. No living creatures or people, extra exits, loose props, text, UI or border.

#### z2_formal_garden.png

- Rooms: 157
- Status: Reconstructed from the production PNG and bundled story; historical prompt not preserved. The installed PNG includes an approved unicorn-shaped hedge in the side bed. [Production reference](../z2_formal_garden.png).
- In-game story description: Formal Garden
This is the middle part of a formal garden. Hedges hide the cavern walls and a dim illumination comes from mosses far above. The path is of small crushed white stones. It winds among bushes and flower beds from south to north. To the north a small structure can be seen. To the south are peculiarly shaped bushes. There is a small gap in the hedges to the west.
A strange little man in a long cloak appears suddenly in the room. He is wearing a high pointed hat embroidered with astrological signs. He has a long, stringy, and unkempt beard.
He mutters something (muffled by his beard) and disappears as suddenly as he came.

> **Reconstructed ImageGen prompt:** Illustration-story, Zork II room 157, Formal Garden. Match the production reference's underground garden and first-person camera: a pale crushed-stone path winds from the south foreground to the north through clipped green hedges and small pink flower beds; a small white gazebo is visible at the far end. Peculiarly shaped bushes occupy the south end, with one small unicorn-shaped hedge in the side bed. Leave a narrow west gap between hedges as the west exit. The cavern walls stay hidden behind foliage, while high moss gives dim green light and a cloudy ceiling illusion; do not show an outdoor sky. Keep the winding path continuous and unobstructed. Detailed late-16-bit clustered pixels, native 240×102, path and openings in rows 10–85. The strange little cloaked man is a separate temporary character sprite, not painted into the background. No extra exits, furniture, loose items, readable lettering, UI or border.

#### z2_mist_red_dark.png

- Room/state: Zork II room 224, Room of Red Mist; dark-view state selected when the printed description says the view is only darkness. [Production reference](../z2_mist_red_dark.png).
- In-game story description: Room of Red Mist, normal and dark-view suffixes
  > You are inside a huge crystalline sphere filled with thin red mist. The mist becomes blue to the west. You strain to look out through the mist... You see a small room with a sign on the wall, but it is too blurry to read.
  >
  > Dark-view state: “You see only darkness.”

> **Reconstructed ImageGen prompt:** Precise state illustration for Zork II room 224, viewed from inside the huge clear crystalline sphere. Recreate the existing dark-view reference: dense red mist fills almost the entire view as a deep crimson cloud, with an irregular translucent magenta-violet rim, a small cool blue glow at the far left where the mist changes westward, and only a faint trace of the sphere's lower edge near the bottom. This state follows the in-game line “You see only darkness,” so the room and its wall sign must not be visible through the mist. Keep the composition abstract and enclosed, not an outdoor red sky. Detailed clustered pixels, dark red/black center and restrained luminous edges, native 240×102. No labels, lettering, characters, objects, UI or border.

#### z2_quarters_clouds.png

- Room/state: Zork II room 69, Wizard's Quarters, cloud-stuffs appearance. The room's north exit leads to Aquarium Room 233. [Production reference](../z2_quarters_clouds.png).
- In-game story description: Wizard's Quarters appearance line
  > The room is constructed of delicate and wispy cloud-stuffs.

> **Reconstructed ImageGen prompt:** Illustration-story, Zork II room 69, Wizard's Quarters, cloud-stuffs appearance. Match the existing production view: a soft enclosed cloud chamber whose floor, walls and ceiling are all made from delicate billowing white and pale lavender clouds. Keep the same left-side north exit used by the other Wizard's Quarters views, formed as a dark opening in the cloud bank and connected to a continuous cloud floor. Preserve the shared eye-level camera and leave the foreground floor clear. Detailed late-16-bit clustered pixels with gentle lavender, cream and cool-gray shading. Native 240×102, important floor and opening in source rows 10–85. No earthly furniture, stars, windows, outdoor horizon, people, extra exits, text, UI or border.

#### z2_quarters_spaceship.png

- Room/state: Zork II room 69, Wizard's Quarters, spaceship appearance. The room's north exit leads to Aquarium Room 233. [Production reference](../z2_quarters_spaceship.png).
- In-game story description: Wizard's Quarters appearance line
  > The room is furnished in plastic and metal and looks like the control deck of a spaceship.

> **Reconstructed ImageGen prompt:** Illustration-story, Zork II room 69, Wizard's Quarters, spaceship appearance. Recreate the production composition as a compact retro spaceship control room: a dark adult-sized north doorway on the left, continuous flat floor, a long low wall console across the back wall with small colored controls, and one wide dark starfield viewport above it. Use simple angular gray metal wall panels and plastic trim, matching the same eye-level camera and clear foreground floor as the cave and other magical quarters appearances. Detailed late-16-bit clustered pixels, muted steel gray with restrained amber/cyan instrument lights. Native 240×102, keep the exit and floor visible in rows 10–85. No people, pilots, extra doors, loose props, words, UI overlay or border.

#### z2_riddle_room_238.png

- Room/state: Zork II room 238, Riddle Room, stone door closed. [Production reference](../z2_riddle_room_238.png).
- In-game story description: Riddle Room, closed state
  > This is a room which is bare on all sides. There is an exit down in the northwest corner of the room. To the east is a great closed door made of stone. Above the stone, the following words are written: "No man shall pass this door without solving this riddle:
  >
  >   What is tall as a house,
  >     round as a cup,
  >       and all the king's horses
  >         can't draw it up?"

> **Reconstructed ImageGen prompt:** Illustration-story, Zork II room 238, Riddle Room, closed state. Match the production image: a bare stone chamber with close masonry walls, large fitted floor slabs, a small square descent opening in the northwest/left corner of the floor, and one monumental rectangular stone door occupying the east/right wall. The door is shut, built from two plain warm-gray stone panels inside a heavy lintel and block jambs. Keep the floor opening visible and the floor continuous up to the door. Carved riddle text belongs above the door in the game presentation; do not render legible letters into the background. First-person eye-level view, warm torchlike illumination without a visible torch, detailed late-16-bit clustered pixels. Native 240×102; preserve both the floor descent and door in rows 10–85. No other exit, furniture, objects, characters, UI or border.

#### z2_riddle_room_238_open.png

- Room/state: Zork II room 238, Riddle Room, stone door open after a correct answer. [Production reference](../z2_riddle_room_238_open.png).
- In-game story description: Riddle Room, open-state event
  > The room description remains as above; after the correct answer: “There is a deafening clap of thunder and the stone door quietly swings open to reveal a passageway beyond.”

> **Reconstructed ImageGen prompt:** Precise state edit of the closed Riddle Room reference, Zork II room 238. Change only the great east/right stone door: replace its two shut panels with a clear rectangular doorway showing a dark passage and a short run of stone steps descending beyond the threshold. Keep the heavy lintel, side jambs, surrounding block walls, camera, warm light, floor slabs and small northwest/left floor descent exactly fixed. The steps begin at the room's floor level and continue down into darkness; do not add a raised sill or another exit. Detailed late-16-bit clustered pixels, native 240×102, with both the open doorway and floor opening visible in rows 10–85. No door leaf, debris, characters, props, legible text, UI or border.

These two files are the separate room-238 closed and open states; the renderer selects the open scene from the stone door's state.

#### z2_marble_hall.png

- Rooms: 30
- Status: Preserved generation or final edit prompt
- In-game story description: Marble Hall
This is an arched hall of fine marble. The hall stops abruptly to the north at a ford across a stream, where the marble is cracked and broken. Perhaps a flood or collapse of the cave was responsible. To the south the hall opens into a large room. There is rather annoying whirring sound coming from that room.
There is a square brick here which feels like clay.

> Use case: precise-object-edit. Change ONLY the environment beyond the central arch in this Zork II marble hall. This is UNDERGROUND inside a limestone cavern, not outside. Replace ALL the forest trees, woodland and apparent daylight beyond the arch with tall cool shadowed LIMESTONE RAVINE WALLS and a very SMALL underground stream ford. Keep the existing excellent continuous marble floor, flat accessible arch threshold, broken-marble near bank and gentle stepping stones at ground level exactly as they are. No new sill, stairs, raised door or gap. Moss high on cave walls gives faint dim light. Preserve marble architecture, left passage, plain right wall, eye-level camera, palette and crisp clustered 16-bit game style. No figures, loose objects, text or UI.

#### z2_deep_ford.png

- Rooms: 231
- Status: Preserved generation or final edit prompt
- In-game story description: Deep Ford
You are fording the stream at a deep but not impossible spot. The water is very cold. The walls of the ravine rise to east and west. There is a small ledge along the north wall of the ravine. To the south is the entrance to a well-constructed but somewhat ruined hall.

> Use case: precise-object-edit. Correct the geography in this Zork II Deep Ford. Keep the underground cold limestone ravine, clear fordable stream and clustered 16-bit style, BUT rebuild the opposite bank. Camera looks NORTH across the small ford. REMOVE the enormous marble entrance and the high horizontal cliff-top path entirely; the marble hall is SOUTH BEHIND the viewer and not visible in this view. Instead the far/north bank is a natural LOW ROCK LEDGE only about three feet above water, with obvious rough handholds and footholds forming a short easy scramble from the ford up onto it. The same low ledge extends WEST/left along the wall. No door in this bank, no steps or artificial ramp. The foreground is shallow rocky water one can wade across, with dry near stones at edges for items. The ledge must be close to the stream's bottom level, NOT ten feet or a cliff top above it. Continuous physically usable ford to scramble to ledge. Cavern walls rise to both sides; no sky, forest, active lava, people, props, labels or UI.

#### z2_ravine_ledge.png

- Rooms: 124
- Status: Preserved generation or final edit prompt
- In-game story description: Ledge in Ravine
You are on a narrow ledge near the bottom of a deep ravine. The ledge continues to the west. A precarious climb up to another tiny ledge is possible. A short scramble down the rock face leads to a stream.

> Use case: precise-object-edit. Correct this Zork II Ledge in Ravine to the actual story: 'You are on a narrow ledge near the bottom of a deep ravine. The ledge continues to the west. A precarious climb up to another tiny ledge is possible. A short scramble down the rock face leads to a stream.' Keep the underground limestone and 16-bit palette but rebuild height and access. Put camera on the LOW ledge only about three feet ABOVE the small cold stream visible at LEFT, not a high cliff over a deep gorge. A continuous narrow level walking ledge runs WEST/left around the wall. Remove the current ordinary doorway at right entirely. Instead a rough rock-face route with visible handholds/footholds climbs UP about one human height on the right to a separate TINY upper ledge and small cave mouth into Tiny Room. It is a precarious rock climb, NOT stairs, not a ramp, not a floating door. Show the short scramble DOWN to the stream at near-left as obvious worn footholds. Flat solid near ledge for standing and dropped items. No other doorways, bridges, people or UI.

#### z2_tiny_room.png

- Rooms: 46
- Status: Reconstructed from the production PNG and bundled story; historical prompt not preserved. [Production reference](../z2_tiny_room.png).
- In-game story description: Tiny Room
This is a tiny room carved out of the wall of the ravine. There is an exit down a precarious climb. On the north side of the room is a massive wooden door, which has a small window barred with iron. A formidable bolt lock is set within the door frame. A keyhole covered by a thin metal lid lies within the lock.

> **Reconstructed ImageGen prompt:** Illustration-story, Zork II room 46, Tiny Room. Depict a small chamber carved into a ravine wall, matching the production image's close curved rock-block walls, low dark ceiling, cramped level stone floor and single massive closed wooden door on the north wall. The door is oversized for the tiny room, with a small iron-barred window and a formidable bolt lock with a thin metal keyhole lid integrated into its plate. The exit down a precarious climb is behind the first-person camera and need not be shown as another opening. Keep the door closed and preserve clear floor at the viewer's feet. Detailed late-16-bit clustered pixels, dim warm lantern-compatible light, native 240×102 with door and floor in rows 10–85. No extra exits, loose key, characters, items, text, UI or border.

#### z2_dreary_room.png

- Rooms: 59
- Status: Preserved generation or final edit prompt
- In-game story description: Dreary Room
This is a small and rather dreary room, eerily illuminated by a red glow emanating from a crack in one wall. The light falls upon a dusty wooden table in the center of the room. On the south side of the room is a massive wooden door, which has a small window barred with iron. A formidable bolt lock is set within the door frame. A keyhole lies within the lock.
In the center of the table sits a blue crystal sphere.

> Use case: illustration-story. ONE first-person Zork II underground location background, in the reference game's detailed late 16-bit clustered pixel art, colored edges with limited black outlines, subdued slate and earth palette. Final game size 240x102; source rows 10..85 must contain every important entrance, its floor and its approach. ARCHITECTURAL RULES: establish one consistent eye level and floor plane. Trace continuous walkable ground from foreground THROUGH every traversable doorway; every door sill is FLUSH with that ground at its local depth and has visible floor just inside. NEVER put a vertical wall strip underneath a door opening, disconnect a path from its entrance, invent unexplained stairs/platforms, or make a human crawlway into an animal hole. Human routes have adult shoulder clearance and plausible headroom for their required posture. Elevation changes only as described by story. Entire environment remains UNDERGROUND, no outdoor sky or forest unless explicitly described. No invented extra entrances or fixed light sources. All portable items, creatures, characters and vehicles are separate runtime sprites: leave their supported space empty. Leave real near foreground floor for dropped items except explicitly airborne scenes. No text, UI, captions, border, logos or loose treasure. STORY AUTHORITY: Dreary Room
> This is a small and rather dreary room, eerily illuminated by a red glow emanating from a crack in one wall. The light falls upon a dusty wooden table in the center of the room. On the south side of the room is a massive wooden door, which has a small window barred with iron. A formidable bolt lock is set within the door frame. A keyhole lies within the lock.
> In the center of the table sits a blue crystal sphere.
> COMPOSITION: The same massive oak door as reference, seen from its REVERSE side in the SOUTH wall, now at LEFT around x=45, flush threshold at y=78. Same barred window IN the door, formidable bolt lock and keyhole, reversed hinge placement. A LARGE DUSTY WOODEN TABLE stands in center-right, tabletop broad and empty around x=100..187 y=56..67 for a separate blue sphere; show legs meeting floor, no sphere in art. Narrow crack in RIGHT wall emits the story's eerie RED GLOW. No extra door, separate barred wall-window, fire source or furnishings.

#### z2_end_ledge.png

- Rooms: 171
- Status: Preserved generation or final edit prompt
- In-game story description: End of Ledge
A ledge from the east ends here, and a tunnel leads north into the wall. There is a rather odd smokey odor in the warm air of the tunnel.
Your sword is glowing with a faint blue glow.

> Use case: illustration-story. ONE first-person Zork II underground location background, in the reference game's detailed late 16-bit clustered pixel art, colored edges with limited black outlines, subdued slate and earth palette. Final game size 240x102; source rows 10..85 must contain every important entrance, its floor and its approach. ARCHITECTURAL RULES: establish one consistent eye level and floor plane. Trace continuous walkable ground from foreground THROUGH every traversable doorway; every door sill is FLUSH with that ground at its local depth and has visible floor just inside. NEVER put a vertical wall strip underneath a door opening, disconnect a path from its entrance, invent unexplained stairs/platforms, or make a human crawlway into an animal hole. Human routes have adult shoulder clearance and plausible headroom for their required posture. Elevation changes only as described by story. Entire environment remains UNDERGROUND, no outdoor sky or forest unless explicitly described. No invented extra entrances or fixed light sources. All portable items, creatures, characters and vehicles are separate runtime sprites: leave their supported space empty. Leave real near foreground floor for dropped items except explicitly airborne scenes. No text, UI, captions, border, logos or loose treasure. End of a narrow high limestone ledge ABOVE the same deep small-stream ravine. Rough carved stair path climbs UP to a warm volcanic stone room through an arch, ledge trails back east, steep drop on outer left. Stable broad near foreground limestone. Distinct end of ledge, not interior cave.
> Story authority (portable contents will be separate sprites): End of Ledge
> A ledge from the east ends here, and a tunnel leads north into the wall. There is a rather odd smokey odor in the warm air of the tunnel.
> Your sword is glowing with a faint blue glow.

#### z2_stone_bridge.png

- Rooms: 80
- Status: Preserved generation or final edit prompt
- In-game story description: Stone Bridge
This is the middle of a ruined but still impressive stone bridge spanning a deep chasm. Water flows far beneath. A paved path leads north into a large open space. To the south, the path leads into a misty tunnel.
The dragon follows you, out of mingled curiosity and anger.

> Use case: illustration-story. ONE first-person Zork II underground location background, in the reference game's detailed late 16-bit clustered pixel art, colored edges with limited black outlines, subdued slate and earth palette. Final game size 240x102; source rows 10..85 must contain every important entrance, its floor and its approach. ARCHITECTURAL RULES: establish one consistent eye level and floor plane. Trace continuous walkable ground from foreground THROUGH every traversable doorway; every door sill is FLUSH with that ground at its local depth and has visible floor just inside. NEVER put a vertical wall strip underneath a door opening, disconnect a path from its entrance, invent unexplained stairs/platforms, or make a human crawlway into an animal hole. Human routes have adult shoulder clearance and plausible headroom for their required posture. Elevation changes only as described by story. Entire environment remains UNDERGROUND, no outdoor sky or forest unless explicitly described. No invented extra entrances or fixed light sources. All portable items, creatures, characters and vehicles are separate runtime sprites: leave their supported space empty. Leave real near foreground floor for dropped items except explicitly airborne scenes. No text, UI, captions, border, logos or loose treasure. STORY AUTHORITY: Stone Bridge
> This is the middle of a ruined but still impressive stone bridge spanning a deep chasm. Water flows far beneath. A paved path leads north into a large open space. To the south, the path leads into a misty tunnel.
> The dragon follows you, out of mingled curiosity and anger.
> COMPOSITION: Camera stands ON the stone deck looking south toward the misty tunnel. The deck fills the lower half, with broken low parapets at its edges and water far beneath. Clear solid deck all across foreground for a following dragon. No water at deck level or gap at tunnel threshold.

#### z2_cool_room.png

- Rooms: 172
- Status: Preserved generation or final edit prompt
- In-game story description: Cool Room
The room is cool and damp. The air is misty. A twisty path from the southeast splits here toward a wide northerly stone bridge, and a narrow westerly tunnel. It is from the latter that the mist and chill seem to originate.
The dragon follows you, out of mingled curiosity and anger.

> Use case: illustration-story. ONE first-person Zork II underground location background, in the reference game's detailed late 16-bit clustered pixel art, colored edges with limited black outlines, subdued slate and earth palette. Final game size 240x102; source rows 10..85 must contain every important entrance, its floor and its approach. ARCHITECTURAL RULES: establish one consistent eye level and floor plane. Trace continuous walkable ground from foreground THROUGH every traversable doorway; every door sill is FLUSH with that ground at its local depth and has visible floor just inside. NEVER put a vertical wall strip underneath a door opening, disconnect a path from its entrance, invent unexplained stairs/platforms, or make a human crawlway into an animal hole. Human routes have adult shoulder clearance and plausible headroom for their required posture. Elevation changes only as described by story. Entire environment remains UNDERGROUND, no outdoor sky or forest unless explicitly described. No invented extra entrances or fixed light sources. All portable items, creatures, characters and vehicles are separate runtime sprites: leave their supported space empty. Leave real near foreground floor for dropped items except explicitly airborne scenes. No text, UI, captions, border, logos or loose treasure. STORY AUTHORITY: Cool Room
> The room is cool and damp. The air is misty. A twisty path from the southeast splits here toward a wide northerly stone bridge, and a narrow westerly tunnel. It is from the latter that the mist and chill seem to originate.
> The dragon follows you, out of mingled curiosity and anger.
> COMPOSITION: Camera faces the broad northern stone-bridge approach, whose deck is flush with the foreground basalt floor. A narrow western icy tunnel branches LEFT at the same floor level. The southeast path is behind viewer. Leave enough continuous basalt foreground for a large pursuing dragon. No additional portals or decorative pillars.

#### z2_ice_room.png

- Rooms: 161
- Status: Preserved generation or final edit prompt
- In-game story description: Ice Room
This is a large hall of ancient lava, since worn smooth by the movement of a glacier. A large passage exits to the east and an upward lava tube is at the top of a jumble of fallen rocks.
A mass of ice fills the western half of the room.

As the dragon enters, he sees his reflection on the icy surface of the glacier at its western end. He becomes enraged: There is another dragon here, behind that glass, he thinks! Dragons are smart, but sometimes naive, and this one has never seen ice before. He rears up to his full height to challenge this intruder into his territory. He roars a challenge! The intruder responds! The dragon takes a deep breath, and out of his mouth pours a massive gout of flame. It washes over the ice, which melts rapidly, sending out torrents of water and a huge cloud of steam! You manage to clamber up to a small shelf, but the dragon is terrified! A huge splash goes down his throat! There is a muffled explosion and the dragon, a puzzled expression on his face, dies. He is carried away by the water.

When the flood recedes you climb gingerly down. While no trace of the dragon can be found, the melting of the ice has revealed a passage leading west.
Your sword is no longer glowing.

> Use case: illustration-story. ONE first-person Zork II underground location background, in the reference game's detailed late 16-bit clustered pixel art, colored edges with limited black outlines, subdued slate and earth palette. Final game size 240x102; source rows 10..85 must contain every important entrance, its floor and its approach. ARCHITECTURAL RULES: establish one consistent eye level and floor plane. Trace continuous walkable ground from foreground THROUGH every traversable doorway; every door sill is FLUSH with that ground at its local depth and has visible floor just inside. NEVER put a vertical wall strip underneath a door opening, disconnect a path from its entrance, invent unexplained stairs/platforms, or make a human crawlway into an animal hole. Human routes have adult shoulder clearance and plausible headroom for their required posture. Elevation changes only as described by story. Entire environment remains UNDERGROUND, no outdoor sky or forest unless explicitly described. No invented extra entrances or fixed light sources. All portable items, creatures, characters and vehicles are separate runtime sprites: leave their supported space empty. Leave real near foreground floor for dropped items except explicitly airborne scenes. No text, UI, captions, border, logos or loose treasure. STORY AUTHORITY: This is a large hall of ancient lava, since worn smooth by the movement of a glacier. A large passage exits to the east and an upward lava tube is at the top of a jumble of fallen rocks. A mass of ice fills the western half of the room.
> COMPOSITION: This is the BEFORE state, glacier still present. Western/LEFT half of the lava hall is physically BLOCKED by a huge blue-white opaque glacier. The east passage at RIGHT meets the floor. An UPWARD lava tube is reached by the explicitly described fallen-rock scramble. Only solidified lava, no active fire or molten lava. Large clear basalt foreground for dragon; ice begins at its far edge.

#### z2_dragons_lair.png

- Rooms: 201
- Status: Preserved generation or final edit prompt
- In-game story description: Dragon's Lair
You are in the dragon's lair, where the rock walls are scarred by flame. A blackened doorway leads to the south.
A rotten old wooden chest is in one corner among the debris.
A beautiful young woman, wearing a dirty and bedraggled gown, sits on a rock in the corner. Her hair is unkempt and she is oblivious to your presence, almost in a trance.
Your sword has begun to glow very brightly.

> Use case: illustration-story. ONE first-person Zork II underground location background, in the reference game's detailed late 16-bit clustered pixel art, colored edges with limited black outlines, subdued slate and earth palette. Final game size 240x102; source rows 10..85 must contain every important entrance, its floor and its approach. ARCHITECTURAL RULES: establish one consistent eye level and floor plane. Trace continuous walkable ground from foreground THROUGH every traversable doorway; every door sill is FLUSH with that ground at its local depth and has visible floor just inside. NEVER put a vertical wall strip underneath a door opening, disconnect a path from its entrance, invent unexplained stairs/platforms, or make a human crawlway into an animal hole. Human routes have adult shoulder clearance and plausible headroom for their required posture. Elevation changes only as described by story. Entire environment remains UNDERGROUND, no outdoor sky or forest unless explicitly described. No invented extra entrances or fixed light sources. All portable items, creatures, characters and vehicles are separate runtime sprites: leave their supported space empty. Leave real near foreground floor for dropped items except explicitly airborne scenes. No text, UI, captions, border, logos or loose treasure. STORY AUTHORITY: Dragon's Lair
> You are in the dragon's lair, where the rock walls are scarred by flame. A blackened doorway leads to the south.
> A rotten old wooden chest is in one corner among the debris.
> A beautiful young woman, wearing a dirty and bedraggled gown, sits on a rock in the corner. Her hair is unkempt and she is oblivious to your presence, almost in a trance.
> Your sword has begun to glow very brightly.
> COMPOSITION: Distinct INNER lair, not the broad outer Dragon Room. A single SOUTH blackened doorway at LEFT meets floor. A small low dark rock seat near x=156,y=75 for princess's seated sprite (the sprite includes its own small rock, so keep this a low unobtrusive matching rock). Empty flat left-corner floor near x=77,y=77 for a removable rotten chest. Scorched walls, debris confined to edges; no dragon, person, chest, treasure or fire drawn.

#### z2_workshop.png

- Rooms: 45
- Status: Preserved generation or final edit prompt
- In-game story description: Wizard's Workshop
You are standing in the entry hall of the Wizard's Workshop. Dark corridors lead west and south from here. The corridor to the west smells slightly of incense or candle smoke. The workshop door is open.

> Use case: illustration-story. ONE first-person Zork II underground location background, in the reference game's detailed late 16-bit clustered pixel art, colored edges with limited black outlines, subdued slate and earth palette. Final game size 240x102; source rows 10..85 must contain every important entrance, its floor and its approach. ARCHITECTURAL RULES: establish one consistent eye level and floor plane. Trace continuous walkable ground from foreground THROUGH every traversable doorway; every door sill is FLUSH with that ground at its local depth and has visible floor just inside. NEVER put a vertical wall strip underneath a door opening, disconnect a path from its entrance, invent unexplained stairs/platforms, or make a human crawlway into an animal hole. Human routes have adult shoulder clearance and plausible headroom for their required posture. Elevation changes only as described by story. Entire environment remains UNDERGROUND, no outdoor sky or forest unless explicitly described. No invented extra entrances or fixed light sources. All portable items, creatures, characters and vehicles are separate runtime sprites: leave their supported space empty. Leave real near foreground floor for dropped items except explicitly airborne scenes. No text, UI, captions, border, logos or loose treasure. STORY AUTHORITY: Wizard's Workshop
> You are standing in the entry hall of the Wizard's Workshop. Dark corridors lead west and south from here. The corridor to the west smells slightly of incense or candle smoke. The workshop door is open.
> COMPOSITION: Entry hall/foyer ONLY, distinct from the workbench laboratory. Bare dark dressed stone, dark WEST corridor to incense-scented laboratory, SOUTH corridor to ritual room. The NORTH workshop door is at right: show its CLOSED state in this asset (the recorded entry description had it open). Back face of a battered strong oak door with iron straps, without lizard head on this side. Three routes total, all continuous at floor level. No workbench, furnishings or loose magical objects.

#### z2_lava_tube.png

- Rooms: 184
- Status: Preserved generation or final edit prompt
- In-game story description: Lava Tube
You are in a tight chimney of solidified lava. It extends up at least another hundred feet and down to a large room far below. A large crack opens to the south, probably the result of a shift in the rock strata.

> Use case: illustration-story. ONE first-person Zork II underground location background, in the reference game's detailed late 16-bit clustered pixel art, colored edges with limited black outlines, subdued slate and earth palette. Final game size 240x102; source rows 10..85 must contain every important entrance, its floor and its approach. ARCHITECTURAL RULES: establish one consistent eye level and floor plane. Trace continuous walkable ground from foreground THROUGH every traversable doorway; every door sill is FLUSH with that ground at its local depth and has visible floor just inside. NEVER put a vertical wall strip underneath a door opening, disconnect a path from its entrance, invent unexplained stairs/platforms, or make a human crawlway into an animal hole. Human routes have adult shoulder clearance and plausible headroom for their required posture. Elevation changes only as described by story. Entire environment remains UNDERGROUND, no outdoor sky or forest unless explicitly described. No invented extra entrances or fixed light sources. All portable items, creatures, characters and vehicles are separate runtime sprites: leave their supported space empty. Leave real near foreground floor for dropped items except explicitly airborne scenes. No text, UI, captions, border, logos or loose treasure. STORY AUTHORITY: Lava Tube
> You are in a tight chimney of solidified lava. It extends up at least another hundred feet and down to a large room far below. A large crack opens to the south, probably the result of a shift in the rock strata.
> COMPOSITION: A natural steep old solidified-lava tube, no stone-built staircase. Show rough continuous rock footing along its slope; its top and bottom connections are part of the same passage. A foot scramble rather than a floating door. NO active magma, flame, red glow source or furniture.

#### z2_lava_room.png

- Rooms: 15
- Status: Preserved generation or final edit prompt
- In-game story description: Lava Room
This is a small room, whose walls are formed by an old lava flow. There are exits here to the east and the south.
On the floor lies a moby ruby.

> Use case: illustration-story. ONE first-person Zork II underground location background, in the reference game's detailed late 16-bit clustered pixel art, colored edges with limited black outlines, subdued slate and earth palette. Final game size 240x102; source rows 10..85 must contain every important entrance, its floor and its approach. ARCHITECTURAL RULES: establish one consistent eye level and floor plane. Trace continuous walkable ground from foreground THROUGH every traversable doorway; every door sill is FLUSH with that ground at its local depth and has visible floor just inside. NEVER put a vertical wall strip underneath a door opening, disconnect a path from its entrance, invent unexplained stairs/platforms, or make a human crawlway into an animal hole. Human routes have adult shoulder clearance and plausible headroom for their required posture. Elevation changes only as described by story. Entire environment remains UNDERGROUND, no outdoor sky or forest unless explicitly described. No invented extra entrances or fixed light sources. All portable items, creatures, characters and vehicles are separate runtime sprites: leave their supported space empty. Leave real near foreground floor for dropped items except explicitly airborne scenes. No text, UI, captions, border, logos or loose treasure. STORY AUTHORITY: Lava Room
> This is a small room, whose walls are formed by an old lava flow. There are exits here to the east and the south.
> On the floor lies a moby ruby.
> COMPOSITION: Small cooled-lava chamber, rippled basalt walls. The EAST opening is a dark, clear passage left after the glacier melted; no ice remains. The SOUTH opening leads toward the volcano. Same floor level through both entrances. No ruby baked in: leave a clear patch of dark foreground stone for it. NO active magma, flame or unmentioned light source.

#### z2_volcano_bottom.png

- Rooms: 176
- Status: Preserved generation or final edit prompt
- In-game story description: Volcano Bottom
You are at the bottom of a large dormant volcano. High above you light enters from the cone of the volcano. The only exit is to the north.
There is a large and extremely heavy wicker basket here. An enormous cloth bag is draped over the side and is firmly attached to the basket. A metal receptacle is fastened to the center of the basket. Dangling from the basket is a piece of braided wire.

> Use case: illustration-story. ONE first-person Zork II underground location background, in the reference game's detailed late 16-bit clustered pixel art, colored edges with limited black outlines, subdued slate and earth palette. Final game size 240x102; source rows 10..85 must contain every important entrance, its floor and its approach. ARCHITECTURAL RULES: establish one consistent eye level and floor plane. Trace continuous walkable ground from foreground THROUGH every traversable doorway; every door sill is FLUSH with that ground at its local depth and has visible floor just inside. NEVER put a vertical wall strip underneath a door opening, disconnect a path from its entrance, invent unexplained stairs/platforms, or make a human crawlway into an animal hole. Human routes have adult shoulder clearance and plausible headroom for their required posture. Elevation changes only as described by story. Entire environment remains UNDERGROUND, no outdoor sky or forest unless explicitly described. No invented extra entrances or fixed light sources. All portable items, creatures, characters and vehicles are separate runtime sprites: leave their supported space empty. Leave real near foreground floor for dropped items except explicitly airborne scenes. No text, UI, captions, border, logos or loose treasure. STORY AUTHORITY: Volcano Bottom
> You are at the bottom of a large dormant volcano. High above you light enters from the cone of the volcano. The only exit is to the north.
> There is a large and extremely heavy wicker basket here. An enormous cloth bag is draped over the side and is firmly attached to the basket. A metal receptacle is fastened to the center of the basket. Dangling from the basket is a piece of braided wire.
> COMPOSITION: Camera stands ON the dormant volcano FLOOR, with cold basalt walls curving UP to a distant daylight cone. A NORTH tunnel at ground level, fully connected to the foreground. Broad clear dry floor reserved for a separate large balloon and for dropped items. Do not draw balloon, basket, flame, lava or artificial stairs.

#### z2_volcano_core.png

- Rooms: 34
- Status: Preserved generation or final edit prompt
- In-game story description: Dropped.
The balloon rises slowly from the ground.

Volcano Core, in the basket
You are about one hundred feet above the bottom of the volcano. The top of the volcano is clearly visible here.
The cloth bag is inflated and there is a newspaper burning in the receptacle. A braided wire is dangling over the side of the basket.
The basket contains:
  A blue label

> Use case: illustration-story. ONE first-person Zork II underground location background, in the reference game's detailed late 16-bit clustered pixel art, colored edges with limited black outlines, subdued slate and earth palette. Final game size 240x102; source rows 10..85 must contain every important entrance, its floor and its approach. ARCHITECTURAL RULES: establish one consistent eye level and floor plane. Trace continuous walkable ground from foreground THROUGH every traversable doorway; every door sill is FLUSH with that ground at its local depth and has visible floor just inside. NEVER put a vertical wall strip underneath a door opening, disconnect a path from its entrance, invent unexplained stairs/platforms, or make a human crawlway into an animal hole. Human routes have adult shoulder clearance and plausible headroom for their required posture. Elevation changes only as described by story. Entire environment remains UNDERGROUND, no outdoor sky or forest unless explicitly described. No invented extra entrances or fixed light sources. All portable items, creatures, characters and vehicles are separate runtime sprites: leave their supported space empty. Leave real near foreground floor for dropped items except explicitly airborne scenes. No text, UI, captions, border, logos or loose treasure.
> Asset volcano_core. STORY: Dropped.
> The balloon rises slowly from the ground.
>
> Volcano Core, in the basket
> You are about one hundred feet above the bottom of the volcano. The top of the volcano is clearly visible here.
>
> COMPOSITION: View FROM A BALLOON suspended inside huge dormant volcanic shaft, shortly above floor. Deep basalt circular walls curve around us, floor distant BELOW visible at lower center and pale daylight cone far above. NO walkable foreground cave floor. Leave lower view open for separate first-person wicker basket rim.
> Airborne viewpoint: no floor beneath camera, no wicker, vehicle, cables, fire or cargo baked in; all separately rendered. Reserve lower view for basket overlay.

#### z2_volcano_small.png

- Rooms: 113
- Status: Preserved generation or final edit prompt
- In-game story description: Time passes...
The balloon ascends.

Volcano Near Small Ledge, in the basket
You are about two hundred feet above the volcano floor. Looming above is the rim of the volcano. There is a small ledge on the west side.
The cloth bag is inflated and there is a newspaper burning in the receptacle. A braided wire is dangling over the side of the basket.
The basket contains:
  A blue label

> Use case: illustration-story. ONE first-person Zork II underground location background, in the reference game's detailed late 16-bit clustered pixel art, colored edges with limited black outlines, subdued slate and earth palette. Final game size 240x102; source rows 10..85 must contain every important entrance, its floor and its approach. ARCHITECTURAL RULES: establish one consistent eye level and floor plane. Trace continuous walkable ground from foreground THROUGH every traversable doorway; every door sill is FLUSH with that ground at its local depth and has visible floor just inside. NEVER put a vertical wall strip underneath a door opening, disconnect a path from its entrance, invent unexplained stairs/platforms, or make a human crawlway into an animal hole. Human routes have adult shoulder clearance and plausible headroom for their required posture. Elevation changes only as described by story. Entire environment remains UNDERGROUND, no outdoor sky or forest unless explicitly described. No invented extra entrances or fixed light sources. All portable items, creatures, characters and vehicles are separate runtime sprites: leave their supported space empty. Leave real near foreground floor for dropped items except explicitly airborne scenes. No text, UI, captions, border, logos or loose treasure.
> Asset volcano_small. STORY: Time passes...
> The balloon ascends.
>
> Volcano Near Small Ledge, in the basket
> You are about two hundred feet above the volcano floor. Looming above is the rim of the volcano. There is a small ledge on the west side.
>
> COMPOSITION: View FROM A FLOATING BALLOON halfway up dormant black basalt volcanic shaft, SMALL narrow rocky landing at WEST/left protrudes from wall, a small dark doorway into library visible on landing. Sheer void below and opposite curved wall far away. NO walkable near floor. Leave bottom clear for basket rim overlay.
> Airborne viewpoint: no floor beneath camera, no wicker, vehicle, cables, fire or cargo baked in; all separately rendered. Reserve lower view for basket overlay.

#### z2_narrow_ledge.png

- Rooms: 13
- Status: Preserved generation or final edit prompt
- In-game story description: The balloon lands.
Narrow Ledge, in the basket
You are on a narrow ledge within an old dormant volcano. This ledge is about halfway between the floor below and the rim above. There is an exit to the south.
The cloth bag is inflated and there is a newspaper burning in the receptacle. A braided wire is dangling over the side of the basket.
On the floor is a priceless gold zorkmid (a valuable collector's item).
There is a small hook attached to the rock here. (outside the basket)
  The basket contains:
    A blue label

> Use case: precise-object-edit. Make a CLEAN BACKGROUND PLATE of this exact Zork II Narrow Ledge. Remove ONLY the large wicker basket and the gold coin. They are separate game objects that move and must disappear when taken or when the balloon departs. Reconstruct continuous matching bare basalt ledge floor in their places, preserving its perspective, edge, texture and shadows. Keep the south doorway at left completely unchanged and accessible at floor level, keep the small metal wall hook, and keep the dormant volcano shaft, rim light, cliffs, camera and native 16-bit pixel style exactly fixed. Do NOT draw any basket, balloon, cloth bag, coin, tether, person, treasure, caption or UI. Return the same single ultra-wide background.

#### z2_library.png

- Rooms: 136
- Status: Preserved generation or final edit prompt
- In-game story description: Library
This must have been a large library, probably for the royal family. All of the shelves have been gnawed to pieces by unfriendly gnomes. To the north is an exit.
Right beside the purple book sits a white one.
Worn and battered in one corner of the room is a blue book.
A handsome book, bound in green leather, sits in the center of the room.
Lying in the dust, and covered with mold, is a purple book.

> Use case: illustration-story. ONE first-person Zork II underground location background, in the reference game's detailed late 16-bit clustered pixel art, colored edges with limited black outlines, subdued slate and earth palette. Final game size 240x102; source rows 10..85 must contain every important entrance, its floor and its approach. ARCHITECTURAL RULES: establish one consistent eye level and floor plane. Trace continuous walkable ground from foreground THROUGH every traversable doorway; every door sill is FLUSH with that ground at its local depth and has visible floor just inside. NEVER put a vertical wall strip underneath a door opening, disconnect a path from its entrance, invent unexplained stairs/platforms, or make a human crawlway into an animal hole. Human routes have adult shoulder clearance and plausible headroom for their required posture. Elevation changes only as described by story. Entire environment remains UNDERGROUND, no outdoor sky or forest unless explicitly described. No invented extra entrances or fixed light sources. All portable items, creatures, characters and vehicles are separate runtime sprites: leave their supported space empty. Leave real near foreground floor for dropped items except explicitly airborne scenes. No text, UI, captions, border, logos or loose treasure. STORY AUTHORITY: Library
> This must have been a large library, probably for the royal family. All of the shelves have been gnawed to pieces by unfriendly gnomes. To the north is an exit.
> Right beside the purple book sits a white one.
> Worn and battered in one corner of the room is a blue book.
> A handsome book, bound in green leather, sits in the center of the room.
> Lying in the dust, and covered with mold, is a purple book.
> COMPOSITION: Royal library is ruined: gnawed broken wooden shelving along walls, dusty cold basalt chamber in dormant volcano, one NORTH exit flush with floor. NO BOOKS baked into the background: the purple, white, green and blue books are separate removable sprites. Reserve empty broad dusty floor for those four books and other drops. No other doors, magical glows, whole intact bookcases or fire source.

#### z2_volcano_viewing.png

- Rooms: 86
- Status: Preserved generation or final edit prompt
- In-game story description: Time passes...
The balloon ascends.

Volcano by Viewing Ledge, in the basket
You are high above the floor of the volcano. The rim of the volcano looks very narrow and you are very near it. To the east is what appears to be a viewing ledge, too thin to land on.
The cloth bag is inflated and there is a newspaper burning in the receptacle. A braided wire is dangling over the side of the basket.
The basket contains:
  A blue label

> Use case: illustration-story. ONE first-person Zork II underground location background, in the reference game's detailed late 16-bit clustered pixel art, colored edges with limited black outlines, subdued slate and earth palette. Final game size 240x102; source rows 10..85 must contain every important entrance, its floor and its approach. ARCHITECTURAL RULES: establish one consistent eye level and floor plane. Trace continuous walkable ground from foreground THROUGH every traversable doorway; every door sill is FLUSH with that ground at its local depth and has visible floor just inside. NEVER put a vertical wall strip underneath a door opening, disconnect a path from its entrance, invent unexplained stairs/platforms, or make a human crawlway into an animal hole. Human routes have adult shoulder clearance and plausible headroom for their required posture. Elevation changes only as described by story. Entire environment remains UNDERGROUND, no outdoor sky or forest unless explicitly described. No invented extra entrances or fixed light sources. All portable items, creatures, characters and vehicles are separate runtime sprites: leave their supported space empty. Leave real near foreground floor for dropped items except explicitly airborne scenes. No text, UI, captions, border, logos or loose treasure.
> CORRECTION: The volcano is OLD AND DORMANT. Remove ALL molten lava, glowing fissures, flame and smoke; make the distant bottom cold dark solid basalt. High airborne camera near the rim. EAST right side has a thin projecting viewing shelf TOO NARROW TO LAND a balloon; preserve that distinction. No near foreground floor. Rock muted violet slate and earth like reference, cool pale daylight above.

#### z2_volcano_wide.png

- Rooms: 177
- Status: Preserved generation or final edit prompt
- In-game story description: Time passes...
The balloon ascends.

Volcano Near Wide Ledge, in the basket
You are near the rim of the volcano. Above you it is open to the sky. To the west, there is a place to land on a wide ledge.
The cloth bag is inflated and there is a newspaper burning in the receptacle. A braided wire is dangling over the side of the basket.
The basket contains:
  A blue label

> Use case: illustration-story. ONE first-person Zork II underground location background, in the reference game's detailed late 16-bit clustered pixel art, colored edges with limited black outlines, subdued slate and earth palette. Final game size 240x102; source rows 10..85 must contain every important entrance, its floor and its approach. ARCHITECTURAL RULES: establish one consistent eye level and floor plane. Trace continuous walkable ground from foreground THROUGH every traversable doorway; every door sill is FLUSH with that ground at its local depth and has visible floor just inside. NEVER put a vertical wall strip underneath a door opening, disconnect a path from its entrance, invent unexplained stairs/platforms, or make a human crawlway into an animal hole. Human routes have adult shoulder clearance and plausible headroom for their required posture. Elevation changes only as described by story. Entire environment remains UNDERGROUND, no outdoor sky or forest unless explicitly described. No invented extra entrances or fixed light sources. All portable items, creatures, characters and vehicles are separate runtime sprites: leave their supported space empty. Leave real near foreground floor for dropped items except explicitly airborne scenes. No text, UI, captions, border, logos or loose treasure.
> New connected view at a HIGHER elevation, near the open rim of the SAME DORMANT volcano. Wide WEST left-hand rocky ledge offers room to land a balloon, with South doorway set in rock and continuous supported ground meeting doorway. Rim sky only a narrow pale opening at top. Deep empty cold basalt shaft below. No lava, fire, smoke, vegetation, characters, baskets, hooks or objects. No near foreground floor.

#### z2_wide_ledge.png

- Rooms: 143
- Status: Preserved generation or final edit prompt
- In-game story description: The balloon lands.
Wide Ledge, in the basket
You are on a wide ledge high in the volcano. The rim of the volcano is about 200 feet above and there is a precipitous drop to the bottom. There is a small door to the south.
There is a small hook attached to the rock here. (outside the basket)
  The basket contains:
    A blue label

> Use case: illustration-story. ONE first-person Zork II underground location background, in the reference game's detailed late 16-bit clustered pixel art, colored edges with limited black outlines, subdued slate and earth palette. Final game size 240x102; source rows 10..85 must contain every important entrance, its floor and its approach. ARCHITECTURAL RULES: establish one consistent eye level and floor plane. Trace continuous walkable ground from foreground THROUGH every traversable doorway; every door sill is FLUSH with that ground at its local depth and has visible floor just inside. NEVER put a vertical wall strip underneath a door opening, disconnect a path from its entrance, invent unexplained stairs/platforms, or make a human crawlway into an animal hole. Human routes have adult shoulder clearance and plausible headroom for their required posture. Elevation changes only as described by story. Entire environment remains UNDERGROUND, no outdoor sky or forest unless explicitly described. No invented extra entrances or fixed light sources. All portable items, creatures, characters and vehicles are separate runtime sprites: leave their supported space empty. Leave real near foreground floor for dropped items except explicitly airborne scenes. No text, UI, captions, border, logos or loose treasure. STORY AUTHORITY: The balloon lands.
> Wide Ledge, in the basket
> You are on a wide ledge high in the volcano. The rim of the volcano is about 200 feet above and there is a precipitous drop to the bottom. There is a small door to the south.
> There is a small hook attached to the rock here. (outside the basket)
>   The basket contains:
>     A blue label
> COMPOSITION: Camera stands ON broad WEST ledge near the volcano rim. A SOUTH doorway at LEFT enters dusty safe room, threshold meets ledge floor. Deep shaft beyond outer RIGHT edge. Wide stable foreground landing for basket and dropped items, a small rock hook. No vehicle or artificial bridge, no lava.

#### z2_dusty_room.png

- Rooms: 182
- Status: Preserved generation or final edit prompt
- In-game story description: Dusty Room
You are in a dusty old room which is featureless, except for an exit on the north side.
Imbedded in the far wall is a rusty box. It appears to be somewhat damaged, since an oblong hole has been chipped out of the front of it.

> Use case: illustration-story. ONE first-person Zork II underground location background, in the reference game's detailed late 16-bit clustered pixel art, colored edges with limited black outlines, subdued slate and earth palette. Final game size 240x102; source rows 10..85 must contain every important entrance, its floor and its approach. ARCHITECTURAL RULES: establish one consistent eye level and floor plane. Trace continuous walkable ground from foreground THROUGH every traversable doorway; every door sill is FLUSH with that ground at its local depth and has visible floor just inside. NEVER put a vertical wall strip underneath a door opening, disconnect a path from its entrance, invent unexplained stairs/platforms, or make a human crawlway into an animal hole. Human routes have adult shoulder clearance and plausible headroom for their required posture. Elevation changes only as described by story. Entire environment remains UNDERGROUND, no outdoor sky or forest unless explicitly described. No invented extra entrances or fixed light sources. All portable items, creatures, characters and vehicles are separate runtime sprites: leave their supported space empty. Leave real near foreground floor for dropped items except explicitly airborne scenes. No text, UI, captions, border, logos or loose treasure. STORY AUTHORITY: Dusty Room
> You are in a dusty old room which is featureless, except for an exit on the north side.
> Imbedded in the far wall is a rusty box. It appears to be somewhat damaged, since an oblong hole has been chipped out of the front of it.
> COMPOSITION: Small dusty old room, NORTH exit behind viewer. Rusty rectangular safe/BOX is IMBEDDED in the far wall, closed door slightly damaged. Crucially the OBLONG HOLE has been chipped out of the FRONT OF THE BOX DOOR, not above it or in the wall. Put the safe front around x=150..197,y=35..70 with the small oblong hole around x=171,y=54. This hole admits a small clay brick/fuse sprite drawn separately. Empty near floor. No crown, card, explosive, fuse, furnishings, warning sign or active flame.

#### z2_fresco_room.png

- Rooms: 141
- Status: Preserved generation or final edit prompt
- In-game story description: Fresco Room
A path leads east-west through a room decorated with beautiful frescoes of someone battling dragons and rescuing fair maidens. It is hard to tell who is doing this as those parts of the frescoes have been blackened and cracked by intense heat.

> Use case: illustration-story. ONE first-person Zork II underground location background, in the reference game's detailed late 16-bit clustered pixel art, colored edges with limited black outlines, subdued slate and earth palette. Final game size 240x102; source rows 10..85 must contain every important entrance, its floor and its approach. ARCHITECTURAL RULES: establish one consistent eye level and floor plane. Trace continuous walkable ground from foreground THROUGH every traversable doorway; every door sill is FLUSH with that ground at its local depth and has visible floor just inside. NEVER put a vertical wall strip underneath a door opening, disconnect a path from its entrance, invent unexplained stairs/platforms, or make a human crawlway into an animal hole. Human routes have adult shoulder clearance and plausible headroom for their required posture. Elevation changes only as described by story. Entire environment remains UNDERGROUND, no outdoor sky or forest unless explicitly described. No invented extra entrances or fixed light sources. All portable items, creatures, characters and vehicles are separate runtime sprites: leave their supported space empty. Leave real near foreground floor for dropped items except explicitly airborne scenes. No text, UI, captions, border, logos or loose treasure. STORY AUTHORITY: Fresco Room
> A path leads east-west through a room decorated with beautiful frescoes of someone battling dragons and rescuing fair maidens. It is hard to tell who is doing this as those parts of the frescoes have been blackened and cracked by intense heat.
> COMPOSITION: An east-west passage with faded frescoes of someone BATTLING DRAGONS and RESCUING MAIDENS. Those are PAINTED representations only; the faces and identities are BLACKENED AND CRACKED by intense heat. Charred red-ochre plaster on gray stone, side passages toward dragon cave and bank. All exit thresholds meet floor. No actual living characters, furniture, words or loose props.

#### z2_bank_entrance.png

- Rooms: 92
- Status: Preserved generation or final edit prompt
- In-game story description: Bank Entrance
This is the entrance hall of the Bank of Zork, the largest banking institution of the Great Underground Empire. A partial account of its history is in "The Lives of the Twelve Flatheads," in the chapter on J. Pierpont Flathead. A more detailed history (albeit less objective) may be found in Flathead's outrageous autobiography "I'm Rich and You Aren't - So There!". Most of the furniture has been ravaged by passing scavengers. All that remains are two signs at the northwest and northeast corners of the room, which say:

    <--  VIEWING ROOMS  -->

The way out (ornate but tasteful) is to the east.

> Use case: illustration-story. ONE first-person Zork II underground location background, in the reference game's detailed late 16-bit clustered pixel art, colored edges with limited black outlines, subdued slate and earth palette. Final game size 240x102; source rows 10..85 must contain every important entrance, its floor and its approach. ARCHITECTURAL RULES: establish one consistent eye level and floor plane. Trace continuous walkable ground from foreground THROUGH every traversable doorway; every door sill is FLUSH with that ground at its local depth and has visible floor just inside. NEVER put a vertical wall strip underneath a door opening, disconnect a path from its entrance, invent unexplained stairs/platforms, or make a human crawlway into an animal hole. Human routes have adult shoulder clearance and plausible headroom for their required posture. Elevation changes only as described by story. Entire environment remains UNDERGROUND, no outdoor sky or forest unless explicitly described. No invented extra entrances or fixed light sources. All portable items, creatures, characters and vehicles are separate runtime sprites: leave their supported space empty. Leave real near foreground floor for dropped items except explicitly airborne scenes. No text, UI, captions, border, logos or loose treasure. STORY AUTHORITY: Bank Entrance
> This is the entrance hall of the Bank of Zork, the largest banking institution of the Great Underground Empire. A partial account of its history is in "The Lives of the Twelve Flatheads," in the chapter on J. Pierpont Flathead. A more detailed history (albeit less objective) may be found in Flathead's outrageous autobiography "I'm Rich and You Aren't - So There!". Most of the furniture has been ravaged by passing scavengers. All that remains are two signs at the northwest and northeast corners of the room, which say:
>
>     <--  VIEWING ROOMS  -->
>
> The way out (ornate but tasteful) is to the east.
> COMPOSITION: Vandalized civic green-gray masonry, room largely stripped of furniture. TWO clear corner passages at northwest and northeast with small blank sign plaques above them for Viewing Rooms labels. An ornate but tasteful EAST exit on right side. All three entrances join one continuous level floor with visibly passable thresholds. No arches on floating platforms, counters, cash or people.

#### z2_west_teller.png

- Rooms: 152
- Status: Preserved generation or final edit prompt
- In-game story description: West Teller's Room
You are in a small room, which was used by a bank officer who retrieved safety deposit boxes for the customer. On the north side of the room is a sign which reads  "Viewing Room". On the west side of the room, above an open door, is a sign reading:

          BANK PERSONNEL ONLY

> Use case: illustration-story. ONE first-person Zork II underground location background, in the reference game's detailed late 16-bit clustered pixel art, colored edges with limited black outlines, subdued slate and earth palette. Final game size 240x102; source rows 10..85 must contain every important entrance, its floor and its approach. ARCHITECTURAL RULES: establish one consistent eye level and floor plane. Trace continuous walkable ground from foreground THROUGH every traversable doorway; every door sill is FLUSH with that ground at its local depth and has visible floor just inside. NEVER put a vertical wall strip underneath a door opening, disconnect a path from its entrance, invent unexplained stairs/platforms, or make a human crawlway into an animal hole. Human routes have adult shoulder clearance and plausible headroom for their required posture. Elevation changes only as described by story. Entire environment remains UNDERGROUND, no outdoor sky or forest unless explicitly described. No invented extra entrances or fixed light sources. All portable items, creatures, characters and vehicles are separate runtime sprites: leave their supported space empty. Leave real near foreground floor for dropped items except explicitly airborne scenes. No text, UI, captions, border, logos or loose treasure. STORY AUTHORITY: West Teller's Room
> You are in a small room, which was used by a bank officer who retrieved safety deposit boxes for the customer. On the north side of the room is a sign which reads  "Viewing Room". On the west side of the room, above an open door, is a sign reading:
>
>           BANK PERSONNEL ONLY
> COMPOSITION: Small bare WEST teller room in green-gray squared bank masonry, no remaining furniture. NORTH doorway toward viewing room has a plain small blank sign plaque. WEST doorway toward personnel area is at left, with a blank sign plaque above. Both sills meet the flat continuous stone floor. Two doorways only, no counters or deposit boxes.

#### z2_chairman.png

- Rooms: 49
- Status: Preserved generation or final edit prompt
- In-game story description: Chairman's Office
This room was the office of the Chairman of the Bank of Zork. Like the other rooms here, it has been extensively vandalized. The lone exit is to the north.
A portrait of J. Pierpont Flathead hangs on the wall.

> Use case: illustration-story. ONE first-person Zork II underground location background, in the reference game's detailed late 16-bit clustered pixel art, colored edges with limited black outlines, subdued slate and earth palette. Final game size 240x102; source rows 10..85 must contain every important entrance, its floor and its approach. ARCHITECTURAL RULES: establish one consistent eye level and floor plane. Trace continuous walkable ground from foreground THROUGH every traversable doorway; every door sill is FLUSH with that ground at its local depth and has visible floor just inside. NEVER put a vertical wall strip underneath a door opening, disconnect a path from its entrance, invent unexplained stairs/platforms, or make a human crawlway into an animal hole. Human routes have adult shoulder clearance and plausible headroom for their required posture. Elevation changes only as described by story. Entire environment remains UNDERGROUND, no outdoor sky or forest unless explicitly described. No invented extra entrances or fixed light sources. All portable items, creatures, characters and vehicles are separate runtime sprites: leave their supported space empty. Leave real near foreground floor for dropped items except explicitly airborne scenes. No text, UI, captions, border, logos or loose treasure. STORY AUTHORITY: Chairman's Office
> This room was the office of the Chairman of the Bank of Zork. Like the other rooms here, it has been extensively vandalized. The lone exit is to the north.
> A portrait of J. Pierpont Flathead hangs on the wall.
> COMPOSITION: Vandalized bare bank office, a single NORTH exit at left meets continuous floor. Blank RIGHT wall space x=155..195, y=22..60 for a removable framed portrait sprite. Empty floor beneath; no painting, frame, furniture or extra door baked in.

#### z2_east_teller.png

- Rooms: 243
- Status: Preserved generation or final edit prompt
- In-game story description: East Teller's Room
You are in a small room, which was used by a bank officer who retrieved safety deposit boxes for the customer. On the north side of the room is a sign which reads  "Viewing Room". On the east side of the room, above an open door, is a sign reading:

          BANK PERSONNEL ONLY

> Use case: illustration-story. ONE first-person Zork II underground location background, in the reference game's detailed late 16-bit clustered pixel art, colored edges with limited black outlines, subdued slate and earth palette. Final game size 240x102; source rows 10..85 must contain every important entrance, its floor and its approach. ARCHITECTURAL RULES: establish one consistent eye level and floor plane. Trace continuous walkable ground from foreground THROUGH every traversable doorway; every door sill is FLUSH with that ground at its local depth and has visible floor just inside. NEVER put a vertical wall strip underneath a door opening, disconnect a path from its entrance, invent unexplained stairs/platforms, or make a human crawlway into an animal hole. Human routes have adult shoulder clearance and plausible headroom for their required posture. Elevation changes only as described by story. Entire environment remains UNDERGROUND, no outdoor sky or forest unless explicitly described. No invented extra entrances or fixed light sources. All portable items, creatures, characters and vehicles are separate runtime sprites: leave their supported space empty. Leave real near foreground floor for dropped items except explicitly airborne scenes. No text, UI, captions, border, logos or loose treasure. STORY AUTHORITY: East Teller's Room
> You are in a small room, which was used by a bank officer who retrieved safety deposit boxes for the customer. On the north side of the room is a sign which reads  "Viewing Room". On the east side of the room, above an open door, is a sign reading:
>
>           BANK PERSONNEL ONLY
> COMPOSITION: Small bare EAST teller room, matching the WEST teller's green-gray masonry. NORTH doorway toward viewing room, EAST doorway at right toward personnel area; small blank sign plaques above both. Both sills meet the flat continuous stone floor. Two doorways only, no furniture, counters or deposit boxes.

#### z2_east_viewing.png

- Rooms: 102
- Status: Preserved generation or final edit prompt
- In-game story description: You feel somewhat disoriented as you pass through...

East Viewing Room
This room was used by holders of safety deposit boxes to view their contents. On the north side of the room is a sign which says

"Remain here while the teller retrieves your safety deposit box. When you are finished, leave the box, and exit to the south. Safety deposit boxes cannot be removed from this room!

Thank You for Banking at the Zork!"

> Use case: illustration-story. ONE first-person Zork II underground location background, in the reference game's detailed late 16-bit clustered pixel art, colored edges with limited black outlines, subdued slate and earth palette. Final game size 240x102; source rows 10..85 must contain every important entrance, its floor and its approach. ARCHITECTURAL RULES: establish one consistent eye level and floor plane. Trace continuous walkable ground from foreground THROUGH every traversable doorway; every door sill is FLUSH with that ground at its local depth and has visible floor just inside. NEVER put a vertical wall strip underneath a door opening, disconnect a path from its entrance, invent unexplained stairs/platforms, or make a human crawlway into an animal hole. Human routes have adult shoulder clearance and plausible headroom for their required posture. Elevation changes only as described by story. Entire environment remains UNDERGROUND, no outdoor sky or forest unless explicitly described. No invented extra entrances or fixed light sources. All portable items, creatures, characters and vehicles are separate runtime sprites: leave their supported space empty. Leave real near foreground floor for dropped items except explicitly airborne scenes. No text, UI, captions, border, logos or loose treasure. STORY AUTHORITY: You feel somewhat disoriented as you pass through...
>
> East Viewing Room
> This room was used by holders of safety deposit boxes to view their contents. On the north side of the room is a sign which says
>
> "Remain here while the teller retrieves your safety deposit box. When you are finished, leave the box, and exit to the south. Safety deposit boxes cannot be removed from this room!
>
> Thank You for Banking at the Zork!"
> COMPOSITION: Small bare bank viewing room with a large plain sign plaque on NORTH wall. Camera faces NORTH; SOUTH doorway is behind viewer and not drawn as a false north exit. Smooth unbroken side walls fit magical wall travel, flat unobstructed floor. No furniture, boxes, extra doors or portrait.

#### z2_room8.png

- Rooms: 207
- Status: Preserved generation or final edit prompt
- In-game story description: Room 8
This is a small chamber carved out of the rock at the end of a short crawl. On the wall is crudely chiseled the number "8".
A spray can is in the corner. In large type is the legend "Frobozz Magic Grue Repellent".

> Use case: illustration-story. ONE first-person Zork II underground location background, in the reference game's detailed late 16-bit clustered pixel art, colored edges with limited black outlines, subdued slate and earth palette. Final game size 240x102; source rows 10..85 must contain every important entrance, its floor and its approach. ARCHITECTURAL RULES: establish one consistent eye level and floor plane. Trace continuous walkable ground from foreground THROUGH every traversable doorway; every door sill is FLUSH with that ground at its local depth and has visible floor just inside. NEVER put a vertical wall strip underneath a door opening, disconnect a path from its entrance, invent unexplained stairs/platforms, or make a human crawlway into an animal hole. Human routes have adult shoulder clearance and plausible headroom for their required posture. Elevation changes only as described by story. Entire environment remains UNDERGROUND, no outdoor sky or forest unless explicitly described. No invented extra entrances or fixed light sources. All portable items, creatures, characters and vehicles are separate runtime sprites: leave their supported space empty. Leave real near foreground floor for dropped items except explicitly airborne scenes. No text, UI, captions, border, logos or loose treasure. STORY AUTHORITY: Room 8
> This is a small chamber carved out of the rock at the end of a short crawl. On the wall is crudely chiseled the number "8".
> A spray can is in the corner. In large type is the legend "Frobozz Magic Grue Repellent".
> COMPOSITION: SMALL chamber CARVED IN NATURAL ROCK at end of a short human crawl, unrelated to the bank. One LOW HUMAN CRAWLWAY at far left flush with floor, large enough for an adult on hands and knees, not an animal hole. Bare back rock wall for the number 8 to be drawn by the game. Spray can is a separate sprite on floor in right corner. No shelf, other doors, can, artificial masonry or number baked in.

#### z2_kennel.png

- Rooms: 128
- Status: Preserved generation or final edit prompt
- In-game story description: Kennel
This room looks like it was once a kennel for a very large dog (some of the bones would fit a dinosaur). It apparently hasn't been used for a long time, as the dust is fairly thick all over. The only exit is northeast.
A gigantic dog collar, large enough for three rhinoceros-sized dogs, is lying amidst the debris.

> Use case: illustration-story. ONE first-person Zork II underground location background, in the reference game's detailed late 16-bit clustered pixel art, colored edges with limited black outlines, subdued slate and earth palette. Final game size 240x102; source rows 10..85 must contain every important entrance, its floor and its approach. ARCHITECTURAL RULES: establish one consistent eye level and floor plane. Trace continuous walkable ground from foreground THROUGH every traversable doorway; every door sill is FLUSH with that ground at its local depth and has visible floor just inside. NEVER put a vertical wall strip underneath a door opening, disconnect a path from its entrance, invent unexplained stairs/platforms, or make a human crawlway into an animal hole. Human routes have adult shoulder clearance and plausible headroom for their required posture. Elevation changes only as described by story. Entire environment remains UNDERGROUND, no outdoor sky or forest unless explicitly described. No invented extra entrances or fixed light sources. All portable items, creatures, characters and vehicles are separate runtime sprites: leave their supported space empty. Leave real near foreground floor for dropped items except explicitly airborne scenes. No text, UI, captions, border, logos or loose treasure. STORY AUTHORITY: Kennel
> This room looks like it was once a kennel for a very large dog (some of the bones would fit a dinosaur). It apparently hasn't been used for a long time, as the dust is fairly thick all over. The only exit is northeast.
> A gigantic dog collar, large enough for three rhinoceros-sized dogs, is lying amidst the debris.
> COMPOSITION: A large ancient kennel for a truly HUGE dog. Dinosaur-sized old chewed bones along edges, deep dust and scratches. ONE northeast passage at right, floor continuous through it. Leave cleared near foreground for gigantic dog collar, drawn separately. Match the neighboring gray limestone quarry/Menhir Room. No dog, collar, furniture, other exits or door at raised height.

#### z2_marble_stairway.png

- Rooms: 240
- Status: Preserved generation or final edit prompt
- In-game story description: Stairway
A marble stairway leads down into the gloom and a passage leads north.

> Use case: illustration-story. ONE first-person Zork II underground location background, in the reference game's detailed late 16-bit clustered pixel art, colored edges with limited black outlines, subdued slate and earth palette. Final game size 240x102; source rows 10..85 must contain every important entrance, its floor and its approach. ARCHITECTURAL RULES: establish one consistent eye level and floor plane. Trace continuous walkable ground from foreground THROUGH every traversable doorway; every door sill is FLUSH with that ground at its local depth and has visible floor just inside. NEVER put a vertical wall strip underneath a door opening, disconnect a path from its entrance, invent unexplained stairs/platforms, or make a human crawlway into an animal hole. Human routes have adult shoulder clearance and plausible headroom for their required posture. Elevation changes only as described by story. Entire environment remains UNDERGROUND, no outdoor sky or forest unless explicitly described. No invented extra entrances or fixed light sources. All portable items, creatures, characters and vehicles are separate runtime sprites: leave their supported space empty. Leave real near foreground floor for dropped items except explicitly airborne scenes. No text, UI, captions, border, logos or loose treasure.
> Story room240 Stairway: A marble stairway leads DOWN into the gloom and a passage leads NORTH. First-person from a real upper landing. Show a clear flight of pale marble steps descending at right into shadow, with continuous side walls and supported risers. A full adult-size level passage at left leads north off the SAME landing. No columns, torches, furnishings, outdoors or other doors.

#### z2_angled_entry.png

- Rooms: 19
- Status: Preserved generation or final edit prompt
- In-game story description: Oddly-angled Room
This is a room with oddly angled walls and passages in all directions. The walls are made of some glassy substance.
A marble stairway leads upward.

> Use case: illustration-story. ONE first-person Zork II underground location background, in the reference game's detailed late 16-bit clustered pixel art, colored edges with limited black outlines, subdued slate and earth palette. Final game size 240x102; source rows 10..85 must contain every important entrance, its floor and its approach. ARCHITECTURAL RULES: establish one consistent eye level and floor plane. Trace continuous walkable ground from foreground THROUGH every traversable doorway; every door sill is FLUSH with that ground at its local depth and has visible floor just inside. NEVER put a vertical wall strip underneath a door opening, disconnect a path from its entrance, invent unexplained stairs/platforms, or make a human crawlway into an animal hole. Human routes have adult shoulder clearance and plausible headroom for their required posture. Elevation changes only as described by story. Entire environment remains UNDERGROUND, no outdoor sky or forest unless explicitly described. No invented extra entrances or fixed light sources. All portable items, creatures, characters and vehicles are separate runtime sprites: leave their supported space empty. Leave real near foreground floor for dropped items except explicitly airborne scenes. No text, UI, captions, border, logos or loose treasure.
> Story room19 Oddly-angled Room: oddly angled walls and passages in ALL directions; walls made of some glassy substance. A MARBLE STAIRWAY leads UPWARD. Compact angular dark slate and green glass-like stone walls meet at skew angles, multiple human-size passages with continuous same-level floors. At left a supported pale marble staircase rises from this room's real floor up into shadow. Enough headroom above steps. No floor diamond, club, stars, bright neon, props or secret door YET.

#### z2_angled_west.png

- Rooms: 202
- Status: Preserved generation or final edit prompt
- In-game story description: Oddly-angled Room
This is a room with oddly angled walls and passages in all directions. The walls are made of some glassy substance.
On the floor is a very small diamond shaped window which is flickering dimly.
A long wooden club lies on the ground near the diamond-shaped window. The club is curiously burned at the thick end.

> Use case: illustration-story. ONE first-person Zork II underground location background, in the reference game's detailed late 16-bit clustered pixel art, colored edges with limited black outlines, subdued slate and earth palette. Final game size 240x102; source rows 10..85 must contain every important entrance, its floor and its approach. ARCHITECTURAL RULES: establish one consistent eye level and floor plane. Trace continuous walkable ground from foreground THROUGH every traversable doorway; every door sill is FLUSH with that ground at its local depth and has visible floor just inside. NEVER put a vertical wall strip underneath a door opening, disconnect a path from its entrance, invent unexplained stairs/platforms, or make a human crawlway into an animal hole. Human routes have adult shoulder clearance and plausible headroom for their required posture. Elevation changes only as described by story. Entire environment remains UNDERGROUND, no outdoor sky or forest unless explicitly described. No invented extra entrances or fixed light sources. All portable items, creatures, characters and vehicles are separate runtime sprites: leave their supported space empty. Leave real near foreground floor for dropped items except explicitly airborne scenes. No text, UI, captions, border, logos or loose treasure.
> New connected room in this exact glassy dark green-slate oddly angled maze, story walls made of glassy substance, passages in all directions. A central broad tilted trapezoidal passage and small narrow right turn, left wall forms a long angled wedge. West progression room202. REMOVE ALL STAIRS from reference; these rooms have NO stairs. All passage thresholds meet one continuous flat floor with normal adult clearance. No floating openings or skewed staircases. Leave center floor near native x120 sourcey72 blank for small runtime diamond window overlay. No baked window, club, objects, symbols or bright glowing lights.

#### z2_angled_southeast.png

- Rooms: 121
- Status: Preserved generation or final edit prompt
- In-game story description: Oddly-angled Room
This is a room with oddly angled walls and passages in all directions. The walls are made of some glassy substance.
On the floor is a very small diamond shaped window which is dimly glowing.

> Use case: illustration-story. ONE first-person Zork II underground location background, in the reference game's detailed late 16-bit clustered pixel art, colored edges with limited black outlines, subdued slate and earth palette. Final game size 240x102; source rows 10..85 must contain every important entrance, its floor and its approach. ARCHITECTURAL RULES: establish one consistent eye level and floor plane. Trace continuous walkable ground from foreground THROUGH every traversable doorway; every door sill is FLUSH with that ground at its local depth and has visible floor just inside. NEVER put a vertical wall strip underneath a door opening, disconnect a path from its entrance, invent unexplained stairs/platforms, or make a human crawlway into an animal hole. Human routes have adult shoulder clearance and plausible headroom for their required posture. Elevation changes only as described by story. Entire environment remains UNDERGROUND, no outdoor sky or forest unless explicitly described. No invented extra entrances or fixed light sources. All portable items, creatures, characters and vehicles are separate runtime sprites: leave their supported space empty. Leave real near foreground floor for dropped items except explicitly airborne scenes. No text, UI, captions, border, logos or loose treasure.
> New connected room in this exact glassy dark green-slate oddly angled maze, story walls made of glassy substance, passages in all directions. A broad diagonal wall fills middle right, passages left and far right and a rear skew opening. Southeast progression room121. REMOVE ALL STAIRS from reference; these rooms have NO stairs. All passage thresholds meet one continuous flat floor with normal adult clearance. No floating openings or skewed staircases. Leave center floor near native x120 sourcey72 blank for small runtime diamond window overlay. No baked window, club, objects, symbols or bright glowing lights.

#### z2_angled_northeast.png

- Rooms: 242
- Status: Preserved generation or final edit prompt
- In-game story description: Oddly-angled Room
This is a room with oddly angled walls and passages in all directions. The walls are made of some glassy substance.
On the floor is a very small diamond shaped window which is glowing.

> Use case: illustration-story. ONE first-person Zork II underground location background, in the reference game's detailed late 16-bit clustered pixel art, colored edges with limited black outlines, subdued slate and earth palette. Final game size 240x102; source rows 10..85 must contain every important entrance, its floor and its approach. ARCHITECTURAL RULES: establish one consistent eye level and floor plane. Trace continuous walkable ground from foreground THROUGH every traversable doorway; every door sill is FLUSH with that ground at its local depth and has visible floor just inside. NEVER put a vertical wall strip underneath a door opening, disconnect a path from its entrance, invent unexplained stairs/platforms, or make a human crawlway into an animal hole. Human routes have adult shoulder clearance and plausible headroom for their required posture. Elevation changes only as described by story. Entire environment remains UNDERGROUND, no outdoor sky or forest unless explicitly described. No invented extra entrances or fixed light sources. All portable items, creatures, characters and vehicles are separate runtime sprites: leave their supported space empty. Leave real near foreground floor for dropped items except explicitly airborne scenes. No text, UI, captions, border, logos or loose treasure.
> New connected room in this exact glassy dark green-slate oddly angled maze, story walls made of glassy substance, passages in all directions. Tall leaning glassy wall facet at left, large central angled opening with a smaller right-hand passage. Northeast progression room242. REMOVE ALL STAIRS from reference; these rooms have NO stairs. All passage thresholds meet one continuous flat floor with normal adult clearance. No floating openings or skewed staircases. Leave center floor near native x120 sourcey72 blank for small runtime diamond window overlay. No baked window, club, objects, symbols or bright glowing lights.

**Shared room/state note:** Rooms 95, 142, 185 and 226 use this same base scene as room 242. All Oddly-angled Rooms except the stairway room 19 have the small diamond floor window. `src/room_visuals.c` draws that window over the background: global 58 selects the dark-to-brightly-glowing states, and global 13 selects the “glowing serenely” state. Do not bake the window into the background.

#### z2_angled_northwest.png

- Rooms: 75
- Status: Preserved generation or final edit prompt
- In-game story description: Oddly-angled Room
This is a room with oddly angled walls and passages in all directions. The walls are made of some glassy substance.
On the floor is a very small diamond shaped window which is glowing brightly.

> Use case: illustration-story. ONE first-person Zork II underground location background, in the reference game's detailed late 16-bit clustered pixel art, colored edges with limited black outlines, subdued slate and earth palette. Final game size 240x102; source rows 10..85 must contain every important entrance, its floor and its approach. ARCHITECTURAL RULES: establish one consistent eye level and floor plane. Trace continuous walkable ground from foreground THROUGH every traversable doorway; every door sill is FLUSH with that ground at its local depth and has visible floor just inside. NEVER put a vertical wall strip underneath a door opening, disconnect a path from its entrance, invent unexplained stairs/platforms, or make a human crawlway into an animal hole. Human routes have adult shoulder clearance and plausible headroom for their required posture. Elevation changes only as described by story. Entire environment remains UNDERGROUND, no outdoor sky or forest unless explicitly described. No invented extra entrances or fixed light sources. All portable items, creatures, characters and vehicles are separate runtime sprites: leave their supported space empty. Leave real near foreground floor for dropped items except explicitly airborne scenes. No text, UI, captions, border, logos or loose treasure.
> New connected room in this exact glassy dark green-slate oddly angled maze, story walls made of glassy substance, passages in all directions. Low broad glassy wedge wall in middle left, broad right and far-left passages, narrow rear opening. Northwest progression room75. REMOVE ALL STAIRS from reference; these rooms have NO stairs. All passage thresholds meet one continuous flat floor with normal adult clearance. No floating openings or skewed staircases. Leave center floor near native x120 sourcey72 blank for small runtime diamond window overlay. No baked window, club, objects, symbols or bright glowing lights.

#### z2_landing.png

- Rooms: 230
- Status: Preserved generation or final edit prompt
- In-game story description: Landing
Beyond the door is a roughly hewn staircase leading down into darkness. The landing on which you stand is covered with carefully drawn magical runes like those sketched upon the workbench of the Wizard of Frobozz. These have been overlaid with sweeping green lines of enormous power, which undulate back and forth across the landing. The wand begins to vibrate in harmony with the motion of the lines. You feel yourself compelled downward, and you yield, stepping onto the staircase. As you pass the green lines, they flare and disappear with a burst of light, and you tumble down the staircase!

At the bottom, a vast red-lit hall stretches off into the distance. Sinister statues guard the entrance to a dimly visible room far ahead. With courage and cunning you have conquered the Wizard of Frobozz and become the master of his domain, but the final challenge awaits!

(The ultimate adventure concludes in "Zork III: The Dungeon Master".)

Your score would be 400 (total of 400 points), in 419 moves.
This score gives you the rank of Master Adventurer.

Would you like to restart the game from the beginning, restore a saved game position, or end this session of the game?
(Type RESTART, RESTORE, or QUIT):

> Use case: illustration-story. ONE first-person Zork II underground location background, in the reference game's detailed late 16-bit clustered pixel art, colored edges with limited black outlines, subdued slate and earth palette. Final game size 240x102; source rows 10..85 must contain every important entrance, its floor and its approach. ARCHITECTURAL RULES: establish one consistent eye level and floor plane. Trace continuous walkable ground from foreground THROUGH every traversable doorway; every door sill is FLUSH with that ground at its local depth and has visible floor just inside. NEVER put a vertical wall strip underneath a door opening, disconnect a path from its entrance, invent unexplained stairs/platforms, or make a human crawlway into an animal hole. Human routes have adult shoulder clearance and plausible headroom for their required posture. Elevation changes only as described by story. Entire environment remains UNDERGROUND, no outdoor sky or forest unless explicitly described. No invented extra entrances or fixed light sources. All portable items, creatures, characters and vehicles are separate runtime sprites: leave their supported space empty. Leave real near foreground floor for dropped items except explicitly airborne scenes. No text, UI, captions, border, logos or loose treasure.
> Zork II finale room230 LANDING. Original story: Beyond the south secret door a roughly hewn staircase leads DOWN into darkness. Landing covered with carefully drawn magical runes overlaid by sweeping GREEN lines. As the player passes, the green lines flare and disappear and they tumble DOWN. At BOTTOM a vast RED-LIT HALL stretches into distance; sinister statues guard entrance to dim room far ahead. Compose view from a modest rough rock upper landing: bottom-left/sourcey70..85 visible landing with dim etched abstract runes, center/right a clearly DESCENDING broad rough stone stairway leading AWAY AND DOWN into much lower red-lit hall visible in distance. Eye line and side wall tops descend along stairs; do NOT depict upward risers toward a raised distant door. Far end of red hall tiny paired guardians matching attached reference stone giants on grounded plinths. No living characters or collectible props. No bright green barrier because it has disappeared at terminal state; only faded traces on landing. Preserve full approach and top stair within source rows10..85.

#### z2_mist_red.png

- Rooms: 224 (Room of Red Mist)
- Status: Approved ImageGen edit: clarified the curved crystalline sphere shell and red mist while keeping the small room and westward blue haze visible through it.

- In-game story pairing (bundled story text):

  > You are inside a huge crystalline sphere filled with thin red mist. The mist becomes blue to the west.
  > You strain to look out through the mist...
  > You see a small room with a sign on the wall, but it is too blurry to read.

> Use case: illustration-story. ONE first-person Zork II underground location background, in the reference game's detailed late 16-bit clustered pixel art, colored edges with limited black outlines, subdued slate and earth palette. Final game size 240x102; source rows 10..85 must contain every important entrance, its floor and its approach. ARCHITECTURAL RULES: establish one consistent eye level and floor plane. Trace continuous walkable ground from foreground THROUGH every traversable doorway; every door sill is FLUSH with that ground at its local depth and has visible floor just inside. NEVER put a vertical wall strip underneath a door opening, disconnect a path from its entrance, invent unexplained stairs/platforms, or make a human crawlway into an animal hole. Human routes have adult shoulder clearance and plausible headroom for their required posture. Elevation changes only as described by story. Entire environment remains UNDERGROUND, no outdoor sky or forest unless explicitly described. No invented extra entrances or fixed light sources. All portable items, creatures, characters and vehicles are separate runtime sprites: leave their supported space empty. Leave real near foreground floor for dropped items except explicitly airborne scenes. No text, UI, captions, border, logos or loose treasure.
> Story: You are INSIDE a HUGE CRYSTALLINE SPHERE filled with thin red mist. The mist becomes blue to the WEST. First-person interior camera encircled by a curved faceted transparent shell, softly suggested by arcs across the upper and side edges. Beyond hazy curved glass, a SMALL plain stone room with a tiny BLURRY unreadable rectangular sign. No legible text. The WEST left edge is a narrow MIST corridor tinted blue, connected to the spherical interior, not a floating masonry door. No ordinary foreground floor, furniture INSIDE sphere, characters, props, labels or interface. Match pixel materials of reference but radically different mystical spherical setting, not reuse a hall.

#### z2_mist_blue.png

- Rooms: 227 (Room of Blue Mist)
- Status: Approved ImageGen edit: clarified the curved crystalline sphere shell and blue mist while preserving the oak door, large table, and westward white haze.

- In-game story pairing (bundled story text):

  > You are inside a huge crystalline sphere filled with thin blue mist. The mist becomes white to the west.
  > You strain to look out through the mist...
  > You look out into a large, dreary room with a great door and a huge table. There is an odd glow to the mist.

> Use case: illustration-story. ONE first-person Zork II underground location background, in the reference game's detailed late 16-bit clustered pixel art, colored edges with limited black outlines, subdued slate and earth palette. Final game size 240x102; source rows 10..85 must contain every important entrance, its floor and its approach. ARCHITECTURAL RULES: establish one consistent eye level and floor plane. Trace continuous walkable ground from foreground THROUGH every traversable doorway; every door sill is FLUSH with that ground at its local depth and has visible floor just inside. NEVER put a vertical wall strip underneath a door opening, disconnect a path from its entrance, invent unexplained stairs/platforms, or make a human crawlway into an animal hole. Human routes have adult shoulder clearance and plausible headroom for their required posture. Elevation changes only as described by story. Entire environment remains UNDERGROUND, no outdoor sky or forest unless explicitly described. No invented extra entrances or fixed light sources. All portable items, creatures, characters and vehicles are separate runtime sprites: leave their supported space empty. Leave real near foreground floor for dropped items except explicitly airborne scenes. No text, UI, captions, border, logos or loose treasure.
> Story: You are INSIDE a HUGE CRYSTALLINE SPHERE filled with thin blue mist. The mist becomes white to the WEST. First-person interior camera encircled by a curved faceted transparent shell, softly suggested by arcs across the upper and side edges. Beyond hazy curved glass, a LARGE dreary room, a great OAK DOOR at left and a HUGE table at right, distorted by an odd blue glow. The WEST left edge is a narrow MIST corridor tinted white, connected to the spherical interior, not a floating masonry door. No ordinary foreground floor, furniture INSIDE sphere, characters, props, labels or interface. Match pixel materials of reference but radically different mystical spherical setting, not reuse a hall.

#### z2_mist_white.png

- Rooms: 228 (Room of White Mist)
- Status: Preserved generation or final edit prompt

- In-game story pairing (bundled story text):

  > You are inside a huge crystalline sphere filled with thin white mist. The mist becomes black to the west.
  > You strain to look out through the mist...
  > A strange blurry room is barely visible.

> Use case: illustration-story. ONE first-person Zork II underground location background, in the reference game's detailed late 16-bit clustered pixel art, colored edges with limited black outlines, subdued slate and earth palette. Final game size 240x102; source rows 10..85 must contain every important entrance, its floor and its approach. ARCHITECTURAL RULES: establish one consistent eye level and floor plane. Trace continuous walkable ground from foreground THROUGH every traversable doorway; every door sill is FLUSH with that ground at its local depth and has visible floor just inside. NEVER put a vertical wall strip underneath a door opening, disconnect a path from its entrance, invent unexplained stairs/platforms, or make a human crawlway into an animal hole. Human routes have adult shoulder clearance and plausible headroom for their required posture. Elevation changes only as described by story. Entire environment remains UNDERGROUND, no outdoor sky or forest unless explicitly described. No invented extra entrances or fixed light sources. All portable items, creatures, characters and vehicles are separate runtime sprites: leave their supported space empty. Leave real near foreground floor for dropped items except explicitly airborne scenes. No text, UI, captions, border, logos or loose treasure.
> Story: You are INSIDE a HUGE CRYSTALLINE SPHERE filled with thin white mist. The mist becomes black to the WEST. First-person interior camera encircled by a curved faceted transparent shell, softly suggested by arcs across the upper and side edges. Beyond hazy curved glass, only an unrecognizable vague blurry room silhouette. The WEST left edge is a narrow MIST corridor tinted black, connected to the spherical interior, not a floating masonry door. No ordinary foreground floor, furniture INSIDE sphere, characters, props, labels or interface. Match pixel materials of reference but radically different mystical spherical setting, not reuse a hall.

#### z2_pool_dry.png

- Rooms: 82 (Pool Room; evaporated state)
- Status: Preserved generation or final edit prompt

- In-game story pairing (bundled story text):

  > This is a large room, one half of which is depressed. Salty water flows from a large leak in the ceiling. The only exit is to the west.
  > Most of the pool evaporates, revealing a (slightly damp but still valuable) package of rare candies. The red cake must be pretty strong stuff, since it remains intact!

> Use case: illustration-story. ONE first-person Zork II underground location background, in the reference game's detailed late 16-bit clustered pixel art, colored edges with limited black outlines, subdued slate and earth palette. Final game size 240x102; source rows 10..85 must contain every important entrance, its floor and its approach. ARCHITECTURAL RULES: establish one consistent eye level and floor plane. Trace continuous walkable ground from foreground THROUGH every traversable doorway; every door sill is FLUSH with that ground at its local depth and has visible floor just inside. NEVER put a vertical wall strip underneath a door opening, disconnect a path from its entrance, invent unexplained stairs/platforms, or make a human crawlway into an animal hole. Human routes have adult shoulder clearance and plausible headroom for their required posture. Elevation changes only as described by story. Entire environment remains UNDERGROUND, no outdoor sky or forest unless explicitly described. No invented extra entrances or fixed light sources. All portable items, creatures, characters and vehicles are separate runtime sprites: leave their supported space empty. Leave real near foreground floor for dropped items except explicitly airborne scenes. No text, UI, captions, border, logos or loose treasure.
> EDIT STATE ONLY: Only change the pool into an empty broad depressed floor basin, wet but without standing water. The candied goodies formerly submerged are separate sprite, DO NOT DRAW them. Keep room, camera and WEST left arch unchanged. Story: a large room with half the floor depressed; salty water leaks from CEILING. Replace invented back window with plain damp stone wall, remove decorative wall lamps, make ceiling leak a narrow trickle falling into dry basin. No other exit, shelf, cakes or flask.

#### z2_ice_melted.png

- Rooms: 161 (Ice Room; melted state)
- Status: Preserved generation or final edit prompt

- In-game story pairing (bundled story text):

  > This is a large hall of ancient lava, since worn smooth by the movement of a glacier. A large passage exits to the east and an upward lava tube is at the top of a jumble of fallen rocks. A mass of ice fills the western half of the room.
  > The dragon's gout of flame washes over the ice, which melts rapidly, sending out torrents of water and a huge cloud of steam.

> Use case: illustration-story. ONE first-person Zork II underground location background, in the reference game's detailed late 16-bit clustered pixel art, colored edges with limited black outlines, subdued slate and earth palette. Final game size 240x102; source rows 10..85 must contain every important entrance, its floor and its approach. ARCHITECTURAL RULES: establish one consistent eye level and floor plane. Trace continuous walkable ground from foreground THROUGH every traversable doorway; every door sill is FLUSH with that ground at its local depth and has visible floor just inside. NEVER put a vertical wall strip underneath a door opening, disconnect a path from its entrance, invent unexplained stairs/platforms, or make a human crawlway into an animal hole. Human routes have adult shoulder clearance and plausible headroom for their required posture. Elevation changes only as described by story. Entire environment remains UNDERGROUND, no outdoor sky or forest unless explicitly described. No invented extra entrances or fixed light sources. All portable items, creatures, characters and vehicles are separate runtime sprites: leave their supported space empty. Leave real near foreground floor for dropped items except explicitly airborne scenes. No text, UI, captions, border, logos or loose treasure.
> EDIT STATE ONLY: The entire massive glacier blocking the WEST left passage has melted away. Reveal a normal full adult-sized west passage through dark volcanic rock, continuous smooth damp floor from foreground into the passage, with wisps of STEAM and scorch marks. Keep camera, right EAST passage and upward lava tube with rock scramble fixed. No residual ice boulder blocking passage, no fire, lava, characters or props.

#### z2_marble_open.png

- Rooms: 30 (Marble Hall; eastern passage revealed)
- Status: Preserved generation or final edit prompt

- In-game story pairing (bundled story text):

  > This is an arched hall of fine marble. The hall stops abruptly to the north at a ford across a stream, where the marble is cracked and broken. Perhaps a flood or collapse of the cave was responsible. To the south the hall opens into a large room. There is rather annoying whirring sound coming from that room.
  > The princess presses a loose piece of marble in the wall and a large section of the wall slides away, revealing a passage to the east. She enters it.

> Use case: illustration-story. ONE first-person Zork II underground location background, in the reference game's detailed late 16-bit clustered pixel art, colored edges with limited black outlines, subdued slate and earth palette. Final game size 240x102; source rows 10..85 must contain every important entrance, its floor and its approach. ARCHITECTURAL RULES: establish one consistent eye level and floor plane. Trace continuous walkable ground from foreground THROUGH every traversable doorway; every door sill is FLUSH with that ground at its local depth and has visible floor just inside. NEVER put a vertical wall strip underneath a door opening, disconnect a path from its entrance, invent unexplained stairs/platforms, or make a human crawlway into an animal hole. Human routes have adult shoulder clearance and plausible headroom for their required posture. Elevation changes only as described by story. Entire environment remains UNDERGROUND, no outdoor sky or forest unless explicitly described. No invented extra entrances or fixed light sources. All portable items, creatures, characters and vehicles are separate runtime sprites: leave their supported space empty. Leave real near foreground floor for dropped items except explicitly airborne scenes. No text, UI, captions, border, logos or loose treasure.
> EDIT ONLY SPECIFIED PUZZLE STATE: Only change SECRET PASSAGE: EAST right-side marble wall panel now slides aside revealing a normal human-size passage to underground cavern GARDEN. Floor FLUSH with marble approach; white gravel and hedge visible INSIDE moss-lit dark cavern, no outdoor forest or sky. Keep left arch, northern stream ford and everything else fixed. No princess, unicorn, brick or props.

#### z2_tiny_open.png

- Rooms: 46 (Tiny Room; oak door open)
- Status: Preserved generation or final edit prompt

- In-game story pairing (bundled story text):

  > This is a tiny room carved out of the wall of the ravine. There is an exit down a precarious climb. On the north side of the room is a massive wooden door, which has a small window barred with iron. A formidable bolt lock is set within the door frame. A keyhole covered by a thin metal lid lies within the lock.
  > The door is open.

> Use case: illustration-story. ONE first-person Zork II underground location background, in the reference game's detailed late 16-bit clustered pixel art, colored edges with limited black outlines, subdued slate and earth palette. Final game size 240x102; source rows 10..85 must contain every important entrance, its floor and its approach. ARCHITECTURAL RULES: establish one consistent eye level and floor plane. Trace continuous walkable ground from foreground THROUGH every traversable doorway; every door sill is FLUSH with that ground at its local depth and has visible floor just inside. NEVER put a vertical wall strip underneath a door opening, disconnect a path from its entrance, invent unexplained stairs/platforms, or make a human crawlway into an animal hole. Human routes have adult shoulder clearance and plausible headroom for their required posture. Elevation changes only as described by story. Entire environment remains UNDERGROUND, no outdoor sky or forest unless explicitly described. No invented extra entrances or fixed light sources. All portable items, creatures, characters and vehicles are separate runtime sprites: leave their supported space empty. Leave real near foreground floor for dropped items except explicitly airborne scenes. No text, UI, captions, border, logos or loose treasure.
> EDIT ONLY THIS STATE: The same oak door is OPEN so the view looks into the Dreary Room. It swings AWAY from the Tiny Room camera into Dreary Room, visibly attached at the east/right jamb, with the barred window embedded in the panel. Preserve a clear walking opening and make this the same door seen from the reverse camera. A continuous same-level floor continues through the full human-size doorway; do not add a sill wall. View of empty reverse room, no sphere, mat, keys or characters.
> Preserve the image's layout, perspective, materials and unchanged architecture exactly. Final240x102 native. No new props.

#### z2_dreary_open.png

- Rooms: 59 (Dreary Room; oak door open)
- Status: Preserved generation or final edit prompt

- In-game story pairing (bundled story text):

  > This is a small and rather dreary room, eerily illuminated by a red glow emanating from a crack in one wall. The light falls upon a dusty wooden table in the center of the room. On the south side of the room is a massive wooden door, which has a small window barred with iron. A formidable bolt lock is set within the door frame. A keyhole lies within the lock. A rusty iron key is in place within the keyhole.
  > The door is open.
  > In the center of the table sits a blue crystal sphere.

> Use case: illustration-story. ONE first-person Zork II underground location background, in the reference game's detailed late 16-bit clustered pixel art, colored edges with limited black outlines, subdued slate and earth palette. Final game size 240x102; source rows 10..85 must contain every important entrance, its floor and its approach. ARCHITECTURAL RULES: establish one consistent eye level and floor plane. Trace continuous walkable ground from foreground THROUGH every traversable doorway; every door sill is FLUSH with that ground at its local depth and has visible floor just inside. NEVER put a vertical wall strip underneath a door opening, disconnect a path from its entrance, invent unexplained stairs/platforms, or make a human crawlway into an animal hole. Human routes have adult shoulder clearance and plausible headroom for their required posture. Elevation changes only as described by story. Entire environment remains UNDERGROUND, no outdoor sky or forest unless explicitly described. No invented extra entrances or fixed light sources. All portable items, creatures, characters and vehicles are separate runtime sprites: leave their supported space empty. Leave real near foreground floor for dropped items except explicitly airborne scenes. No text, UI, captions, border, logos or loose treasure.
> EDIT ONLY THIS STATE: The same oak door at LEFT is OPEN so the view looks into Tiny Room. Its leaf swings TOWARD the Dreary Room camera, into this room, attached at the west/left jamb; this is the reverse view of the same door, whose leaf swings away from the Tiny Room camera. The barred window stays in the panel. Keep the table, red-glowing crack, unchanged walls and camera fixed. Continuous same-level floor through doorway; no mat, sphere, keys, characters.
> Preserve the image's layout, perspective, materials and unchanged architecture exactly. Final240x102 native. No new props.

#### z2_guarded_open.png

- Rooms: 28 (Guarded Room; south door open)
- Status: Preserved final generation or edit prompt
- References: assets/z2_guarded_open.png, assets/z2_workshop.png
- Story/composition: Image1 is EDIT TARGET; image2 is the actual room BEYOND the open door. Preserve door's same left-side attachment, swing AWAY into Workshop, same weathered oak face, round lizard inset, door position and all Guarded Room architecture. Change ONLY what is seen THROUGH the doorway: recognizable WARM reddish stone entry hall of Wizard's Workshop, matching image2's broad arches and pillars, with corridors west/south beyond. Not generic cool stone corridor. Continuous same-level floor directly into that hall. Show the destination at plausible distance/perspective, not a framed flat painting. No invented workshop machinery, furnishings, torches or doors. Preserve empty round inset for runtime lizard head.

- In-game story pairing (bundled story text):

  > This room is cobwebby and musty, but tracks in the dust show that it has seen visitors recently. At the south end of the room is a stained and battered (but very strong-looking) door. To the north, a corridor exits.
  > The door is open.
  > A sleepy-looking lizard head is mounted on the door.

> Use case: precise-object-edit. Production Zork GBA background, detailed late16-bit pixel clusters, colored edges, limited black linework. Final240x102, source rows10..85 visible. This is ONE physical connecting door seen from opposite rooms. Door identity: heavy battered stained dark-brown vertical oak planks, rounded arch top fitted to stone arch, two restrained dull iron reinforcement bands at matching upper/lower positions, same worn wood and thickness. The round inset and living lizard are on the Guarded Room face; Workshop reverse has the same construction, seen from behind. No new hardware. Door thresholds meet a continuous same-level floor; no wall strip or extra steps. Preserve all architecture OUTSIDE the named door/through-view. No props or character sprites baked in, text or UI.
> Image1 is EDIT TARGET; image2 is the actual room BEYOND the open door. Preserve door's same left-side attachment, swing AWAY into Workshop, same weathered oak face, round lizard inset, door position and all Guarded Room architecture. Change ONLY what is seen THROUGH the doorway: recognizable WARM reddish stone entry hall of Wizard's Workshop, matching image2's broad arches and pillars, with corridors west/south beyond. Not generic cool stone corridor. Continuous same-level floor directly into that hall. Show the destination at plausible distance/perspective, not a framed flat painting. No invented workshop machinery, furnishings, torches or doors. Preserve empty round inset for runtime lizard head.

#### z2_safe_blast.png

- Rooms: 182 (Dusty Room; safe blasted)
- Status: Preserved generation or final edit prompt

- In-game story pairing (bundled story text):

  > You are in a dusty old room which is featureless, except for an exit on the north side.
  > On the far wall is a rusty box, whose door has been blown off.
  > The room is cluttered with debris from an explosion. The walls seem ready to collapse.
  > The excessively gaudy crown of Lord Dimwit Flathead sits in the safe.

> Use case: illustration-story. ONE first-person Zork II underground location background, in the reference game's detailed late 16-bit clustered pixel art, colored edges with limited black outlines, subdued slate and earth palette. Final game size 240x102; source rows 10..85 must contain every important entrance, its floor and its approach. ARCHITECTURAL RULES: establish one consistent eye level and floor plane. Trace continuous walkable ground from foreground THROUGH every traversable doorway; every door sill is FLUSH with that ground at its local depth and has visible floor just inside. NEVER put a vertical wall strip underneath a door opening, disconnect a path from its entrance, invent unexplained stairs/platforms, or make a human crawlway into an animal hole. Human routes have adult shoulder clearance and plausible headroom for their required posture. Elevation changes only as described by story. Entire environment remains UNDERGROUND, no outdoor sky or forest unless explicitly described. No invented extra entrances or fixed light sources. All portable items, creatures, characters and vehicles are separate runtime sprites: leave their supported space empty. Leave real near foreground floor for dropped items except explicitly airborne scenes. No text, UI, captions, border, logos or loose treasure.
> EDIT ONLY SPECIFIED PUZZLE STATE: Only change safe after explosion: safe front door blown off, OPEN dark interior with small EMPTY bottom shelf for separate crown/card sprites, scattered blasted heavy iron door pieces and dusty debris at its base. Preserve rock room, same safe box position native x155..194 sourcey30..59, camera, floor and lighting. No treasure, brick, fuse, smoke or fire baked in. No hole above safe; front door is removed.

#### z2_crypt_dark.png

- Rooms: 125 (Crypt; lamp extinguished)
- Status: Preserved generation or final edit prompt

- In-game story pairing (bundled story text):

  > The room contains the earthly remains of the mighty Flatheads, twelve somewhat flat heads mounted securely on poles. While the room might be expected to contain funerary urns or other evidence of the ritual practices of the ancient Zorkers, it is empty of all such objects. There is writing carved on the crypt. The only apparent exit is to the north through the door to the anteroom. The door is open.
  > It is dark, but on the south wall is a faint outline of a rectangle, as though light were shining around a doorway. You can also make out a faintly glowing letter in the center of this area. It might be an "F".

> Use case: illustration-story. ONE first-person Zork II underground location background, in the reference game's detailed late 16-bit clustered pixel art, colored edges with limited black outlines, subdued slate and earth palette. Final game size 240x102; source rows 10..85 must contain every important entrance, its floor and its approach. ARCHITECTURAL RULES: establish one consistent eye level and floor plane. Trace continuous walkable ground from foreground THROUGH every traversable doorway; every door sill is FLUSH with that ground at its local depth and has visible floor just inside. NEVER put a vertical wall strip underneath a door opening, disconnect a path from its entrance, invent unexplained stairs/platforms, or make a human crawlway into an animal hole. Human routes have adult shoulder clearance and plausible headroom for their required posture. Elevation changes only as described by story. Entire environment remains UNDERGROUND, no outdoor sky or forest unless explicitly described. No invented extra entrances or fixed light sources. All portable items, creatures, characters and vehicles are separate runtime sprites: leave their supported space empty. Leave real near foreground floor for dropped items except explicitly airborne scenes. No text, UI, captions, border, logos or loose treasure.
> Change only lighting / secret doorway state of this exact Crypt. DARK STATE: All light sources extinguished. Almost entirely BLACK with the faint thin cool-green rectangular door OUTLINE ONLY at native x104..135 source y23..64. No room details, heads, floor or posts visible in darkness. Door remains shut. No lettering because the faint F is rendered by code. No bright portal, beams, fog, scene illumination or decorative runes.

#### z2_crypt_open.png

- Rooms: 125 (Crypt; north door open)
- Status: Preserved generation or final edit prompt

- In-game story pairing (bundled story text):

  > The room contains the earthly remains of the mighty Flatheads, twelve somewhat flat heads mounted securely on poles. While the room might be expected to contain funerary urns or other evidence of the ritual practices of the ancient Zorkers, it is empty of all such objects. There is writing carved on the crypt. The only apparent exit is to the north through the door to the anteroom. The door is open.

> Use case: illustration-story. ONE first-person Zork II underground location background, in the reference game's detailed late 16-bit clustered pixel art, colored edges with limited black outlines, subdued slate and earth palette. Final game size 240x102; source rows 10..85 must contain every important entrance, its floor and its approach. ARCHITECTURAL RULES: establish one consistent eye level and floor plane. Trace continuous walkable ground from foreground THROUGH every traversable doorway; every door sill is FLUSH with that ground at its local depth and has visible floor just inside. NEVER put a vertical wall strip underneath a door opening, disconnect a path from its entrance, invent unexplained stairs/platforms, or make a human crawlway into an animal hole. Human routes have adult shoulder clearance and plausible headroom for their required posture. Elevation changes only as described by story. Entire environment remains UNDERGROUND, no outdoor sky or forest unless explicitly described. No invented extra entrances or fixed light sources. All portable items, creatures, characters and vehicles are separate runtime sprites: leave their supported space empty. Leave real near foreground floor for dropped items except explicitly airborne scenes. No text, UI, captions, border, logos or loose treasure.
> EDIT ONLY SPECIFIED PUZZLE STATE: Only OPEN the concealed SOUTH door centered native x104..135, source y23..64. Show a BLACK human-size opening onto a level roughly hewn landing. No stairs visible from this view; the descending staircase is beyond the landing in darkness. Do not show ANY stair risers or upward staircase. Preserve all twelve flat heads on poles, floor, walls and lamplight; door threshold flush with foreground floor, unchanged camera.

#### z2_workshop_open.png

- Rooms: 45 (Wizard's Workshop; south door open)
- Status: Preserved final generation or edit prompt
- References: assets/z2_workshop_open.png, assets/z2_guarded_room.png, assets/z2_guarded_open.png
- Story/composition: Image1 is EDIT TARGET, images2/3 are identity and destination references. Edit ONLY the open NORTH doorway at right: same door as Guarded reference, swung INTO WORKSHOP towards viewer about85degrees, pivot at RIGHT jamb. Hinge pin/plates/barrels are hidden BEHIND stone frame and leaf; absolutely NO hinge hardware visible. Match worn oak plank color and iron-band design to Guarded door, viewed from its plain reverse side. THROUGH THE OPENING show the actual Guarded Room: dusty gray-green stone, cobwebbed upper corners, a small musty chamber, its north passage visible on far wall at depth. It must NOT show another warm repeated-arch Workshop corridor. Guarded floor continues directly through threshold. Keep Workshop's other two arches, reddish pillars, camera, floor and lighting unchanged.

- In-game story pairing (bundled story text):

  > You are standing in the entry hall of the Wizard's Workshop. Dark corridors lead west and south from here. The corridor to the west smells slightly of incense or candle smoke. The workshop door is open.

> Use case: precise-object-edit. Production Zork GBA background, detailed late16-bit pixel clusters, colored edges, limited black linework. Final240x102, source rows10..85 visible. This is ONE physical connecting door seen from opposite rooms. Door identity: heavy battered stained dark-brown vertical oak planks, rounded arch top fitted to stone arch, two restrained dull iron reinforcement bands at matching upper/lower positions, same worn wood and thickness. The round inset and living lizard are on the Guarded Room face; Workshop reverse has the same construction, seen from behind. No new hardware. Door thresholds meet a continuous same-level floor; no wall strip or extra steps. Preserve all architecture OUTSIDE the named door/through-view. No props or character sprites baked in, text or UI.
> Image1 is EDIT TARGET, images2/3 are identity and destination references. Edit ONLY the open NORTH doorway at right: same door as Guarded reference, swung INTO WORKSHOP towards viewer about85degrees, pivot at RIGHT jamb. Hinge pin/plates/barrels are hidden BEHIND stone frame and leaf; absolutely NO hinge hardware visible. Match worn oak plank color and iron-band design to Guarded door, viewed from its plain reverse side. THROUGH THE OPENING show the actual Guarded Room: dusty gray-green stone, cobwebbed upper corners, a small musty chamber, its north passage visible on far wall at depth. It must NOT show another warm repeated-arch Workshop corridor. Guarded floor continues directly through threshold. Keep Workshop's other two arches, reddish pillars, camera, floor and lighting unchanged.

#### z2_crypt_secret_open.png

- Rooms: 125 (Crypt; concealed south door open)
- Status: Preserved generation or final edit prompt

- In-game story pairing (bundled story text):

  > The room contains the earthly remains of the mighty Flatheads, twelve somewhat flat heads mounted securely on poles. While the room might be expected to contain funerary urns or other evidence of the ritual practices of the ancient Zorkers, it is empty of all such objects. There is writing carved on the crypt. The only apparent exit is to the north through the door to the anteroom. The door is open.
  > The secret door opens noiselessly.

> Use case: illustration-story. ONE first-person Zork II underground location background, in the reference game's detailed late 16-bit clustered pixel art, colored edges with limited black outlines, subdued slate and earth palette. Final game size 240x102; source rows 10..85 must contain every important entrance, its floor and its approach. ARCHITECTURAL RULES: establish one consistent eye level and floor plane. Trace continuous walkable ground from foreground THROUGH every traversable doorway; every door sill is FLUSH with that ground at its local depth and has visible floor just inside. NEVER put a vertical wall strip underneath a door opening, disconnect a path from its entrance, invent unexplained stairs/platforms, or make a human crawlway into an animal hole. Human routes have adult shoulder clearance and plausible headroom for their required posture. Elevation changes only as described by story. Entire environment remains UNDERGROUND, no outdoor sky or forest unless explicitly described. No invented extra entrances or fixed light sources. All portable items, creatures, characters and vehicles are separate runtime sprites: leave their supported space empty. Leave real near foreground floor for dropped items except explicitly airborne scenes. No text, UI, captions, border, logos or loose treasure.
> Change only lighting / secret doorway state of this exact Crypt. DARK OPEN STATE: All light sources extinguished, but concealed SOUTH door now OPEN at native x104..135 source y23..64. Nearly black canvas, faint greenish door edges and a barely visible first rough step just through the human-size opening. Darkness conceals all heads, floor, room walls and posts. No F lettering. Keep original camera and doorway position; do not light the room.

#### z2_angled_entry_open.png

- Rooms: 19 / 202 (Oddly-angled Room; secret passage open)
- Status: Preserved generation or final edit prompt

- In-game story pairing (bundled story text):

  > A marble stairway leads upward. The floor has swung down at the end of the stairway to reveal a secret passage leading down into unrelieved darkness.

> Use case: illustration-story. ONE first-person Zork II underground location background, in the reference game's detailed late 16-bit clustered pixel art, colored edges with limited black outlines, subdued slate and earth palette. Final game size 240x102; source rows 10..85 must contain every important entrance, its floor and its approach. ARCHITECTURAL RULES: establish one consistent eye level and floor plane. Trace continuous walkable ground from foreground THROUGH every traversable doorway; every door sill is FLUSH with that ground at its local depth and has visible floor just inside. NEVER put a vertical wall strip underneath a door opening, disconnect a path from its entrance, invent unexplained stairs/platforms, or make a human crawlway into an animal hole. Human routes have adult shoulder clearance and plausible headroom for their required posture. Elevation changes only as described by story. Entire environment remains UNDERGROUND, no outdoor sky or forest unless explicitly described. No invented extra entrances or fixed light sources. All portable items, creatures, characters and vehicles are separate runtime sprites: leave their supported space empty. Leave real near foreground floor for dropped items except explicitly airborne scenes. No text, UI, captions, border, logos or loose treasure.
> EDIT ONLY SPECIFIED PUZZLE STATE: Only add newly opened SECRET passage at EAST right wall after completing the baseball maze. A normal adult-sized black opening, continuous same-level floor through it, leads into dark narrow stone corridor. Preserve every other passage, glassy angled wall, UPWARD marble stairway, camera and foreground floor. No characters or objects.

#### z2_narrow_ledge_escape.png

- Rooms: 13 (Narrow Ledge; gnome passage revealed)
- Status: Preserved generation or final edit prompt

- In-game story pairing (bundled story text):

  > You are on a narrow ledge within an old dormant volcano. This ledge is about halfway between the floor below and the rim above. There is an exit to the south.
  > “Thank you very much for the priceless zorkmid. I don't believe I've ever seen one as beautiful. Follow me,” he says, and a door appears on the west end of the ledge. Through the door, you can see a narrow chimney sloping steeply downward. The gnome moves quickly, and disappears from sight.

> Use case: illustration-story. ONE first-person Zork II underground location background, in the reference game's detailed late 16-bit clustered pixel art, colored edges with limited black outlines, subdued slate and earth palette. Final game size 240x102; source rows 10..85 must contain every important entrance, its floor and its approach. ARCHITECTURAL RULES: establish one consistent eye level and floor plane. Trace continuous walkable ground from foreground THROUGH every traversable doorway; every door sill is FLUSH with that ground at its local depth and has visible floor just inside. NEVER put a vertical wall strip underneath a door opening, disconnect a path from its entrance, invent unexplained stairs/platforms, or make a human crawlway into an animal hole. Human routes have adult shoulder clearance and plausible headroom for their required posture. Elevation changes only as described by story. Entire environment remains UNDERGROUND, no outdoor sky or forest unless explicitly described. No invented extra entrances or fixed light sources. All portable items, creatures, characters and vehicles are separate runtime sprites: leave their supported space empty. Leave real near foreground floor for dropped items except explicitly airborne scenes. No text, UI, captions, border, logos or loose treasure.
> EDIT ONLY SPECIFIED PUZZLE STATE: Only ADD the WEST escape door after the volcano gnome is paid. A small adult crawl/climb doorway appears at WEST end of this same ledge, beside and distinct from the existing SOUTH library exit at far LEFT. Through the new door is a narrow rock CHIMNEY sloping steeply DOWNWARD; show dark descending sloped rock immediately inside, NOT an uphill staircase. Keep same ledge foreground, original south doorway, mounted hook native x90 y37, shaft and camera. All paths have continuous support into their mouths. No coin, gnome, vehicle or props.

#### z2_trophy.png

- Rooms: 63 (Trophy Room)
- Status: Preserved final generation or edit prompt
- References: assets/z2_workshop.png
- Story/composition: Story room63: Wizard's Trophy Room. Memorabilia in a modest worked-stone chamber: framed D.T.degree, old magic wands in a wall rack, dull nicked swords displayed on wall, small glass bottles holding tiny preserved homunculi, a stuffed owl on a perch. An ORNATE EMPTY trophy cabinet embedded in wall, protected by magic, cannot open. Small affixed hand-lettered label shown as tiny marks, not readable lettering. These are FIXED story scenery, so may be baked in; no treasure to collect. NORTH exit at LEFT leads back to Workshop's red stone hall, flush floor and adult-sized arch. Keep foreground floor mostly clear, collections on walls at middle depth. No invented second exit, chests or freestanding sword props.

- In-game story pairing (bundled story text):

  > This is the Wizard's trophy room, filled with memorabilia of various sorts. On one wall is the Wizard's D. T. (Doctor of Thaumaturgy) degree from GUE Tech. Several old magic wands are mounted on a wand rack. A collection of dull and nicked swords testify to the fate of many foolhardy adventurers. Small bottles contain discarded homunculi (a few preserved in alcohol). There is a stuffed owl on a perch.
  > Imbedded in the wall is an ornate trophy cabinet.
  > A hand-lettered label is affixed to the wall.

> Use case: illustration-story. ONE production Zork II background, native240x102; source rows10..85 must contain important geometry, supports and a clear near floor for dropped item sprites. Match references' detailed late16-bit clustered pixels, muted earth/slate palette, colored edges and restrained black outlines. Single consistent perspective. Trace continuous floor from foreground THROUGH every visible passage with adult clearance and flush threshold; no floating doors, unexplained steps or extra exits. Story takes priority. Underground, no outdoor sky, characters, collectible props, text, UI, caption or border.
> Story room63: Wizard's Trophy Room. Memorabilia in a modest worked-stone chamber: framed D.T.degree, old magic wands in a wall rack, dull nicked swords displayed on wall, small glass bottles holding tiny preserved homunculi, a stuffed owl on a perch. An ORNATE EMPTY trophy cabinet embedded in wall, protected by magic, cannot open. Small affixed hand-lettered label shown as tiny marks, not readable lettering. These are FIXED story scenery, so may be baked in; no treasure to collect. NORTH exit at LEFT leads back to Workshop's red stone hall, flush floor and adult-sized arch. Keep foreground floor mostly clear, collections on walls at middle depth. No invented second exit, chests or freestanding sword props.

#### z2_quarters_cave.png

- Rooms: 69 (Wizard’s Quarters; cave appearance)
- Status: Preserved final generation or edit prompt
- References: assets/z2_guarded_room.png
- Story/composition: Story room69 Wizard's Quarters, CAVE appearance: a DANK DIMLY LIGHTED CAVE, floor piled with furs and OLD BONES. No living bodies or gore. Rounded irregular dark stone cave roof and walls, NORTH passage at LEFT back to Aquarium Room, at normal human scale, flat continuous stone floor through arch. A pile of rough worn pelts/furs and small dry bones occupies right-middle floor, with clear flat foreground stone near source rows75..85 for separate dropped props. No bed, furniture, bottles, skull wall relief, crests, torches, flowers or other decoration. Establish a stable eye-level camera and north-exit position for six magical decor variants, later changed to match each LOOK description.

- In-game story pairing (bundled story text):

  > This is where the Wizard of Frobozz lives. The room is a dank and dimly lighted cave, its floor piled with furs and old bones.

> Use case: illustration-story. ONE production Zork II background, native240x102; source rows10..85 must contain important geometry, supports and a clear near floor for dropped item sprites. Match references' detailed late16-bit clustered pixels, muted earth/slate palette, colored edges and restrained black outlines. Single consistent perspective. Trace continuous floor from foreground THROUGH every visible passage with adult clearance and flush threshold; no floating doors, unexplained steps or extra exits. Story takes priority. Underground, no outdoor sky, characters, collectible props, text, UI, caption or border.
> Story room69 Wizard's Quarters, CAVE appearance: a DANK DIMLY LIGHTED CAVE, floor piled with furs and OLD BONES. No living bodies or gore. Rounded irregular dark stone cave roof and walls, NORTH passage at LEFT back to Aquarium Room, at normal human scale, flat continuous stone floor through arch. A pile of rough worn pelts/furs and small dry bones occupies right-middle floor, with clear flat foreground stone near source rows75..85 for separate dropped props. No bed, furniture, bottles, skull wall relief, crests, torches, flowers or other decoration. Establish a stable eye-level camera and north-exit position for six magical decor variants, later changed to match each LOOK description.

#### z2_quarters_louis.png

- Rooms: 69 (Wizard’s Quarters; Louis XIV appearance)
- Status: Preserved final generation or edit prompt
- Story/composition: Story appearance: decorated in LOUIS XIV style. Transform cave's decoration into ornate late17th-century French royal chamber: restrained gilded carved wall panels, dark rich tapestry, a richly upholstered chair and small opulent curtained bed to RIGHT. Same north exit at LEFT, same camera, perspective and clear stone near-foreground floor; furnishings never obstruct doorway. Keep it underground and magically incongruous, no windows, mirrors, people or extra passages. Match existing game pixel style rather than photographic palace ornament.

- In-game story pairing (bundled story text):

  > This is where the Wizard of Frobozz lives. The room is decorated in the Louis XIV style.

> Use case: illustration-story. ONE production Zork II background, native240x102; source rows10..85 must contain important geometry, supports and a clear near floor for dropped item sprites. Match references' detailed late16-bit clustered pixels, muted earth/slate palette, colored edges and restrained black outlines. Single consistent perspective. Trace continuous floor from foreground THROUGH every visible passage with adult clearance and flush threshold; no floating doors, unexplained steps or extra exits. Story takes priority. Underground, no outdoor sky, characters, collectible props, text, UI, caption or border.
> EDIT this exact Wizard's Quarters room69 to its alternative story description. Preserve left north-exit position, camera and floor approach; changes are intentional magical furnishings described by story. Story appearance: decorated in LOUIS XIV style. Transform cave's decoration into ornate late17th-century French royal chamber: restrained gilded carved wall panels, dark rich tapestry, a richly upholstered chair and small opulent curtained bed to RIGHT. Same north exit at LEFT, same camera, perspective and clear stone near-foreground floor; furnishings never obstruct doorway. Keep it underground and magically incongruous, no windows, mirrors, people or extra passages. Match existing game pixel style rather than photographic palace ornament.

#### z2_quarters_bunks.png

- Rooms: 69 (Wizard’s Quarters; suburban bedroom appearance)
- Status: Preserved final generation or edit prompt
- Story/composition: Story appearance: a suburban bedroom out of the1950s, COMPLETE WITH BUNK BEDS. A plain painted timber bunk bed with EXACTLY TWO stacked mattresses at RIGHT back wall, supported posts, side ladder visibly attached from floor to upper bunk. Simple faded patterned wallpaper over magical chamber walls. Same left NORTH exit, perspective and clear near-foreground stone floor. No third bed, floating mattress, windows, lamps, people, toys or extra passages.

- In-game story pairing (bundled story text):

  > This is where the Wizard of Frobozz lives. The room is a suburban bedroom out of the 1950's, complete with bunk beds.

> Use case: illustration-story. ONE production Zork II background, native240x102; source rows10..85 must contain important geometry, supports and a clear near floor for dropped item sprites. Match references' detailed late16-bit clustered pixels, muted earth/slate palette, colored edges and restrained black outlines. Single consistent perspective. Trace continuous floor from foreground THROUGH every visible passage with adult clearance and flush threshold; no floating doors, unexplained steps or extra exits. Story takes priority. Underground, no outdoor sky, characters, collectible props, text, UI, caption or border.
> EDIT this exact Wizard's Quarters room69 to its alternative story description. Preserve left north-exit position, camera and floor approach; changes are intentional magical furnishings described by story. Story appearance: a suburban bedroom out of the1950s, COMPLETE WITH BUNK BEDS. A plain painted timber bunk bed with EXACTLY TWO stacked mattresses at RIGHT back wall, supported posts, side ladder visibly attached from floor to upper bunk. Simple faded patterned wallpaper over magical chamber walls. Same left NORTH exit, perspective and clear near-foreground stone floor. No third bed, floating mattress, windows, lamps, people, toys or extra passages.

#### z2_quarters_hammock.png

- Rooms: 69 (Wizard’s Quarters; hammock appearance)
- Status: Preserved final generation or edit prompt
- Story/composition: Story appearance: overhung with PALM-TREES AND LIANAS; ONLY FURNITURE IS A HAMMOCK. Transform chamber decor into indoor magical jungle: two robust rooted palm trunks at rear right/center support ONE securely tied fabric hammock, fronds and trailing lianas overhead. Dark enclosed stone cave roof remains visible through foliage, no outdoor sky. Same LEFT NORTH exit and approach fully clear, continuous stone foreground. No bed, chair, table, flowers, animals, people, river, extra doorway or other furniture.

- In-game story pairing (bundled story text):

  > This is where the Wizard of Frobozz lives. The room is overhung with palm-trees and lianas. The only furniture is a hammock.

> Use case: illustration-story. ONE production Zork II background, native240x102; source rows10..85 must contain important geometry, supports and a clear near floor for dropped item sprites. Match references' detailed late16-bit clustered pixels, muted earth/slate palette, colored edges and restrained black outlines. Single consistent perspective. Trace continuous floor from foreground THROUGH every visible passage with adult clearance and flush threshold; no floating doors, unexplained steps or extra exits. Story takes priority. Underground, no outdoor sky, characters, collectible props, text, UI, caption or border.
> EDIT this exact Wizard's Quarters room69 to its alternative story description. Preserve left north-exit position, camera and floor approach; changes are intentional magical furnishings described by story. Story appearance: overhung with PALM-TREES AND LIANAS; ONLY FURNITURE IS A HAMMOCK. Transform chamber decor into indoor magical jungle: two robust rooted palm trunks at rear right/center support ONE securely tied fabric hammock, fronds and trailing lianas overhead. Dark enclosed stone cave roof remains visible through foliage, no outdoor sky. Same LEFT NORTH exit and approach fully clear, continuous stone foreground. No bed, chair, table, flowers, animals, people, river, extra doorway or other furniture.

#### z2_quarters_austere.png

- Rooms: 69 (Wizard’s Quarters; austere appearance)
- Status: Preserved final generation or edit prompt
- Story/composition: Edit exact Wizard's Quarters room69 to appearance: SPARSELY FURNISHED, ALMOST MONKISH IN AUSTERITY. Remove furs and bones. Same rough stone cave walls, left north passage, eye-level camera and clear foreground floor. Only simple plain narrow wooden cot with thin unpatterned blanket at back RIGHT and a small plain stool beside it. No tapestries, drapery, rug, ornament, windows, books, candles, props, people, other furniture or extra exits. Sparse and quiet, but not an empty generic hallway.

- In-game story pairing (bundled story text):

  > This is where the Wizard of Frobozz lives. The room is sparsely furnished and almost monkish in its austerity.

> Use case: illustration-story. ONE production Zork II background, native240x102; source rows10..85 must contain important geometry, supports and a clear near floor for dropped item sprites. Match references' detailed late16-bit clustered pixels, muted earth/slate palette, colored edges and restrained black outlines. Single consistent perspective. Trace continuous floor from foreground THROUGH every visible passage with adult clearance and flush threshold; no floating doors, unexplained steps or extra exits. Story takes priority. Underground, no outdoor sky, characters, collectible props, text, UI, caption or border.
> Edit exact Wizard's Quarters room69 to appearance: SPARSELY FURNISHED, ALMOST MONKISH IN AUSTERITY. Remove furs and bones. Same rough stone cave walls, left north passage, eye-level camera and clear foreground floor. Only simple plain narrow wooden cot with thin unpatterned blanket at back RIGHT and a small plain stool beside it. No tapestries, drapery, rug, ornament, windows, books, candles, props, people, other furniture or extra exits. Sparse and quiet, but not an empty generic hallway.

#### z2_quarters_arabian.png

- Rooms: 69 (Wizard’s Quarters; Arabian appearance)
- Status: Preserved final generation or edit prompt
- Story/composition: Edit exact Wizard's Quarters room69 to appearance: OPULENTLY FURNISHED SERAGLIO OUT OF AN ARABIAN FOLKTALE. Remove all furs and bones. Richly patterned red/teal silk drapes across back/right cave wall, low brocaded divan and several embroidered cushions, small ornate brass side table fixed beside it, richly woven rug under seating. Same left NORTH passage, cave roof silhouette, camera and unobstructed near foreground floor. No people, harem figures, windows, lamps, bottles, loot or extra exits. Story's magical furnishings are deliberate, match game's pixels and restrained colored edges.

- In-game story pairing (bundled story text):

  > This is where the Wizard of Frobozz lives. The room is an opulently furnished seraglio out of an Arabian folktale.

> Use case: illustration-story. ONE production Zork II background, native240x102; source rows10..85 must contain important geometry, supports and a clear near floor for dropped item sprites. Match references' detailed late16-bit clustered pixels, muted earth/slate palette, colored edges and restrained black outlines. Single consistent perspective. Trace continuous floor from foreground THROUGH every visible passage with adult clearance and flush threshold; no floating doors, unexplained steps or extra exits. Story takes priority. Underground, no outdoor sky, characters, collectible props, text, UI, caption or border.
> Edit exact Wizard's Quarters room69 to appearance: OPULENTLY FURNISHED SERAGLIO OUT OF AN ARABIAN FOLKTALE. Remove all furs and bones. Richly patterned red/teal silk drapes across back/right cave wall, low brocaded divan and several embroidered cushions, small ornate brass side table fixed beside it, richly woven rug under seating. Same left NORTH passage, cave roof silhouette, camera and unobstructed near foreground floor. No people, harem figures, windows, lamps, bottles, loot or extra exits. Story's magical furnishings are deliberate, match game's pixels and restrained colored edges.

#### z2_volcano_view.png

- Rooms: 117 (Volcano View)
- Status: Preserved final generation or edit prompt
- Story/composition: NEW foot-accessible room117 Volcano View. Original story: on EAST viewing ledge, intermediate elevation between TWO ledges on WEST opposite side, bottom visible below and rim above, only exit EAST behind viewer. Camera STANDS ON this narrow ledge facing WEST across vast DORMANT basalt shaft. A narrow supported rock lip across near bottom source y78..101 is real ground for dropped items; not a wide balloon landing platform. Across shaft at left see two tiny separate west ledges, one LOWER with South library doorway, one HIGHER with South Dusty Room doorway. These distant doorways sit flush on THEIR own ledges. Cold solid-rock bottom far below, pale rim opening high above. Local EAST exit is BEHIND camera, no invented nearby door. No balloon, basket, wire, fire, lava, characters or props. Same violet/slate dormant rock geology as reference, distinct foot viewpoint rather than airborne view.

- In-game story pairing (bundled story text):

  > You are on a ledge in the middle of a large volcano. Below you the volcano bottom can be seen and above is the rim of the volcano. A couple of ledges can be seen on the other side of the volcano; it appears that this ledge is intermediate in elevation between those on the other side. The exit from this room is to the east.

> Use case: illustration-story. ONE production Zork II background, native240x102; source rows10..85 must contain important geometry, supports and a clear near floor for dropped item sprites. Match references' detailed late16-bit clustered pixels, muted earth/slate palette, colored edges and restrained black outlines. Single consistent perspective. Trace continuous floor from foreground THROUGH every visible passage with adult clearance and flush threshold; no floating doors, unexplained steps or extra exits. Story takes priority. Underground, no outdoor sky, characters, collectible props, text, UI, caption or border.
> NEW foot-accessible room117 Volcano View. Original story: on EAST viewing ledge, intermediate elevation between TWO ledges on WEST opposite side, bottom visible below and rim above, only exit EAST behind viewer. Camera STANDS ON this narrow ledge facing WEST across vast DORMANT basalt shaft. A narrow supported rock lip across near bottom source y78..101 is real ground for dropped items; not a wide balloon landing platform. Across shaft at left see two tiny separate west ledges, one LOWER with South library doorway, one HIGHER with South Dusty Room doorway. These distant doorways sit flush on THEIR own ledges. Cold solid-rock bottom far below, pale rim opening high above. Local EAST exit is BEHIND camera, no invented nearby door. No balloon, basket, wire, fire, lava, characters or props. Same violet/slate dormant rock geology as reference, distinct foot viewpoint rather than airborne view.

#### z2_west_viewing.png

- Rooms: 204 (West Viewing Room)
- Status: Preserved final generation or edit prompt
- References: assets/z2_east_viewing.png, assets/z2_west_teller.png
- Story/composition: Story room204 West Viewing Room: bare bank room formerly used for viewing safety deposit box contents. A sign on NORTH wall tells clients to wait for teller and exit SOUTH; the south exit is BEHIND the viewer, so NO visible doorway. Same aged green-gray squared bank masonry, restrained brass trim, worn slate floor with thin brass lines as references. Distinct oblique corner view: NORTH wall at LEFT depth, its broad brass sign plaque native x35..133 source y24..49, empty east side wall at right. Plaque blank or tiny indistinct marks, actual words provided by game's Read action. NO desk, table, box, teller, vault, service hatch, windows, lamps or additional doors. Broad clear near floor.


- In-game story pairing (room 204, West Viewing Room):
  > This room was used by holders of safety deposit boxes to view their contents. On the north side of the room is a sign which says:
  >
  > "Remain here while the teller retrieves your safety deposit box. When you are finished, leave the box, and exit to the south. Safety deposit boxes cannot be removed from this room!
  >
  > Thank You for Banking at the Zork!"
> Use case: illustration-story. ONE production Zork II background, native240x102; source rows10..85 must contain important geometry, supports and a clear near floor for dropped item sprites. Match references' detailed late16-bit clustered pixels, muted earth/slate palette, colored edges and restrained black outlines. Single consistent perspective. Trace continuous floor from foreground THROUGH every visible passage with adult clearance and flush threshold; no floating doors, unexplained steps or extra exits. Story takes priority. Underground, no outdoor sky, characters, collectible props, text, UI, caption or border.
> Story room204 West Viewing Room: bare bank room formerly used for viewing safety deposit box contents. A sign on NORTH wall tells clients to wait for teller and exit SOUTH; the south exit is BEHIND the viewer, so NO visible doorway. Same aged green-gray squared bank masonry, restrained brass trim, worn slate floor with thin brass lines as references. Distinct oblique corner view: NORTH wall at LEFT depth, its broad brass sign plaque native x35..133 source y24..49, empty east side wall at right. Plaque blank or tiny indistinct marks, actual words provided by game's Read action. NO desk, table, box, teller, vault, service hatch, windows, lamps or additional doors. Broad clear near floor.

### Story-fallback backgrounds

These saved scene prompts describe backgrounds selected by story title when no `z2_` scene variant is active. They are kept in the same Markdown catalog as the cataloged scenes.

#### `carousel.png`

- Room: Carousel Room.
- In-game description:
  > You are in a large circular room whose high ceiling is lost in gloom. Eight identical passages leave the room.
  > A loud whirring sound comes from all around, and you feel sort of disoriented in here.

> **Saved ImageGen prompt:** An atmospheric first-person 16-bit clustered pixel-art background for an authentic Game Boy Advance fantasy adventure. Landscape wide composition with the key props confined to the middle horizontal band so it reads at a 240 by 76 pixel viewport after cropping. Deliberate chunky, hand-clustered pixels, subdued early-1990s fantasy palette, readable shapes in deep shadow, no UI, text, letters, borders, numbers, watermarks, people, characters, or collectible props. Inside a vast circular subterranean gallery with a stone floor and evenly spaced, identical dark arched passages wrapping around its wall. The middle ground shows three to five arches and heavy stone uprights. Concentric worn metal or stone tracks inset in the floor suggest a turning mechanism under the room. No carousel horses, no compass, no visible mechanism in center. Burnt amber lantern bounce against smoky indigo-black depth and muted ochre masonry, secluded, ancient.

#### `tea.png`

- Room: Tea Room.
- In-game description:
  > This is a small room containing a large oblong table, no doubt set for afternoon tea. It is clear from the objects on the table that the users were indeed mad. In the eastern corner of the room is a small hole (no more than four inches high). There are passageways leading away to the west and the northwest.
- The cakes, tea service, and other small objects on the table are separate item sprites.

> **Saved ImageGen prompt:** An atmospheric first-person 16-bit clustered pixel-art background for an authentic Game Boy Advance fantasy adventure. Landscape wide composition with the key props confined to the middle horizontal band so it reads at a 240 by 76 pixel viewport after cropping. Deliberate chunky, hand-clustered pixels, subdued early-1990s fantasy palette, readable shapes in deep shadow, no UI, text, letters, borders, numbers, watermarks, people, characters, or collectible props. Small odd subterranean afternoon-tea room, wide point of view from the entrance. Large oblong worn green-oak table in center foreground with an empty table top plainly visible, place it around 60 percent of the image height for the game's portable objects. To right near the floor a small mouse-height arched opening in the east corner. Two dark rough stone passages on left, deep bottle-green shadow, parchment creases of light and pale muted gold lantern bounce. Slight whimsical with a quietly abandoned air, no cakes, china, figures or tableware.

#### `great_cavern.png`

- Room: Great Cavern.
- In-game description:
  > This is the center of the great cavern, carved out of the limestone. Stalactites and stalagmites of many sizes are everywhere. The room glows with dim light provided by phosphorescent moss, and weird shadows move all around you. A narrow path winds southwest among the stalagmites, and another leads northeast.

> **Saved ImageGen prompt:** First-person environment backdrop for a handheld Game Boy Advance fantasy adventure in authentic clustered 16-bit pixel art. Compose as a landscape with the key features in the middle horizontal band for a centered 240 by 76 pixel in-game crop. Readable large silhouettes, purposeful chunky pixels, subdued colors, no letters, game interface, framing, watermark, or characters. Deep at the center of a vast limestone cavern, scattered clusters of hanging stalactites and rising stalagmites frame a narrow, winding footpath. Phosphorescent pale turquoise and fern-green moss pools softly across the cool dark clay, unusual long shadows, a pale violet gray void far beyond. Large recognizable rock silhouettes, no flame, lamps, bridges, people, or portable props.

#### `riddle_room.png` and `riddle_room_open.png`

- Room: Riddle Room.
- In-game description in the closed state:
  > This is a room which is bare on all sides. There is an exit down in the northwest corner of the room. To the east is a great closed door made of stone. Above the stone, the following words are written: "No man shall pass this door without solving this riddle:
  >
  >   What is tall as a house,
  >     round as a cup,
  >       and all the king's horses
  >         can't draw it up?"
- State event: answering “well” makes the stone door swing open to reveal a passageway beyond.

> **Saved ImageGen prompt:** Pixel-art location background for a first-person Game Boy Advance adventure. A bare precisely cut subterranean stone chamber, dominated by a massive closed stone door on the right of center. Over the door is a shallow stone lintel with subtle worn indentations. A narrow descending passage is dimly visible at the left. Warm gray limestone, charcoal, subdued teal shadow, warm lantern light from held off screen. Large clear shapes, handmade clustered 16-bit adventure game pixels, center band composed for a 240 by 76 pixel crop. No readable inscriptions, words, letters, screen text, numbers, characters, borders or interface.

> **Saved ImageGen edit prompt:** Edit this exact 16-bit pixel art location background. Preserve the camera, stone walls, lintel, floor, left side, crop, palette, and proportions. Only in the rectangular space beneath the stone lintel, on the right side of the image, replace the closed cracked stone door slab with an open dark doorway showing a few receding stone steps into near blackness. The player has opened the stone door and can walk through. Keep the stone framing pixels around that opening as close to the supplied image as possible. Preserve the wide 240 by 102 aspect ratio, chunky compact pixels, no text, game interface, people or added details.

#### `workroom.png`

- Room: Wizard's Workroom.
- In-game description:
  > This room is the Wizard's workroom. A hall continues east and west, and a larger room lies to the south. There are many shelves and racks on the walls, but the Wizard's workbench dominates the room. It is made of dark, heavy wood bound with iron. The workbench is stained from many years of use, and is deeply gouged as though some huge clawed animal was imprisoned on it. There are burn marks and even notes written in a crabbed hand. Many arcane items are scattered about the bench; alembics, mortar and pestle, small knives of various sizes, odd scraps of vellum, wax candles, and much more. In the center of a relatively clear area of the bench are affixed three stands - ruby, sapphire, and diamond - which form a triangle.

> **Saved ImageGen prompt:** First-person environment backdrop for a handheld Game Boy Advance fantasy adventure in authentic clustered 16-bit pixel art. Compose as a landscape with the key features in the middle horizontal band for a centered 240 by 76 pixel in-game crop. Readable large silhouettes, purposeful chunky pixels, subdued colors, no letters, game interface, framing, watermark, or characters. A wizard's subterranean workroom inside an ancient kingdom. On the rear stone walls are tall dusty shelves and racks with indistinct glass alembics, a mortar, and rolled vellum. A heavy dark oak workbench banded in iron dominates the foreground, its scarred empty tabletop horizontally visible around 65% of the image height. Warm aged-brass colors near the table and deep plum shadows on stone. Keep the workbench top clear in the middle so the game can render three movable stands there. No gems, spheres, writing, diagrams, or readable glyphs.

#### `pentagram_room.png`

- Room: Pentagram Room.
- In-game description:
  > In this room, inscribed on the floor, is a great pentagram drawn with black chalk. In its center is a black circle.

> **Saved ImageGen prompt:** First-person location backdrop for a handheld Game Boy Advance fantasy adventure, authentic clustered 16-bit pixel art. Compose for a 240 by 76 pixel center crop with all major features in the middle horizontal band. Chunky hand-clustered pixels, strong readability, somber old-school palette, no game UI, lettering, borders, watermark, or portable treasures. An underground ritual chamber with unadorned dark square stone walls. A broad black chalk pentagram inscribed within a circle on the worn central flagstones, seen in first-person receding perspective, its full geometry clearly legible within the middle horizontal band. No magical light or colored glow. Muted maroon and slate green, sparse amber light from out of shot, a wide door arch toward the back. No characters, candles, weapons or loose props.

#### `menhir_room.png`

- Room: Menhir Room.
- In-game description:
  > This is a large room which was evidently used once as a quarry. Many large limestone chunks lie helter-skelter around the room. Some are rough-hewn and unworked, others smooth and well-finished. One side of the room appears to have been used to quarry building blocks, the other to produce menhirs (standing stones). Obvious passages lead north and south.
  > One particularly large menhir, at least twenty feet tall and eight feet thick, is leaning against the wall blocking a dark opening leading southwest. On this side of the menhir is carved an ornate letter “F”.

> **Saved ImageGen prompt:** First-person location backdrop for a handheld Game Boy Advance fantasy adventure, authentic clustered 16-bit pixel art. Compose for a 240 by 76 pixel center crop with all major features in the middle horizontal band. Chunky hand-clustered pixels, strong readability, somber old-school palette, no game UI, lettering, borders, watermark, or portable treasures. An otherwise spare roughly cut underground chamber with a low arched dark passage off center to the left, another man-height doorway at the far right, and broad clear flagstones in the center. Keep the center view open for a stone prop to be drawn over the artwork by the videogame. Cavern ash gray, pea-green shadow and faint amber sidelight on damp cut masonry. No boulder, standing stone, person or loose props in the background.

#### `dragon_room.png`

- Room: Dragon Room, Zork II room 248.
- In-game description:
  > The room is a large cavern full of broken stone. The walls are scorched and there are deep scratches on the floor. A sooty dry smell is very strong here. A paved path winds from a large passage to the west, through the room, and across a huge stone bridge to the south. To the east a small crack is visible. A dark and smoky tunnel leads north.
  > A huge red dragon is lying here, blocking the entrance to a tunnel leading north. Smoke curls from his nostrils and out between his teeth.

> **Reconstructed ImageGen prompt:** Recreate `dragon_room.png` for Zork II room 248 from the production reference and story. Show a broad scorched basalt cavern in warm rust, umber and black, with a cracked stone floor and deep claw scratches. A paved route enters through a large western passage and crosses a substantial supported bridge to the south; the bridge deck meets both approaches and its supports descend to the lower cavern floor. Keep a separate small irregular crack in the east wall and a dark smoky tunnel in the north wall. The dragon is a separate encounter sprite that blocks the northern tunnel, so leave that opening clear in the background. Preserve the red-orange cavern glow and strong floor perspective in clustered 16-bit GBA pixels, native 240×102 with the route in rows 10–85. No dragon, characters, extra exits, props, readable text, UI or border.

#### `robot_machine.png`

- Room: Machine Room.
- In-game description:
  > This is a large room full of assorted heavy machinery, whirring noisily. The room smells of burned resistors. Along one wall are three buttons which are, respectively, round, triangular, and square. Naturally, above these buttons are instructions written in EBCDIC. A large sign in English above all the buttons says “DANGER -- HIGH VOLTAGE”. There are exits to the west and the south.
  > There is a robot here.

> **Saved ImageGen prompt:** A first-person production background for an atmospheric Game Boy Advance fantasy adventure, 16-bit clustered pixel art. Panorama composed to read at 240 by 76 pixels. Broad readable forms, rich color, fore-, middle-, and background layers. Keep the lower half clear for separate game sprites and omit all people and creatures, text, lettering, HUD, logos, and borders. An antiquated underground industrial machine room. At left are heavy low machinery, flywheels, pipes and blue-gray cast iron. Old electric housings at right and three large distinct round, triangular, and square pushbuttons in a row on an unlettered panel, high enough that a game sprite drawn below will avoid it. A passage leads through the rear. Muted copper and warm filament light against petrol blue metal. No robot or people.

### Additional Zork II backgrounds reconstructed from production art

#### `aquarium.png`

- Room: Zork II room 233, Aquarium Room. [Production reference](../aquarium.png).
- In-game description:
  > Here a dark hallway turns a corner. To the south is a dark room, to the east is fitful light.
  > Filling the northern half of the room is a huge aquarium.
  > The aquarium contains: A baby sea serpent.
- The baby sea serpent is a separate sprite.

> **Reconstructed ImageGen prompt:** Recreate the Zork II Aquarium Room background from the production reference, native 240×102, in detailed late-16-bit clustered pixel art. A huge rectangular glass aquarium fills the north half of the stone room; show clear green-blue water, a tiled tank floor, and faint light reflecting through the glass. The aquarium is built into the back wall. A dark hallway turns around the left side, with the south passage receding into shadow and the east doorway carrying a small pool of fitful light. Keep the foreground flagstones broad and open for separate room items and the baby sea-serpent sprite. Use cool teal water against warm amber wall lights and subdued blue-gray masonry. No extra exits, furniture, text, UI, border, or creature baked into the tank.

#### `aquarium_broken.png`

- Room/state: Zork II room 233 after the Aquarium breaks. [Production reference](../aquarium_broken.png).
- In-game event and result:
  > The elvish sword shatters the glass wall of the aquarium, spilling out an impressive amount of salt water and wet sand. It also spills out an extremely annoyed sea serpent who bites angrily at the elvish sword, and then at you. He is having difficulty breathing, and he seems to hold you responsible for his current problem. He tries to slither across the stone floor towards you. Fortunately, he expires mere inches away from biting off your foot. A clear crystal sphere sits amid the sand and broken glass on the bottom of the aquarium.
- The dead sea serpent, elvish sword, and clear crystal sphere are separate sprites.

> **Reconstructed state prompt:** Edit the intact Aquarium Room background without changing its camera, room geometry, doorways, wall lights, palette, or tank position. Break the front glass panel into a few large jagged shards that remain attached at the upper edge, expose the dark stone back wall, and leave a deep bed of wet golden sand at the tank bottom. Spill a shallow sheet of salt water and scattered glass across the flagstones immediately below the tank. Keep the foreground readable for the separate dead-serpent, sword, and clear-sphere sprites. Preserve the green-blue tank glow and warm amber wall lights. No intact glass pane, living creature, extra objects, legible text, UI, or border.

#### `bank_depository.png`

- Room: Zork II room 200, Safety Depository. [Production reference](../bank_depository.png).
- In-game story text: the room is named “Safety Depository”; the captured output lists “On the ground is a small, worn piece of paper.” The shimmering curtain and large stone cube are separate room targets.

> **Reconstructed ImageGen prompt:** Recreate the Zork II Safety Depository from the production reference, native 240×102, in precise late-16-bit clustered pixel art. Show a compact square chamber of dressed green-gray stone with a wide vertical curtain of luminous pale green light across the far wall. Place one large, plain stone cube on the floor in the left-center foreground as the room's fixed landmark, with clear tile floor extending around it. Keep the far wall and light curtain readable, and leave room for separate dropped-item sprites. Use subdued moss light, dark teal corners, and thin warm-gold seams in the floor. No doors, counters, furniture, people, readable signs, UI, or border.

#### `bank_small_room.png`

- Room: Zork II room 64, Small Room. [Production reference](../bank_small_room.png).
- In-game description: “This is a small, bare room with no distinguishing features. There are no exits from this room.”

> **Reconstructed ImageGen prompt:** Recreate the empty Bank of Zork Small Room from the production reference as a featureless stone box, native 240×102, in late-16-bit clustered pixel art. Use close green-gray block walls, a level square-tiled floor, and subtle dim amber-green light near the upper corners. Keep every wall blank and the room completely bare: no doorway, exit, shelf, sign, furniture, box, character, or loose object. Preserve the reference's centered eye-level perspective and clean empty floor. No writing, UI, border, or decorative trim.

#### `bank_vault.png`

- Room: Zork II room 2, Vault. [Production reference](../bank_vault.png).
- In-game description:
  > This is the Vault of the Bank of Zork, in which there are no doors.
  > On the floor sit 200 neatly stacked zorkmid bills.
- The zorkmid bills are a separate sprite and disappear when taken.

> **Reconstructed ImageGen prompt:** Recreate the doorless Vault of the Bank of Zork from the production reference, native 240×102, in detailed late-16-bit pixel art. Show a sealed underground chamber with no visible doorway, a flat green-gray tiled floor, and the reference's built-in deposit-box wall: narrow gold-edged compartments flank a central open shelf, with one small brass lamp high on the left. Keep the lower-center floor clear for the separate stack-of-bills sprite. Use cool stone, deep teal shadows, and restrained brass highlights. No doors, windows, readable labels, furniture, people, additional objects, UI, or border.

#### `cerberus_room.png`

- Room: Zork II room 162, Cerberus Room. [Production reference](../cerberus_room.png).
- In-game description:
  > This is the entrance to a huge crypt or tomb. A marble stairway leads up from a gateway arch.
  > There is a vicious-looking dog guarding the entrance. It is more or less your usual dog, except that it has three heads and is the size of an elephant.
- Cerberus is a separate encounter sprite; the collar is a separate state-driven overlay.

> **Reconstructed ImageGen prompt:** Recreate the Cerberus Room background from the production reference, native 240×102, as a monumental underground crypt entrance in late-16-bit clustered pixel art. Frame a high carved stone gateway with a heavy ornamental central door; show a marble stairway climbing up through the arch at the left and worn stone relief panels on either side. Use cool blue-gray marble, dark recessed arches, and restrained warm edge light. Keep the central floor clear for the separately rendered three-headed dog and leave the route to the crypt legible. No dog, collar, people, loose props, readable lettering, UI, or border.

#### `crypt_anteroom.png` and `crypt_anteroom_open.png`

- Room/state: Zork II room 194, Crypt Anteroom, with the south marble door closed or open. [Closed reference](../crypt_anteroom.png) · [Open reference](../crypt_anteroom_open.png).
- In-game description and state event:
  > The anteroom is large and empty. Marble bas reliefs depict the stirring times and afterlife of the Flatheads (the latter a bit optimistically). The exit is to the west. A huge marble door stands to the south. The door is closed. Above the door is the cryptic inscription: “Feel Free”.
  > When opened: “The crypt door squeaks open.”
- Both plates were flipped left to right after generation, so the western arch sits on the right of the south-facing view.

> **Reconstructed prompt:** Create the closed Crypt Anteroom as an empty, formal marble chamber in late-16-bit clustered pixel art, native 240×102. The far wall has one huge ornate marble door centered to the south, with shallow bas-relief panels depicting the Flatheads' history on both sides; keep only the western arch as a passage. Place a narrow carved inscription band above the door, but do not render legible letters. Use cool gray marble, deep blue-gray recesses, and soft warm highlights on the floor. Then make the open-state version by changing only the central door to a dark open passage; preserve the camera, reliefs, walls, western exit, floor, lighting, and proportions exactly. No figures, loose objects, UI, or border.

### Murky Room · `z2_murky_room.png`

Zork II room 237, entered "in" from the Aquarium Room through the broken tank.

- In-game story description:
  > There is a sandy floor here, and your vision seems murky and blurred. The wall you are looking at is nicely dressed stone.

This scene is built from `aquarium_broken.png` so it matches the tank seen from outside. The wall uses that image's shard-free tank slabs (source x 56–140, y 16–54) and the floor its golden sand mounds and lower sand rows (x 44–148, y 55–68). Both are scaled by exactly 2× (nearest neighbour) and tiled with alternating flips. The mounds lap over the wall base as they do in the aquarium. A light blur and green water haze create the murky view, with faint vertical light streaks like those on the aquarium glass. The floor remains open for the clear crystal sphere (object 31) and drops; floor anchors are at 74/175.

### Completion and final-edit prompts

#### bucket_pov

- Reference: assets/items/bucket.png
- Review: ../zork-ii-completion-audit.md

> Production Zork GBA art. Native scene240x102 with source rows10..85 visible, or transparent sprite in stated bounds. Established detailed late16-bit pixel clusters, restrained colored edges and subdued earth/slate shadows. No text, UI, border or watermark. Use case: illustration-story. Exactly ONE transparent game sprite: INSIDE the same three-foot WOODEN BUCKET, player's first-person viewpoint. A broad shallow semicircular curved oak rim across bottom, inner wooden staves visible below rim, muted rusty iron hoop. Camera is inside looking out OVER the low rim; center above rim is transparent to show the room behind. Match the reference bucket's golden brown wood, colored edges and restrained detailed16-bit pixel clusters, same materials. Final native silhouette176x24 pixels, extremely wide and shallow. Bottom cropped deliberately as a POV foreground. No complete outside bucket silhouette, balloon, wicker, handle arch across top, floor, water, props, external shadow or background. Real transparent RGBA.

#### cerberus_friendly

- Review: ../zork-ii-completion-audit.md

> Use case: precise-object-edit. Keep EXACT same Cerberus dog design, same three smiling heads, eyes, tiny central tongue, four legs, chest, fur shading, paw locations and single curved tail. Change ONLY this: remove the detached curved motion/speed marks to the RIGHT of the tail. There should be exactly ONE real connected tail and NO floating marks or secondary tails. Preserve detailed clustered pixel style and transparency. No collar; runtime draws it separately. The final production pose uses the same broad91x56 native silhouette bounds as the guarding pose. True transparent RGBA, no scenery, ground, shadow, border or text.

#### guarded_open

- References: assets/z2_guarded_open.png, assets/z2_workshop.png
- Review: ../zork-ii-completion-audit.md

> Use case: precise-object-edit. Production Zork GBA background, detailed late16-bit pixel clusters, colored edges, limited black linework. Final240x102, source rows10..85 visible. This is ONE physical connecting door seen from opposite rooms. Door identity: heavy battered stained dark-brown vertical oak planks, rounded arch top fitted to stone arch, two restrained dull iron reinforcement bands at matching upper/lower positions, same worn wood and thickness. The round inset and living lizard are on the Guarded Room face; Workshop reverse has the same construction, seen from behind. No new hardware. Door thresholds meet a continuous same-level floor; no wall strip or extra steps. Preserve all architecture OUTSIDE the named door/through-view. No props or character sprites baked in, text or UI.
> Image1 is EDIT TARGET; image2 is the actual room BEYOND the open door. Preserve door's same left-side attachment, swing AWAY into Workshop, same weathered oak face, round lizard inset, door position and all Guarded Room architecture. Change ONLY what is seen THROUGH the doorway: recognizable WARM reddish stone entry hall of Wizard's Workshop, matching image2's broad arches and pillars, with corridors west/south beyond. Not generic cool stone corridor. Continuous same-level floor directly into that hall. Show the destination at plausible distance/perspective, not a framed flat painting. No invented workshop machinery, furnishings, torches or doors. Preserve empty round inset for runtime lizard head.

#### quarters_arabian

- Reference: assets/z2_quarters_cave.png
- Review: ../zork-ii-completion-audit.md

> Use case: illustration-story. ONE production Zork II background, native240x102; source rows10..85 must contain important geometry, supports and a clear near floor for dropped item sprites. Match references' detailed late16-bit clustered pixels, muted earth/slate palette, colored edges and restrained black outlines. Single consistent perspective. Trace continuous floor from foreground THROUGH every visible passage with adult clearance and flush threshold; no floating doors, unexplained steps or extra exits. Story takes priority. Underground, no outdoor sky, characters, collectible props, text, UI, caption or border.
> Edit exact Wizard's Quarters room69 to appearance: OPULENTLY FURNISHED SERAGLIO OUT OF AN ARABIAN FOLKTALE. Remove all furs and bones. Richly patterned red/teal silk drapes across back/right cave wall, low brocaded divan and several embroidered cushions, small ornate brass side table fixed beside it, richly woven rug under seating. Same left NORTH passage, cave roof silhouette, camera and unobstructed near foreground floor. No people, harem figures, windows, lamps, bottles, loot or extra exits. Story's magical furnishings are deliberate, match game's pixels and restrained colored edges.

#### quarters_austere

- Reference: assets/z2_quarters_cave.png
- Review: ../zork-ii-completion-audit.md

> Use case: illustration-story. ONE production Zork II background, native240x102; source rows10..85 must contain important geometry, supports and a clear near floor for dropped item sprites. Match references' detailed late16-bit clustered pixels, muted earth/slate palette, colored edges and restrained black outlines. Single consistent perspective. Trace continuous floor from foreground THROUGH every visible passage with adult clearance and flush threshold; no floating doors, unexplained steps or extra exits. Story takes priority. Underground, no outdoor sky, characters, collectible props, text, UI, caption or border.
> Edit exact Wizard's Quarters room69 to appearance: SPARSELY FURNISHED, ALMOST MONKISH IN AUSTERITY. Remove furs and bones. Same rough stone cave walls, left north passage, eye-level camera and clear foreground floor. Only simple plain narrow wooden cot with thin unpatterned blanket at back RIGHT and a small plain stool beside it. No tapestries, drapery, rug, ornament, windows, books, candles, props, people, other furniture or extra exits. Sparse and quiet, but not an empty generic hallway.

#### quarters_bunks

- Reference: assets/z2_quarters_cave.png
- Review: ../zork-ii-completion-audit.md

> Use case: illustration-story. ONE production Zork II background, native240x102; source rows10..85 must contain important geometry, supports and a clear near floor for dropped item sprites. Match references' detailed late16-bit clustered pixels, muted earth/slate palette, colored edges and restrained black outlines. Single consistent perspective. Trace continuous floor from foreground THROUGH every visible passage with adult clearance and flush threshold; no floating doors, unexplained steps or extra exits. Story takes priority. Underground, no outdoor sky, characters, collectible props, text, UI, caption or border.
> EDIT this exact Wizard's Quarters room69 to its alternative story description. Preserve left north-exit position, camera and floor approach; changes are intentional magical furnishings described by story. Story appearance: a suburban bedroom out of the1950s, COMPLETE WITH BUNK BEDS. A plain painted timber bunk bed with EXACTLY TWO stacked mattresses at RIGHT back wall, supported posts, side ladder visibly attached from floor to upper bunk. Simple faded patterned wallpaper over magical chamber walls. Same left NORTH exit, perspective and clear near-foreground stone floor. No third bed, floating mattress, windows, lamps, people, toys or extra passages.

#### quarters_cave

- References: assets/z2_guarded_room.png
- Review: ../zork-ii-completion-audit.md

> Use case: illustration-story. ONE production Zork II background, native240x102; source rows10..85 must contain important geometry, supports and a clear near floor for dropped item sprites. Match references' detailed late16-bit clustered pixels, muted earth/slate palette, colored edges and restrained black outlines. Single consistent perspective. Trace continuous floor from foreground THROUGH every visible passage with adult clearance and flush threshold; no floating doors, unexplained steps or extra exits. Story takes priority. Underground, no outdoor sky, characters, collectible props, text, UI, caption or border.
> Story room69 Wizard's Quarters, CAVE appearance: a DANK DIMLY LIGHTED CAVE, floor piled with furs and OLD BONES. No living bodies or gore. Rounded irregular dark stone cave roof and walls, NORTH passage at LEFT back to Aquarium Room, at normal human scale, flat continuous stone floor through arch. A pile of rough worn pelts/furs and small dry bones occupies right-middle floor, with clear flat foreground stone near source rows75..85 for separate dropped props. No bed, furniture, bottles, skull wall relief, crests, torches, flowers or other decoration. Establish a stable eye-level camera and north-exit position for six magical decor variants, later changed to match each LOOK description.

#### quarters_hammock

- Reference: assets/z2_quarters_cave.png
- Review: ../zork-ii-completion-audit.md

> Use case: illustration-story. ONE production Zork II background, native240x102; source rows10..85 must contain important geometry, supports and a clear near floor for dropped item sprites. Match references' detailed late16-bit clustered pixels, muted earth/slate palette, colored edges and restrained black outlines. Single consistent perspective. Trace continuous floor from foreground THROUGH every visible passage with adult clearance and flush threshold; no floating doors, unexplained steps or extra exits. Story takes priority. Underground, no outdoor sky, characters, collectible props, text, UI, caption or border.
> EDIT this exact Wizard's Quarters room69 to its alternative story description. Preserve left north-exit position, camera and floor approach; changes are intentional magical furnishings described by story. Story appearance: overhung with PALM-TREES AND LIANAS; ONLY FURNITURE IS A HAMMOCK. Transform chamber decor into indoor magical jungle: two robust rooted palm trunks at rear right/center support ONE securely tied fabric hammock, fronds and trailing lianas overhead. Dark enclosed stone cave roof remains visible through foliage, no outdoor sky. Same LEFT NORTH exit and approach fully clear, continuous stone foreground. No bed, chair, table, flowers, animals, people, river, extra doorway or other furniture.

#### quarters_louis

- Reference: assets/z2_quarters_cave.png
- Review: ../zork-ii-completion-audit.md

> Use case: illustration-story. ONE production Zork II background, native240x102; source rows10..85 must contain important geometry, supports and a clear near floor for dropped item sprites. Match references' detailed late16-bit clustered pixels, muted earth/slate palette, colored edges and restrained black outlines. Single consistent perspective. Trace continuous floor from foreground THROUGH every visible passage with adult clearance and flush threshold; no floating doors, unexplained steps or extra exits. Story takes priority. Underground, no outdoor sky, characters, collectible props, text, UI, caption or border.
> EDIT this exact Wizard's Quarters room69 to its alternative story description. Preserve left north-exit position, camera and floor approach; changes are intentional magical furnishings described by story. Story appearance: decorated in LOUIS XIV style. Transform cave's decoration into ornate late17th-century French royal chamber: restrained gilded carved wall panels, dark rich tapestry, a richly upholstered chair and small opulent curtained bed to RIGHT. Same north exit at LEFT, same camera, perspective and clear stone near-foreground floor; furnishings never obstruct doorway. Keep it underground and magically incongruous, no windows, mirrors, people or extra passages. Match existing game pixel style rather than photographic palace ornament.

#### trophy

- References: assets/z2_workshop.png
- Review: ../zork-ii-completion-audit.md

> Use case: illustration-story. ONE production Zork II background, native240x102; source rows10..85 must contain important geometry, supports and a clear near floor for dropped item sprites. Match references' detailed late16-bit clustered pixels, muted earth/slate palette, colored edges and restrained black outlines. Single consistent perspective. Trace continuous floor from foreground THROUGH every visible passage with adult clearance and flush threshold; no floating doors, unexplained steps or extra exits. Story takes priority. Underground, no outdoor sky, characters, collectible props, text, UI, caption or border.
> Story room63: Wizard's Trophy Room. Memorabilia in a modest worked-stone chamber: framed D.T.degree, old magic wands in a wall rack, dull nicked swords displayed on wall, small glass bottles holding tiny preserved homunculi, a stuffed owl on a perch. An ORNATE EMPTY trophy cabinet embedded in wall, protected by magic, cannot open. Small affixed hand-lettered label shown as tiny marks, not readable lettering. These are FIXED story scenery, so may be baked in; no treasure to collect. NORTH exit at LEFT leads back to Workshop's red stone hall, flush floor and adult-sized arch. Keep foreground floor mostly clear, collections on walls at middle depth. No invented second exit, chests or freestanding sword props.

#### volcano_view

- Reference: assets/z2_volcano_viewing.png
- Review: ../zork-ii-completion-audit.md

> Use case: illustration-story. ONE production Zork II background, native240x102; source rows10..85 must contain important geometry, supports and a clear near floor for dropped item sprites. Match references' detailed late16-bit clustered pixels, muted earth/slate palette, colored edges and restrained black outlines. Single consistent perspective. Trace continuous floor from foreground THROUGH every visible passage with adult clearance and flush threshold; no floating doors, unexplained steps or extra exits. Story takes priority. Underground, no outdoor sky, characters, collectible props, text, UI, caption or border.
> NEW foot-accessible room117 Volcano View. Original story: on EAST viewing ledge, intermediate elevation between TWO ledges on WEST opposite side, bottom visible below and rim above, only exit EAST behind viewer. Camera STANDS ON this narrow ledge facing WEST across vast DORMANT basalt shaft. A narrow supported rock lip across near bottom source y78..101 is real ground for dropped items; not a wide balloon landing platform. Across shaft at left see two tiny separate west ledges, one LOWER with South library doorway, one HIGHER with South Dusty Room doorway. These distant doorways sit flush on THEIR own ledges. Cold solid-rock bottom far below, pale rim opening high above. Local EAST exit is BEHIND camera, no invented nearby door. No balloon, basket, wire, fire, lava, characters or props. Same violet/slate dormant rock geology as reference, distinct foot viewpoint rather than airborne view.

#### west_viewing

- References: assets/z2_east_viewing.png, assets/z2_west_teller.png
- Review: ../zork-ii-completion-audit.md

> Use case: illustration-story. ONE production Zork II background, native240x102; source rows10..85 must contain important geometry, supports and a clear near floor for dropped item sprites. Match references' detailed late16-bit clustered pixels, muted earth/slate palette, colored edges and restrained black outlines. Single consistent perspective. Trace continuous floor from foreground THROUGH every visible passage with adult clearance and flush threshold; no floating doors, unexplained steps or extra exits. Story takes priority. Underground, no outdoor sky, characters, collectible props, text, UI, caption or border.
> Story room204 West Viewing Room: bare bank room formerly used for viewing safety deposit box contents. A sign on NORTH wall tells clients to wait for teller and exit SOUTH; the south exit is BEHIND the viewer, so NO visible doorway. Same aged green-gray squared bank masonry, restrained brass trim, worn slate floor with thin brass lines as references. Distinct oblique corner view: NORTH wall at LEFT depth, its broad brass sign plaque native x35..133 source y24..49, empty east side wall at right. Plaque blank or tiny indistinct marks, actual words provided by game's Read action. NO desk, table, box, teller, vault, service hatch, windows, lamps or additional doors. Broad clear near floor.

#### workshop_open

- References: assets/z2_workshop_open.png, assets/z2_guarded_room.png, assets/z2_guarded_open.png
- Review: ../zork-ii-completion-audit.md

> Use case: precise-object-edit. Production Zork GBA background, detailed late16-bit pixel clusters, colored edges, limited black linework. Final240x102, source rows10..85 visible. This is ONE physical connecting door seen from opposite rooms. Door identity: heavy battered stained dark-brown vertical oak planks, rounded arch top fitted to stone arch, two restrained dull iron reinforcement bands at matching upper/lower positions, same worn wood and thickness. The round inset and living lizard are on the Guarded Room face; Workshop reverse has the same construction, seen from behind. No new hardware. Door thresholds meet a continuous same-level floor; no wall strip or extra steps. Preserve all architecture OUTSIDE the named door/through-view. No props or character sprites baked in, text or UI.
> Image1 is EDIT TARGET, images2/3 are identity and destination references. Edit ONLY the open NORTH doorway at right: same door as Guarded reference, swung INTO WORKSHOP towards viewer about85degrees, pivot at RIGHT jamb. Hinge pin/plates/barrels are hidden BEHIND stone frame and leaf; absolutely NO hinge hardware visible. Match worn oak plank color and iron-band design to Guarded door, viewed from its plain reverse side. THROUGH THE OPENING show the actual Guarded Room: dusty gray-green stone, cobwebbed upper corners, a small musty chamber, its north passage visible on far wall at depth. It must NOT show another warm repeated-arch Workshop corridor. Guarded floor continues directly through threshold. Keep Workshop's other two arches, reddish pillars, camera, floor and lighting unchanged.

### Item prompts

#### items/balloon_basket.png

- In-game story pairing: Room 169, Balloon basket interior: “The cloth bag is draped over the side of the basket. Directly in the middle of the basket is a metal receptacle which is closed. A braided wire is dangling over the side of the basket.” This prompt is the first-person basket overlay used while aboard.
- Generated source: exec-96ab8841-8ffa-4552-b9bc-18920c7d786c.png

> Use case: illustration-story. ONE transparent-background game item sprite for the established Zork II Game Boy Advance adventure. Match the attached detailed late 16-bit pixel item style: compact clear silhouette, purposeful pixel clusters, colored material shading, restrained warm highlights, NO thick black outlines. A shallow downward three-quarter camera compatible with items resting on a dungeon floor. The game will reduce this image to the specified small native pixel bounds, so emphasize readable material and shape, not tiny photographic texture. True transparent alpha around and through openings. No surrounding floor, backdrop, external cast shadow, hands, labels, UI or other items. A FIRST-PERSON view from INSIDE a sturdy old wicker balloon basket. Only the low FRONT WICKER RIM and front wall curve across bottom of the image, both side rims recede outward, their TOPS form a shallow perspective trapezoid. Open transparent interior ABOVE the rim, small dark metal fuel receptacle bolted just inside front-right corner, braided tether wire over the right rim. No envelope, ropes upward, passengers, fuel, flame or background. Native 176x28. This is an overlay for the bottom of a first-person airborne scene, NOT an exterior view of the whole basket.

#### items/balloon_deflated.png

- In-game story pairing: Room 60, Balloon: “There is a balloon here, broken into pieces.” This is its deflated state.
- Generated source: exec-62be6bce-d8be-404b-9b6e-3f79d6601eb4.png

> Use case: illustration-story. ONE transparent-background game item sprite for the established Zork II Game Boy Advance adventure. Match the attached detailed late 16-bit pixel item style: compact clear silhouette, purposeful pixel clusters, colored material shading, restrained warm highlights, NO thick black outlines. A shallow downward three-quarter camera compatible with items resting on a dungeon floor. The game will reduce this image to the specified small native pixel bounds, so emphasize readable material and shape, not tiny photographic texture. True transparent alpha around and through openings. No surrounding floor, backdrop, external cast shadow, hands, labels, UI or other items. An old fantasy HOT AIR BALLOON before heating. Large sturdy WICKER BASKET with a metal burner receptacle inside, an enormous empty tan cloth bag draped limp over its side and piled on the ground. Short braided tether wire attached. Entire stationary deflated vehicle only, no flame or paper, no propeller or modern gas cylinders. Shallow downward three-quarter floor view.

#### items/balloon_inflated.png

- In-game story pairing: Balloon state: the same balloon after it has been inflated for flight. The initial Room 60 description is “There is a balloon here, broken into pieces.”
- Generated source: exec-a247a826-e28a-4e43-9713-058a2eb19007.png

> Use case: illustration-story. ONE transparent-background game item sprite for the established Zork II Game Boy Advance adventure. Match the attached detailed late 16-bit pixel item style: compact clear silhouette, purposeful pixel clusters, colored material shading, restrained warm highlights, NO thick black outlines. A shallow downward three-quarter camera compatible with items resting on a dungeon floor. The game will reduce this image to the specified small native pixel bounds, so emphasize readable material and shape, not tiny photographic texture. True transparent alpha around and through openings. No surrounding floor, backdrop, external cast shadow, hands, labels, UI or other items. The reference is the EXACT object's appearance to preserve, changing only its state or floor angle. The SAME old fantasy HOT AIR BALLOON, now inflated: bulbous TAUPE TAN CLOTH ENVELOPE taut with hot air over stout rectangular wicker basket, short simple ropes/straps connect envelope to basket, small dark metal burner receptacle in basket, loose thin braided wire hanging over side. Entire single vehicle upright ready to fly. No passengers, modern burner tanks, flame or backdrop. Native 67x72, clear compact silhouette.

#### items/book_blue.png

- In-game story pairing: Room 136, Library: “Worn and battered in one corner of the room is a blue book.”
- Generated source: exec-8cb229bb-7807-4c3d-8098-4141d10a079e.png

> Use case: illustration-story. ONE transparent-background game item sprite for the established Zork II Game Boy Advance adventure. Match the attached detailed late 16-bit pixel item style: compact clear silhouette, purposeful pixel clusters, colored material shading, restrained warm highlights, NO thick black outlines. A shallow downward three-quarter camera compatible with items resting on a dungeon floor. The game will reduce this image to the specified small native pixel bounds, so emphasize readable material and shape, not tiny photographic texture. True transparent alpha around and through openings. No surrounding floor, backdrop, external cast shadow, hands, labels, UI or other items. A WORN and BATTERED old BLUE leather book, CLOSED, lying flat in shallow perspective. Scuffed faded blue cover, cream page edges, no title or words.

#### items/book_green.png

- In-game story pairing: Room 136, Library: “A handsome book, bound in green leather, sits in the center of the room.”
- Generated source: exec-6eea10e7-8d07-40d0-b5ec-01c78ad42f2e.png

> Use case: illustration-story. ONE transparent-background game item sprite for the established Zork II Game Boy Advance adventure. Match the attached detailed late 16-bit pixel item style: compact clear silhouette, purposeful pixel clusters, colored material shading, restrained warm highlights, NO thick black outlines. A shallow downward three-quarter camera compatible with items resting on a dungeon floor. The game will reduce this image to the specified small native pixel bounds, so emphasize readable material and shape, not tiny photographic texture. True transparent alpha around and through openings. No surrounding floor, backdrop, external cast shadow, hands, labels, UI or other items. A handsome old book bound in GREEN leather, CLOSED, laid flat with front cover visible in shallow perspective. Thick cream pages and worn dark green binding, no title or words.

#### items/book_open.png

- In-game story pairing: Open state shared by the Library books. Room 136 identifies the blue, green, purple, and white books; this is their shared open-book pose.
- Generated source: exec-d89842d7-bd83-4bbc-afa0-cdbf4b00df36.png

> Use case: illustration-story. ONE transparent-background game item sprite for the established Zork II Game Boy Advance adventure. Match the attached detailed late 16-bit pixel item style: compact clear silhouette, purposeful pixel clusters, colored material shading, restrained warm highlights, NO thick black outlines. A shallow downward three-quarter camera compatible with items resting on a dungeon floor. The game will reduce this image to the specified small native pixel bounds, so emphasize readable material and shape, not tiny photographic texture. True transparent alpha around and through openings. No surrounding floor, backdrop, external cast shadow, hands, labels, UI or other items. The reference is the EXACT object's appearance to preserve, changing only its state or floor angle. An old leather book OPEN flat to two blank yellowed paper pages, gently curved spine and visible dark purple binding edge. Downward shallow three-quarter floor/table view, no stand, no title or text, no inserted stamp.

#### items/book_purple.png

- In-game story pairing: Room 136, Library: “Lying in the dust, and covered with mold, is a purple book.” The purple book also contains a Flathead stamp in Room 198.
- Generated source: exec-1316f668-7ef0-4a96-b0e6-9f76e5591c9b.png

> Use case: illustration-story. ONE transparent-background game item sprite for the established Zork II Game Boy Advance adventure. Match the attached detailed late 16-bit pixel item style: compact clear silhouette, purposeful pixel clusters, colored material shading, restrained warm highlights, NO thick black outlines. A shallow downward three-quarter camera compatible with items resting on a dungeon floor. The game will reduce this image to the specified small native pixel bounds, so emphasize readable material and shape, not tiny photographic texture. True transparent alpha around and through openings. No surrounding floor, backdrop, external cast shadow, hands, labels, UI or other items. An old PURPLE leather book, CLOSED, lying flat in shallow perspective, dusty and mold-spotted at edges. Deep subdued purple cover, warm cream page edges, no readable writing.

#### items/book_white.png

- In-game story pairing: Room 136, Library: “Right beside the purple book sits a white one.”
- Generated source: exec-6f938e1a-d033-45d1-a361-886562cccd20.png

> Use case: illustration-story. ONE transparent-background game item sprite for the established Zork II Game Boy Advance adventure. Match the attached detailed late 16-bit pixel item style: compact clear silhouette, purposeful pixel clusters, colored material shading, restrained warm highlights, NO thick black outlines. A shallow downward three-quarter camera compatible with items resting on a dungeon floor. The game will reduce this image to the specified small native pixel bounds, so emphasize readable material and shape, not tiny photographic texture. True transparent alpha around and through openings. No surrounding floor, backdrop, external cast shadow, hands, labels, UI or other items. An old book with a plain WHITE binding, CLOSED, laid flat at shallow three-quarter angle. Aged ivory-white cover with muted gray edge, cream pages, no title or words.

#### items/brick.png

- In-game story pairing: Room 225: “There is a square brick here which feels like clay.”
- Generated source: exec-e8c91207-fe97-4c59-aaed-bc914031fb3c.png

> Use case: illustration-story. ONE transparent-background game item sprite for the established Zork II Game Boy Advance adventure. Match the attached detailed late 16-bit pixel item style: compact clear silhouette, purposeful pixel clusters, colored material shading, restrained warm highlights, NO thick black outlines. A shallow downward three-quarter camera compatible with items resting on a dungeon floor. The game will reduce this image to the specified small native pixel bounds, so emphasize readable material and shape, not tiny photographic texture. True transparent alpha around and through openings. No surrounding floor, backdrop, external cast shadow, hands, labels, UI or other items. A small SQUARE CLAY BRICK of explosive putty, dull reddish-brown, soft slightly irregular edges and a tiny dark recess to insert a fuse. Lying flat in three-quarter view, no fuse installed, no dynamite sticks, no letters.

#### items/broken_lantern.png

- In-game story pairing: Object 167, unusable brass lantern state. The prompt depicts the broken lantern art used by the game; no separate first-look sentence is recorded for this state.
- Generated source: exec-c375f03f-05b2-492c-bf01-c58b443247cd.png

> Use case: illustration-story. ONE transparent-background game item sprite for the established Zork II Game Boy Advance adventure. Match the attached detailed late 16-bit pixel item style: compact clear silhouette, purposeful pixel clusters, colored material shading, restrained warm highlights, NO thick black outlines. A shallow downward three-quarter camera compatible with items resting on a dungeon floor. The game will reduce this image to the specified small native pixel bounds, so emphasize readable material and shape, not tiny photographic texture. True transparent alpha around and through openings. No surrounding floor, backdrop, external cast shadow, hands, labels, UI or other items. A BROKEN BRASS LANTERN lying on its side. Same old upright brass Zork lamp body and loop handle, now bent and visibly crushed, cracked gray glass, no flame or glow. No separate shards or debris outside the compact sprite.

#### items/bucket.png

- In-game story pairing: Rooms 52 and 119, Bucket / Circular Room: “There is a wooden bucket here, 3 feet in diameter and 3 feet high.”
- Generated source: exec-c0fbc573-b089-4f15-83da-9c5036685760.png

> Use case: illustration-story. ONE transparent-background game item sprite for the established Zork II Game Boy Advance adventure. Match the attached detailed late 16-bit pixel item style: compact clear silhouette, purposeful pixel clusters, colored material shading, restrained warm highlights, NO thick black outlines. A shallow downward three-quarter camera compatible with items resting on a dungeon floor. The game will reduce this image to the specified small native pixel bounds, so emphasize readable material and shape, not tiny photographic texture. True transparent alpha around and through openings. No surrounding floor, backdrop, external cast shadow, hands, labels, UI or other items. A sturdy THREE-FOOT wooden well bucket, cylindrical staves with two dark iron bands and a thick oval open rim, dark empty interior visible. Broad tub proportions, about as high as its diameter, a plain short iron bail handle folded against the side, no rope. Native 42x34 pixels.

#### items/cage.png

- In-game story pairing: Room 241, after the robot crushes it: “There is a mangled steel cage here.”
- Generated source: exec-88b192d5-550e-4397-beee-97493139a19d.png

> Use case: illustration-story. ONE transparent-background game item sprite for the established Zork II Game Boy Advance adventure. Match the attached detailed late 16-bit pixel item style: compact clear silhouette, purposeful pixel clusters, colored material shading, restrained warm highlights, NO thick black outlines. A shallow downward three-quarter camera compatible with items resting on a dungeon floor. The game will reduce this image to the specified small native pixel bounds, so emphasize readable material and shape, not tiny photographic texture. True transparent alpha around and through openings. No surrounding floor, backdrop, external cast shadow, hands, labels, UI or other items. A MANGLED STEEL CAGE after a strong robot crushes and lifts it. A compact low heap of bent iron bars and a warped rectangular base, twisted but clearly one damaged cage, dull blue-gray steel with muted highlights. Lying on floor, no robot, gas or skull.

#### items/candy.png

- In-game story pairing: Room 131: “There is a package of candied goodies here.” This is the candy used to put the embedded lizard head to sleep.
- Generated source: exec-3b39bd28-c0fd-4537-9c83-3e338a2817d6.png

> Use case: illustration-story. ONE transparent-background game item sprite for the established Zork II Game Boy Advance adventure. Match the attached detailed late 16-bit pixel item style: compact clear silhouette, purposeful pixel clusters, colored material shading, restrained warm highlights, NO thick black outlines. A shallow downward three-quarter camera compatible with items resting on a dungeon floor. The game will reduce this image to the specified small native pixel bounds, so emphasize readable material and shape, not tiny photographic texture. True transparent alpha around and through openings. No surrounding floor, backdrop, external cast shadow, hands, labels, UI or other items. A slightly DAMP but valuable small PACKAGE OF RARE CANDIES, folded old cream-and-muted-green waxed paper wrapper with a few colorful wrapped sweets peeking through a small open fold. Resting flat, no lettering, modern branding or giant loose candy.

#### items/club.png

- In-game story pairing: Object 68, the wooden club. Its burned-black head is an item state/design detail; no separate first-look sentence is recorded in the bundled room descriptions.
- Generated source: exec-273e9b9e-6245-40fe-9933-c42bed82fd73.png

> Use case: illustration-story. ONE transparent-background game item sprite for the established Zork II Game Boy Advance adventure. Match the attached detailed late 16-bit pixel item style: compact clear silhouette, purposeful pixel clusters, colored material shading, restrained warm highlights, NO thick black outlines. A shallow downward three-quarter camera compatible with items resting on a dungeon floor. The game will reduce this image to the specified small native pixel bounds, so emphasize readable material and shape, not tiny photographic texture. True transparent alpha around and through openings. No surrounding floor, backdrop, external cast shadow, hands, labels, UI or other items. A LONG old WOODEN CLUB lying flat diagonally, thick blunt head CURIOUSLY BURNED BLACK at its end, narrowed simple handle. Natural dark oak with a single large scorched patch. No nails or spikes.

#### items/coin.png

- In-game story pairing: Room 246: “There is an engraved zorkmid here.”
- Generated source: exec-522455f3-a65e-4249-bcf7-a72607c5a027.png

> Use case: illustration-story. ONE transparent-background game item sprite for the established Zork II Game Boy Advance adventure. Match the attached detailed late 16-bit pixel item style: compact clear silhouette, purposeful pixel clusters, colored material shading, restrained warm highlights, NO thick black outlines. A shallow downward three-quarter camera compatible with items resting on a dungeon floor. The game will reduce this image to the specified small native pixel bounds, so emphasize readable material and shape, not tiny photographic texture. True transparent alpha around and through openings. No surrounding floor, backdrop, external cast shadow, hands, labels, UI or other items. A priceless engraved gold ZORKMID COIN, a single broad flat old gold coin on its side at shallow downward angle with a tiny simplified flat-headed profile and rim engraving. No readable letters, no pile of coins, no sparkle effect.

#### items/collar.png

- In-game story pairing: Room 128, Kennel: “A gigantic dog collar, large enough for three rhinoceros-sized dogs, is lying amidst the debris.”
- Generated source: exec-03dc78b9-d142-44f0-baac-43d1e0abae2d.png

> Use case: illustration-story. ONE transparent-background game item sprite for the established Zork II Game Boy Advance adventure. Match the attached detailed late 16-bit pixel item style: compact clear silhouette, purposeful pixel clusters, colored material shading, restrained warm highlights, NO thick black outlines. A shallow downward three-quarter camera compatible with items resting on a dungeon floor. The game will reduce this image to the specified small native pixel bounds, so emphasize readable material and shape, not tiny photographic texture. True transparent alpha around and through openings. No surrounding floor, backdrop, external cast shadow, hands, labels, UI or other items. A GIGANTIC dog collar large enough for an elephant-sized three-headed dog. A wide worn dark red-brown leather band forming a low broad open oval loop on the floor, stout brass buckle and a few dull brass rivets, clearly hollow in the middle with real alpha. No dog, chain, tag or lettering.

#### items/crown.png

- In-game story pairing: Room 132, inside the safe: “The excessively gaudy crown of Lord Dimwit Flathead sits in the safe.” Room 146, after removal: “Lord Dimwit's crown is here.”
- Generated source: exec-4fcb853b-c966-4c36-9579-1afa8b0b9597.png

> Use case: illustration-story. ONE transparent-background game item sprite for the established Zork II Game Boy Advance adventure. Match the attached detailed late 16-bit pixel item style: compact clear silhouette, purposeful pixel clusters, colored material shading, restrained warm highlights, NO thick black outlines. A shallow downward three-quarter camera compatible with items resting on a dungeon floor. The game will reduce this image to the specified small native pixel bounds, so emphasize readable material and shape, not tiny photographic texture. True transparent alpha around and through openings. No surrounding floor, backdrop, external cast shadow, hands, labels, UI or other items. The EXCESSIVELY GAUDY crown of Lord Dimwit Flathead. An old oversized golden crown with several thick high points, absurdly showy large red green blue jewels and a dark crimson velvet cap. Resting flat on its band, no floating glow or pedestal.

#### items/dead_serpent.png

- In-game story pairing: Room 17: “There is a dead sea serpent in a heap here.”
- Generated source: exec-b23e6331-0e02-4482-a321-69abc8abed1f.png

> Use case: identity-preserve. Create exactly ONE additional state sprite of this EXACT approved Zork II baby sea serpent. The reference is a nearest-neighbor enlargement of the canonical 47x26 pixel swimming sprite; follow its pixels and character design closely, not a new concept. STORY: this same creature spills from its shattered aquarium, bites the sword, tries to slither toward the player, cannot breathe, and dies. There is NO growth, species change or transformation.
> New pose only: the SAME thin eel-like body lies dead on a wet floor, extended in a loose shallow sideways S, head resting on the ground toward lower-left, eye closed, tapering tail to right. No raised neck, upright coil, hovering body or disconnected segments. Preserve the short small head silhouette and olive/amber crest confined to its head, modest curved muzzle, thin continuous teal neck and body, pale cool underside, teal edge clusters and exact understated pixel-art material style. Relative to a 50px-wide silhouette its head should be only roughly 7-8 pixels wide, its slender body about 2-3 pixels thick: NO enlarged crocodile jaw, bulbous baby-dragon face, thick torso, added horns, fins along the back, legs or wings. Do not redesign it to be cute. Same actual creature size; allow the pose's overall bounding box to flatten to approximately 50x13 native pixels. Match the reference's small clustered 16-bit pixels and restrained colored edges. True transparent RGBA background, no ground, external cast shadow, water, props, gore, words, border or other pose.

#### items/fuse.png

- In-game story pairing: Room 206, Cobwebby Corridor: “There is a coil of black, braided string here.” The game uses this coil as the fuse.
- Generated source: exec-053db649-a8d6-41e6-951d-65aba0abad1d.png

> Use case: illustration-story. ONE transparent-background game item sprite for the established Zork II Game Boy Advance adventure. Match the attached detailed late 16-bit pixel item style: compact clear silhouette, purposeful pixel clusters, colored material shading, restrained warm highlights, NO thick black outlines. A shallow downward three-quarter camera compatible with items resting on a dungeon floor. The game will reduce this image to the specified small native pixel bounds, so emphasize readable material and shape, not tiny photographic texture. True transparent alpha around and through openings. No surrounding floor, backdrop, external cast shadow, hands, labels, UI or other items. A coil of BLACK BRAIDED STRING used as an explosive fuse. Dark charcoal braided cord in two flat loops on the ground, one short loose end, subtle gray fiber highlights. No rope-brown tint, no lit spark, no bomb.

#### items/green_note.png

- In-game story pairing: Room 187: “There is a green piece of paper here.”
- Generated source: exec-d7b17592-1bd7-4446-ac5c-587d7b72e728.png

> Use case: illustration-story. ONE transparent-background game item sprite for the established Zork II Game Boy Advance adventure. Match the attached detailed late 16-bit pixel item style: compact clear silhouette, purposeful pixel clusters, colored material shading, restrained warm highlights, NO thick black outlines. A shallow downward three-quarter camera compatible with items resting on a dungeon floor. The game will reduce this image to the specified small native pixel bounds, so emphasize readable material and shape, not tiny photographic texture. True transparent alpha around and through openings. No surrounding floor, backdrop, external cast shadow, hands, labels, UI or other items. A small folded GREEN PIECE OF PAPER with a few dark unreadable printed line marks, worn creased pale sage-green paper, lying flat on the floor. No readable words or logo.

#### items/letter_opener.png

- In-game story pairing: Room 16, on the tea table: “A letter opener” appears in the table’s item list. In Room 46 it is inserted into the keyhole; the sprite is the loose opener pose.
- Generated source: exec-c060a47b-5a6e-4fe8-9b63-83812af2b326.png

> Use case: illustration-story. ONE transparent-background game item sprite for the established Zork II Game Boy Advance adventure. Match the attached detailed late 16-bit pixel item style: compact clear silhouette, purposeful pixel clusters, colored material shading, restrained warm highlights, NO thick black outlines. A shallow downward three-quarter camera compatible with items resting on a dungeon floor. The game will reduce this image to the specified small native pixel bounds, so emphasize readable material and shape, not tiny photographic texture. True transparent alpha around and through openings. No surrounding floor, backdrop, external cast shadow, hands, labels, UI or other items. An antique LETTER OPENER lying flat, short narrow dull silver blade, tiny rounded point, simple worn ivory and brass handle, clearly a desk tool rather than a sword. Native 28x9 pixels.

#### items/lizard_head_asleep.png

- In-game story pairing: Room 28, Guarded Room: “Imbedded in the door is a nasty-looking lizard head, with sharp teeth and beady eyes.” Sleep state: its eyes close after it eats the candy.
- Generated source: exec-2173c73e-4550-4cbd-9402-1874fab2048d.png

> Use case: illustration-story. ONE transparent-background game item sprite for the established Zork II Game Boy Advance adventure. Match the attached detailed late 16-bit pixel item style: compact clear silhouette, purposeful pixel clusters, colored material shading, restrained warm highlights, NO thick black outlines. A shallow downward three-quarter camera compatible with items resting on a dungeon floor. The game will reduce this image to the specified small native pixel bounds, so emphasize readable material and shape, not tiny photographic texture. True transparent alpha around and through openings. No surrounding floor, backdrop, external cast shadow, hands, labels, UI or other items. The reference is the EXACT object's appearance to preserve, changing only its state or floor angle. The SAME olive-scaled nasty-looking lizard HEAD embedded in a door, now asleep after eating candy: beady eyes CLOSED, mouth relaxed closed, nostrils still, no body, limbs, tail, plaque or wood background. Same view, outline, scales and short neck stump as awake pose.

#### items/lizard_head_awake.png

- In-game story pairing: Room 28, Guarded Room: “Imbedded in the door is a nasty-looking lizard head, with sharp teeth and beady eyes. The eyes move to watch you approach.”
- Generated source: exec-62adf13e-52e0-465d-87b7-3bdf6b17e1ec.png

> Use case: illustration-story. ONE transparent-background game item sprite for the established Zork II Game Boy Advance adventure. Match the attached detailed late 16-bit pixel item style: compact clear silhouette, purposeful pixel clusters, colored material shading, restrained warm highlights, NO thick black outlines. A shallow downward three-quarter camera compatible with items resting on a dungeon floor. The game will reduce this image to the specified small native pixel bounds, so emphasize readable material and shape, not tiny photographic texture. True transparent alpha around and through openings. No surrounding floor, backdrop, external cast shadow, hands, labels, UI or other items. Only the HEAD of a nasty-looking LIZARD EMBEDDED in a wooden door, no body, limbs, tail, mount or wood background. Olive-scaled reptile head facing player, sharp small teeth, beady eyes OPEN, nostrils sniffing. A narrow neck stump ends cleanly for embedding into the door. Restrained menacing expression, not cartoon.

#### items/necklace.png

- In-game story pairing: Rooms 38 and 134: “There is a pearl necklace here with hundreds of large pearls.”
- Generated source: exec-d166bfd3-a627-46ae-aae4-d6e528ffff6c.png

> Use case: illustration-story. ONE transparent-background game item sprite for the established Zork II Game Boy Advance adventure. Match the attached detailed late 16-bit pixel item style: compact clear silhouette, purposeful pixel clusters, colored material shading, restrained warm highlights, NO thick black outlines. A shallow downward three-quarter camera compatible with items resting on a dungeon floor. The game will reduce this image to the specified small native pixel bounds, so emphasize readable material and shape, not tiny photographic texture. True transparent alpha around and through openings. No surrounding floor, backdrop, external cast shadow, hands, labels, UI or other items. A PEARL NECKLACE with many small large white pearls, arranged as a loose long oval strand lying flat, warm ivory pearls with restrained tiny highlights, tiny old gold clasp. Real alpha inside the oval, no box, bust or jewelry stand.

#### items/place_mat.png

- In-game story pairing: Room 16, on the tea table: “A place mat” appears in the table’s item list.
- Generated source: exec-d98264b6-e478-4553-aa07-b1c116af0f0e.png

> Use case: illustration-story. ONE transparent-background game item sprite for the established Zork II Game Boy Advance adventure. Match the attached detailed late 16-bit pixel item style: compact clear silhouette, purposeful pixel clusters, colored material shading, restrained warm highlights, NO thick black outlines. A shallow downward three-quarter camera compatible with items resting on a dungeon floor. The game will reduce this image to the specified small native pixel bounds, so emphasize readable material and shape, not tiny photographic texture. True transparent alpha around and through openings. No surrounding floor, backdrop, external cast shadow, hands, labels, UI or other items. A thin rectangular old woven table PLACE MAT, flexible natural straw fibers and faded green border. Laid FLAT, clear shallow perspective rectangular shape, plain empty top. Native 25x9 pixels.

#### items/portrait.png

- In-game story pairing: Room 49, Chairman’s Office: “A portrait of J. Pierpont Flathead hangs on the wall.”
- Generated source: exec-8438f318-09a1-4c69-989a-05b197bd766b.png

> Use case: illustration-story. ONE transparent-background game item sprite for the established Zork II Game Boy Advance adventure. Match the attached detailed late 16-bit pixel item style: compact clear silhouette, purposeful pixel clusters, colored material shading, restrained warm highlights, NO thick black outlines. A shallow downward three-quarter camera compatible with items resting on a dungeon floor. The game will reduce this image to the specified small native pixel bounds, so emphasize readable material and shape, not tiny photographic texture. True transparent alpha around and through openings. No surrounding floor, backdrop, external cast shadow, hands, labels, UI or other items. A small rectangular WALL PORTRAIT of J. Pierpont Flathead, an ancient fictional underground banker. Bust of a severe broad flat-headed older human man in dark old formal coat, subtle tiny face, sepia painting in a plain worn gilded rectangular frame. Straight-on vertical frame, no wall, no stand, no words or plaque. Native 24x30, so simple broad readable features.

#### items/portrait_floor.png

- In-game story pairing: Room 56: “The portrait of J. Pierpont Flathead is here.” This is the removed, floor-resting pose.
- Generated source: exec-45fc13f9-935a-4ead-8872-9ae8dfb2d67f.png

> Use case: illustration-story. ONE transparent-background game item sprite for the established Zork II Game Boy Advance adventure. Match the attached detailed late 16-bit pixel item style: compact clear silhouette, purposeful pixel clusters, colored material shading, restrained warm highlights, NO thick black outlines. A shallow downward three-quarter camera compatible with items resting on a dungeon floor. The game will reduce this image to the specified small native pixel bounds, so emphasize readable material and shape, not tiny photographic texture. True transparent alpha around and through openings. No surrounding floor, backdrop, external cast shadow, hands, labels, UI or other items. The reference is the EXACT object's appearance to preserve, changing only its state or floor angle. The same small old sepia banker portrait in a worn gilded rectangular frame, now LYING FLAT face-up on the dungeon floor, shallow downward three-quarter perspective, broad rectangular frame seen as foreshortened trapezoid. Severe broad flat-headed older man in dark old formal coat, tiny simplified face. No ground or shadow outside the frame.

#### items/repellent.png

- In-game story pairing: Room 207, Room 8: “A spray can is in the corner. In large type is the legend ‘Frobozz Magic Grue Repellent’.”
- Generated source: exec-7f6eae0e-25b0-4cb9-8df1-d34119ffbc1f.png

> Use case: illustration-story. ONE transparent-background game item sprite for the established Zork II Game Boy Advance adventure. Match the attached detailed late 16-bit pixel item style: compact clear silhouette, purposeful pixel clusters, colored material shading, restrained warm highlights, NO thick black outlines. A shallow downward three-quarter camera compatible with items resting on a dungeon floor. The game will reduce this image to the specified small native pixel bounds, so emphasize readable material and shape, not tiny photographic texture. True transparent alpha around and through openings. No surrounding floor, backdrop, external cast shadow, hands, labels, UI or other items. A small old-fashioned metal SPRAY CAN of Frobozz Magic GRUE REPELLENT. Slender dull green-gray cylinder, plain muted cream band, simple small dark nozzle and cap. No readable label, no modern logo or poison symbol. Upright resting on its flat base.

#### items/rose.png

- In-game story pairing: Garden story context: Room 234 describes “a small open structure” in the center of a rosebed, and Room 218 describes a rose arbor. The game’s loose rose object has no separate first-look sentence in those room descriptions.
- Generated source: exec-ddfda375-9b99-473c-9c9f-b8877294f8bf.png

> Use case: illustration-story. ONE transparent-background game item sprite for the established Zork II Game Boy Advance adventure. Match the attached detailed late 16-bit pixel item style: compact clear silhouette, purposeful pixel clusters, colored material shading, restrained warm highlights, NO thick black outlines. A shallow downward three-quarter camera compatible with items resting on a dungeon floor. The game will reduce this image to the specified small native pixel bounds, so emphasize readable material and shape, not tiny photographic texture. True transparent alpha around and through openings. No surrounding floor, backdrop, external cast shadow, hands, labels, UI or other items. A freshly picked single ROSE laid on its side: small pale blush-pink flower at left, slender green stem and two simple leaves extending right, no vase or ribbon. Readable silhouette at 23x13 pixels.

#### items/ruby.png

- In-game story pairing: Rooms 15 and 97: “On the floor lies a moby ruby.” / “There is a moby ruby lying here.”
- Generated source: exec-e6d12d37-0f30-4464-95f3-7e08073dbbb7.png

> Use case: illustration-story. ONE transparent-background game item sprite for the established Zork II Game Boy Advance adventure. Match the attached detailed late 16-bit pixel item style: compact clear silhouette, purposeful pixel clusters, colored material shading, restrained warm highlights, NO thick black outlines. A shallow downward three-quarter camera compatible with items resting on a dungeon floor. The game will reduce this image to the specified small native pixel bounds, so emphasize readable material and shape, not tiny photographic texture. True transparent alpha around and through openings. No surrounding floor, backdrop, external cast shadow, hands, labels, UI or other items. A single large brilliant RED RUBY gem resting on its side. Deep crimson faceted transparent stone, low oblong oval cut with a few restrained pale red facet glints, no metal setting, no stand or magical glow.

#### items/rusty_key.png

- In-game story pairing: Room 59, Dreary Room: “A rusty iron key is in place within the keyhole.”
- Generated source: exec-1bac2a27-fb7a-443e-8183-5561658db5ba.png

> Use case: illustration-story. ONE transparent-background game item sprite for the established Zork II Game Boy Advance adventure. Match the attached detailed late 16-bit pixel item style: compact clear silhouette, purposeful pixel clusters, colored material shading, restrained warm highlights, NO thick black outlines. A shallow downward three-quarter camera compatible with items resting on a dungeon floor. The game will reduce this image to the specified small native pixel bounds, so emphasize readable material and shape, not tiny photographic texture. True transparent alpha around and through openings. No surrounding floor, backdrop, external cast shadow, hands, labels, UI or other items. A small rusty IRON skeleton key lying flat, dark oxidized iron with a round bow and single simple bit on a slender shaft. Old orange rust edge, no gold or jewels. Native 22x10 pixels.

#### items/stamp.png

- In-game story pairing: Room 78: “There is a Flathead stamp here.” Room 198 also lists a Flathead stamp inside the purple book.
- Generated source: exec-262dba9d-6d1e-4fae-8f0b-a1ae53da8942.png

> Use case: illustration-story. ONE transparent-background game item sprite for the established Zork II Game Boy Advance adventure. Match the attached detailed late 16-bit pixel item style: compact clear silhouette, purposeful pixel clusters, colored material shading, restrained warm highlights, NO thick black outlines. A shallow downward three-quarter camera compatible with items resting on a dungeon floor. The game will reduce this image to the specified small native pixel bounds, so emphasize readable material and shape, not tiny photographic texture. True transparent alpha around and through openings. No surrounding floor, backdrop, external cast shadow, hands, labels, UI or other items. A tiny rare Flathead POSTAGE STAMP, aged cream paper with clearly PERFORATED edges and a simple sepia flat-headed human profile at center. Lying flat at a very shallow angle. Readable silhouette at just 9x10 pixels, no letters or numbers.

#### items/steel_box_closed.png

- In-game story pairing: Room 22: “There is a dented steel box here.” The contents list includes “A fancy violin.”
- Generated source: exec-580ee636-207e-4ffc-a020-49f0c049843e.png

> Use case: illustration-story. ONE transparent-background game item sprite for the established Zork II Game Boy Advance adventure. Match the attached detailed late 16-bit pixel item style: compact clear silhouette, purposeful pixel clusters, colored material shading, restrained warm highlights, NO thick black outlines. A shallow downward three-quarter camera compatible with items resting on a dungeon floor. The game will reduce this image to the specified small native pixel bounds, so emphasize readable material and shape, not tiny photographic texture. True transparent alpha around and through openings. No surrounding floor, backdrop, external cast shadow, hands, labels, UI or other items. A dented rectangular STEEL BOX large enough to hold a violin. Old blue-gray sheet metal, a few small dents, simple hinged lid CLOSED, plain clasp at front. Lying flat on the ground in shallow three-quarter perspective. No lettering or contents.

#### items/steel_box_open.png

- In-game story pairing: Room 22, open-box state: the same dented steel box is open; the story lists a fancy violin as its contents. The closed-state room line is “There is a dented steel box here.”
- Generated source: exec-5325e408-318a-41e8-a806-f2492084d1ff.png

> Use case: illustration-story. ONE transparent-background game item sprite for the established Zork II Game Boy Advance adventure. Match the attached detailed late 16-bit pixel item style: compact clear silhouette, purposeful pixel clusters, colored material shading, restrained warm highlights, NO thick black outlines. A shallow downward three-quarter camera compatible with items resting on a dungeon floor. The game will reduce this image to the specified small native pixel bounds, so emphasize readable material and shape, not tiny photographic texture. True transparent alpha around and through openings. No surrounding floor, backdrop, external cast shadow, hands, labels, UI or other items. The reference is the EXACT object's appearance to preserve, changing only its state or floor angle. Same dented blue-gray steel violin-sized box, hinged lid fully OPEN toward the rear, empty dark metal interior, worn plain clasp. Shallow downward three-quarter floor view. No contents.

#### items/violin.png

- In-game story pairing: Room 22, inside the steel box: “The steel box contains: A fancy violin.”
- Generated source: exec-69d0ecda-8d3f-4659-b6c5-e39530623b1d.png

> Use case: illustration-story. ONE transparent-background game item sprite for the established Zork II Game Boy Advance adventure. Match the attached detailed late 16-bit pixel item style: compact clear silhouette, purposeful pixel clusters, colored material shading, restrained warm highlights, NO thick black outlines. A shallow downward three-quarter camera compatible with items resting on a dungeon floor. The game will reduce this image to the specified small native pixel bounds, so emphasize readable material and shape, not tiny photographic texture. True transparent alpha around and through openings. No surrounding floor, backdrop, external cast shadow, hands, labels, UI or other items. A fine old Stradivarius VIOLIN laid on its back diagonally, warm amber varnished wood, elegant two-lobed body, thin neck, small scroll, four fine strings, no separate bow. Shallow downward three-quarter view, readable at 34x15 pixels.

#### items/bucket_pov.png

- In-game story pairing: Room 119: “There is a wooden bucket here, 3 feet in diameter and 3 feet high.” This is the first-person view used while the player is inside the bucket.
- Generated source: exec-394f81e8-148a-4d6d-985e-7519421411af.png

> Production Zork GBA art. Native scene240x102 with source rows10..85 visible, or transparent sprite in stated bounds. Established detailed late16-bit pixel clusters, restrained colored edges and subdued earth/slate shadows. No text, UI, border or watermark. Use case: illustration-story. Exactly ONE transparent game sprite: INSIDE the same three-foot WOODEN BUCKET, player's first-person viewpoint. A broad shallow semicircular curved oak rim across bottom, inner wooden staves visible below rim, muted rusty iron hoop. Camera is inside looking out OVER the low rim; center above rim is transparent to show the room behind. Match the reference bucket's golden brown wood, colored edges and restrained detailed16-bit pixel clusters, same materials. Final native silhouette176x24 pixels, extremely wide and shallow. Bottom cropped deliberately as a POV foreground. No complete outside bucket silhouette, balloon, wicker, handle arch across top, floor, water, props, external shadow or background. Real transparent RGBA.

#### items/blue_label.png

- In-game story pairing: Zork II object 138, the blue label from the hot-air balloon basket. The basket description in room 169 reads: “The cloth bag is draped over the side of the basket. Directly in the middle of the basket is a metal receptacle which is closed. A braided wire is dangling over the side of the basket.” The story does not print a separate first-look sentence for the label.
- Saved prompt copied in full below.

> Use case: illustration-story. Asset type: one isolated small portable item sprite for a late-16-bit pixel-art Zork GBA adventure. Draw one BLUE PAPER LABEL, a small rectangular paper tag that can be picked up from a hot-air balloon basket. Deep muted cobalt-blue paper, one folded pale blue corner, a tiny punched hole near one edge, subtle crease and a few tiny dark ink strokes that are not readable words. Lay it almost flat in a shallow downward three-quarter view, with a slightly uneven cut edge so it reads as a physical label rather than a folded leaflet. Deliberate chunky pixel clusters, warm upper-left highlight, cool slate shadows, colored edge pixels, very restrained black outline. Keep the silhouette compact and readable at about 14 by 8 native pixels; fill most of the image. True transparent alpha. One object only. No tan paper, no full leaflet, no string, no hands, no backdrop, no floor, no cast shadow, no text, no UI, no border.

### Zork II encounter prompts

### Zork II

#### Wizard of Frobozz · `assets/encounter-options/imagegen-sprites/wizard.png`

- In-game story pairing, room 18: “The Wizard of Frobozz is here, eyeing you warily.”

> One 48×50 human wizard, silver beard, muted indigo pointed hat and blue-mauve robe, one empty hand raised and the other at rest. No staff or wand. Keep the hat and robe compact so the face and visible hands stay large enough to read.

Append the human face and proportions paragraph.

#### Unicorn · `assets/encounter-options/imagegen-sprites/unicorn.png`

- In-game story pairing, room 26: “There is a beautiful unicorn here cropping grass.”

> One 68×50 ivory unicorn. Keep the full deep horse ribcage, muscular shoulder and hip, one horn and a plain gold neck ribbon. Four legs with near legs clearly grown from body and far legs tucked subtly behind. Three-quarter body, head turned to the player. Use broad cream, cool warm gray and muted slate value planes, with coherent clusters for mane and tail.

#### Baby sea serpent · `assets/encounter-options/imagegen-sprites/serpent.png`

- In-game story pairing, Aquarium Room (room 233): “The aquarium contains: A baby sea serpent.” After the aquarium breaks, the story describes the same creature as dead in a heap in room 17.

> One 50×50 young teal sea serpent coiled, lifting an S-shaped neck and turning its head toward the player. Same eyes and restrained amber-green crest; continuous coil, no feet, water or splash. Broad teal planes and three decorative scale clusters maximum.

#### Red dragon · `assets/encounter-options/imagegen-sprites/dragon.png`

- In-game story pairing: room 248 says, “A huge red dragon is lying here, blocking the entrance to a tunnel leading north.” The defeated state is described in room 57: “A huge dead dragon is lying half blocking the stream.”

> Two 64×46 frames side by side, standing and fallen. Keep the attached dragon's two ivory horns, low rust-red quadrupedal body, attached leather wings, inward-curling tail, forehead and muzzle. Head faces the player in both poses. Standing has four naturally attached legs; fallen on the belly has the same near legs tucked and far legs naturally concealed by the body. Keep the same shape, scale and horn spacing; use a large copper highlight plane, muted crimson midtone and deep burgundy shadow. Group scales and membrane folds into a handful of large shapes.

#### Cerberus · `assets/encounter-options/imagegen-sprites/cerberus.png`

- In-game story pairing, Cerberus Room (room 162): “There is a vicious-looking dog guarding the entrance. It is more or less your usual dog, except that it has three heads and is the size of an elephant.”

> One 78×48 front view of Cerberus. Exactly three mastiff heads all looking toward the player. The heads descend through three rooted necks into one broad, low chest. One coherent dog body, four obviously attached or partly occluded legs, one tail. Broad chest fur and tawny muzzle clusters, clean eyes, and compact highlight groups which distinguish all three muzzles. Do not add face accessories.

#### Robot · `assets/encounter-options/imagegen-sprites/robot.png`

- In-game story pairing: the story lists “There is a robot here.” in the Low Room (187) and related robot encounter states.

> One 40×48 robot with a wide solid rectangular chest, short low collar, chunky square steel limbs on copper pivots, broad feet, flat head, narrow cyan visor, and two steel clamp hands. Keep the attached robot's broad shoulders and arm span, roughly 31 out of the cell's 40 pixels, and 47 pixels tall. Intact straight edges and angular bevels. Box-section legs and arms, blue gunmetal, warm copper. Use three matte steel planes and a tiny copper or cyan light. Treat the prior design's proportions and sturdy silhouette as locked.

#### Gnome of Zurich · `assets/encounter-options/imagegen-sprites/banker.png`

- In-game story pairing: at the bank, room 133 says, “The gnome appears increasingly impatient.” In room 115, “The gnome clutches it possessively.”

> One 48×50 short adult gnome banker in a muted green-gray three-piece suit, obvious small spectacles and one closed compact steel deposit box. Bring the robe shadows and spectacles into the human lineup's consistent shapes, with clean face planes and expressive compact eyes.

Append the gnome face paragraph.

#### Princess · `assets/encounter-options/imagegen-sprites/princess.png`

- In-game story pairing, Dragon's Lair (room 201): “A beautiful young woman, wearing a dirty and bedraggled gown, sits on a rock in the corner. Her hair is unkempt and she is oblivious to your presence, almost in a trance.”

The standing pose follows the shared human model. The separately prompted seated pose is recorded under [Princess on the rock](#princess-on-the-rock); both poses are in this output sheet.

#### Demon · `assets/encounter-options/imagegen-sprites/demon.png`

- In-game story pairing, room 229: “There is a demon floating in midair here.”

> One 48×50 broad-shouldered humanoid demon with plum-gray skin, two stubby backward horns, one narrow curling tail, empty hands, no wings. Use the same proportions and face planes as the sturdier human in the reference, with unmistakably demonic head shape and muted spark-lit eyes.

Use the resting pose with one arm descending from each shoulder and the hands visible on opposite sides of the torso.

#### Volcano gnome · `assets/encounter-options/imagegen-sprites/volcano_gnome.png`

- In-game story pairing: volcano-route gnome encounter (object 239); the captured room descriptions do not include a separate first-look sentence for this figure.

> One 48×50 short adult gnome in a dusty dark leather hood or cap, goggles, umber apron, and short boots. Readable goggle lenses and broad planes suggest warm reflected forge light over cool cave shadow.

Append the gnome face paragraph.

### Dragon guarding the tunnel

- In-game story pairing, Dragon Room (room 248): “Smoke curls from his nostrils and out between his teeth.” The prompt depicts the awake guarding state.

> Edit the approved Zork GBA pixel art dragon sheet. Output exactly ONE new isolated full-body pose of that exact same rust-red dragon, alive and lying belly-down low on the floor with its folded legs close to its body, guarding a tunnel. Use the fallen pose's overall size and crouch as the structure. The eyes are OPEN, head held up a little at the end of the same thick neck and facing the player, watchful. Preserve the same two closely spaced ivory horns, folded copper bat wings, red scales, curl of tail, body design and proportions, warm upper-left lighting, dark berry shadows and chunky 16-bit pixel shading. The visible face at native size is important. Keep all anatomy connected and naturally foreshortened. Logical cell 64×46, body a low broad silhouette, roughly 30–33 px tall. Genuine transparent background, no ground, smoke, labels, or other poses.

### Princess on the rock

- In-game story pairing, Dragon's Lair (room 201): she sits on a rock in a dirty, bedraggled gown and “is oblivious to your presence, almost in a trance.”

> Edit the CENTER character in the approved GBA human lineup into exactly one isolated seated sprite. This is Zork II's first view of the princess in the Dragon's Lair. She is a young adult woman who SITS UPRIGHT on a low rough angular rock in the corner, almost in a trance, oblivious to the player. Her body is seated in a modest natural pose with knees bent and boots or gown hem touching the floor, hands at rest on her knees, slightly bowed head with unfocused or lidded eyes. Same auburn hair, somewhat unkempt, thin brass circlet, and dusty rose floor-length gown with a dirt-darkened hem. Use the same restrained human face planes, chunky connected 16-bit detail, warm upper-left highlights, and the second reference's muted basalt colors for the distinct small dark rock she sits on. The small seat rock is part of the single sprite, flush down to the implied ground. Shallow three-quarter view toward screen left, front of her face a bit visible. Envision about 36×34 GBA native pixels in the complete figure including rock. Keep the final image transparent, no terrain beyond that attached rock seat, no floor, props, glow, wall, border, text, or second person.

### Swimming serpent

- In-game story pairing, Aquarium Room (room 233): “A baby sea serpent” lives in the aquarium; this prompt describes its swimming state before the aquarium breaks.

> Edit the baby sea-serpent in the first reference into ONE clear full-body MID-SWIM pixel sprite for the second image's Zork II aquarium. Preserve the approved teal scales, olive crest, wary amber eye, chunky 16-bit shaded pixel technique and recognizable face. Change its pose completely: the entire slim body is suspended in the water in a long open S curve at a shallow diagonal, head high at the left and looking sideways toward the player, body rises and curves down, with a visible narrow tail streaming back to the right and slightly up. The curves are loose and open with transparent gaps, like an eel in motion. No stacked loops, grounded coil, floor contact or upright resting stance. Wide silhouette approximately 42×24 logical GBA pixels. Keep a connected slender body and tail, a simple face and dark teal plus cool upper-left reflected light. Transparent RGBA. No bubbles, water pixels, shadows, labels, scenery or extra figures.

### Friendly Cerberus

- In-game story state: the same three-headed dog from the Cerberus Room after it accepts the collar and becomes friendly, instead of guarding the crypt entrance.

The guarding and collared poses depict the same `zork2.cerberus` entity. Derive the relaxed expression from `imagegen-sprites/cerberus.png`; keep the three heads, reddish fur, body, connected four legs and single tail. The collar is a separate state-driven overlay. See [Friendly Cerberus color and shading edit](#friendly-cerberus-color-and-shading-edit) for the final edit prompt.

Fit the transparent sprite while preserving its source aspect ratio. Compare alpha-trimmed production sizes: guarding 59×55, friendly 58×56. Do not stretch an entire drawing to the guarding sheet's 91×56 pre-trim dimensions, which include transparent side padding.

### Friendly Cerberus color and shading edit

- In-game story state: same Cerberus after the player tames it with the collar; this edit changes its relaxed palette while preserving that friendly pose.

Generated with the built-in ImageGen tool on November 19, 2026. The active sprite is
`imagegen-sprites/cerberus_friendly.png` (58 × 56 px). The previous version is preserved as
`retired-sprites/cerberus_friendly_pre_palette.png`.

**Edit target:** the previous friendly pose. **Style reference:** `imagegen-sprites/cerberus.png`,
the guarding pose of the same story entity. The anatomy, three head shapes, relaxed pose,
silhouette, chest chevrons and transparency were kept while shifting the coat from bright
orange toward the guarding pose's muted russet and burnt umber, with more clustered pixel
shading.

> Use case: precise-object-edit. Asset type: Zork II three-headed Cerberus encounter sprite. Image 1 is the exact edit target, the friendly Cerberus pose. Image 2 is the same entity's guarding-pose palette and pixel-shading reference. Change only the fur colors and shading texture in Image 1: shift its bright orange-red body toward the guarding sprite's muted deep russet and burnt umber, with the same restrained copper highlights and dark brown shadows. Replace the smooth airbrushed gradients with a few crisp, deliberately clustered 16-bit color planes like Image 2. Preserve Image 1's exact relaxed pose, overall silhouette and size, all three head shapes and facing directions, ears, eyes, muzzles, body width, legs, paws, chest chevrons, existing transparency and pixel-art detail. Keep the friendly expression. Do not add or remove a collar, alter the anatomy, move any limb, change the camera, add black linework, create a background or cast shadow, or add text or UI. Output one transparent sprite.

The Balloon envelope prompt is copied into shared.md with the grouped item-sheet prompts.

## Room sprite overlays

These separate transparent sprites are layered over room backgrounds or vehicles. Their prompts are reconstructed from the production PNGs and the bundled Zork II story.

### Deflated balloon cloth bag · `assets/items/balloon_cloth_bag.png`

- Story pairing, Volcano Bottom (room 176):
  > An enormous cloth bag is draped over the side and is firmly attached to the basket.
- This 35×19 sprite is the collapsed bag shown while the player is aboard the basket; the basket and inflated envelope use separate art.

> **Reconstructed ImageGen prompt:** Create one isolated transparent sprite of the hot-air balloon's enormous cloth bag in its deflated state, matching the Zork II production reference. Show a compact, sagging heap of ochre-gold canvas with gathered folds and a pinched attachment edge, its fabric draping downward as if hanging over the basket rim. Use broad warm highlights, brown fold shadows, and crisp late-16-bit pixel clusters; keep the collapsed silhouette readable at 35×19 native pixels. The basket is separate, so show cloth only. No flame, paper, rope, basket, background, floor, cast shadow, text, UI or border; genuine transparent alpha.

### Balloon newspaper kindling · `assets/items/balloon_newspaper.png`

- Story pairing, Volcano Bottom (room 176): after the player places newspaper in the receptacle, the game says, “The newspaper burns inside the receptacle.” The receptacle and flame are rendered separately.
- The 15×18 sprite is the compact paper bundle used as burner kindling, including when the story marks it lit.

> **Reconstructed ImageGen prompt:** Recreate the tiny Zork II balloon-burner newspaper sprite from the production reference as one isolated transparent 15×18 pixel cutout. Show a tightly crumpled and folded cream newspaper bundle, with a few dark gray printed marks too small to read, warm tan paper edges, and several deliberate folds that read clearly at native size. Keep it compact enough to sit inside the separate metal burner receptacle. No flame or smoke (the game draws the flame), basket, hands, room, floor, cast shadow, readable words, UI or border; genuine transparent alpha.

### Diamond floor window · `assets/items/diamond_floor_window.png`

- Story pairing, Oddly-angled Rooms: “On the floor is a very small diamond shaped window which is flickering dimly.” Other room states describe it as “dimly glowing,” “glowing,” “glowing brightly,” or “glowing serenely.”
- The same 23×11 pane is drawn over the floor in rooms 202, 121, 242, 75, 95, 142, 185 and 226. The renderer recolors its green glass pixels for the story's changing light state; keep the source pane unlit.

> **Reconstructed ImageGen prompt:** Recreate the tiny Zork II diamond floor window from the production reference as one isolated transparent 23×11 pixel sprite. Show a small, flat, diamond-shaped glass pane set in a narrow dull silver-gray metal rim, viewed almost straight down. Use a few cool slate and muted blue-green glass facets with crisp pixel edges; leave the green glass value plane clean and even so the game can recolor it for the different described glow states. No baked-in glow, floor, room, club, writing, cast shadow, UI or border; genuine transparent alpha.

### Menhir · `assets/items/menhir.png`

- Story pairing, Menhir Room (room 159):
  > One particularly large menhir, at least twenty feet tall and eight feet thick, is leaning against the wall blocking a dark opening leading southwest. On this side of the menhir is carved an ornate letter “F”.
- The sheet contains upright (25×46) and fallen (44×18) poses. When the wand makes it float, the story says, “The menhir floats majestically into the air, rising about ten feet. The passage beneath it beckons invitingly.”

> **Reconstructed ImageGen prompt:** Create a transparent two-pose sprite sheet of the same enormous Zork II limestone menhir, matching `assets/items/menhir.png`. Pose one is a narrow upright slab, 25×46 native pixels, with irregular chipped sides, a weathered pale-gray face, darker edge planes, and the ornate carved capital F visible on the face toward the player. Pose two is the same stone lying on its side, 44×18 native pixels, with matching rock texture and the carved face turned toward the viewer. Keep the two silhouettes separate and preserve their distinct native proportions. Use deliberate late-16-bit clusters and muted warm-gray highlights. No wall, passage, floor, floating effect, magic glow, text beyond the carved F, UI or border; genuine transparent alpha.
