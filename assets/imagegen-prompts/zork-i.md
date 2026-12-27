# Zork I ImageGen prompts

Consolidated Zork I prompt text follows. The completed coverage checklist records each production background's prompt mapping.

Shared art direction and reused prompt groups are indexed in [Shared prompts and assets](shared.md).

## Backgrounds

Saved and reconstructed background prompts are cataloged below. Reused prompt groups are in [Shared prompts and assets](shared.md).

### Background prompt coverage

The prompt bodies are copied below. These checkboxes track the follow-up background outputs; reconstructed prompts are labeled and paired with exact room or state text.

- [x] `z1_altar.png` — saved altar prompt copied below and paired with Altar room text.
- [x] `z1_barrow_outside.png` — reconstructed prompt paired with Stone Barrow room text below.
- [x] `z1_bat_room.png` — reconstructed prompt paired with Bat Room text below; bat and jade figurine remain separate sprites.
- [x] `z1_cellar_hatch_open.png` — saved overhead-hatch prompt copied below and paired with Cellar room text.
- [x] `z1_coal_mine.png` — reconstructed prompt paired with all four matching mine-room descriptions below.
- [x] `z1_cold_passage.png` — reconstructed prompt paired with Cold Passage room text below.
- [x] `z1_dam_base.png` — saved river-sheet prompt excerpt paired with Dam Base room text below.
- [x] `z1_dam_lobby.png` — saved room-sheet prompt excerpt paired with Dam Lobby room text below.
- [x] `z1_dam_low.png` — saved low-water/open-gates prompt copied below and paired with Dam and drained-reservoir text.
- [x] `z1_dam_open.png` — reconstructed state prompt paired with the dam sluice-open text below.
- [x] `z1_dam_refill.png` — saved prompt copied in full and paired with the dam refill text below.
- [x] `z1_dome.png` — reconstructed prompt paired with Dome Room text below.
- [x] `z1_east_west_passage.png` — reconstructed prompt paired with East-West Passage text below.
- [x] `z1_engraving_cave.png` — reconstructed prompt paired with Engravings Cave description and carving text below.
- [x] `z1_gas_room.png` — saved prompt copied below and paired with Gas Room text.
- [x] `z1_grate_cellar.png` — reconstructed from the locked-room art and paired with Grating Room text below.
- [x] `z1_grate_cellar_open.png` — reconstructed open-aperture state paired with the Grating Room event text below.
- [x] `z1_grate_clearing.png` — reconstructed closed-grate state paired with Clearing text below.
- [x] `z1_grate_clearing_leaves.png` — reconstructed covered-grate state paired with the Clearing and leaves text below.
- [x] `z1_grate_clearing_open.png` — reconstructed open-grate state paired with Clearing text below.
- [x] `z1_hatch_open.png` — saved hatch-state prompt copied below and paired with Living Room text.
- [x] `z1_hatch_open_shortcut.png` — reconstructed composite of saved hatch-open and Cyclops-shortcut states; paired with Living Room text below.
- [x] `z1_kitchen_shut.png` — saved window-state prompt copied below and paired with Kitchen text.
- [x] `z1_ladder_bottom.png` — saved ladder-sheet prompt copied below and paired with Ladder Bottom text.
- [x] `z1_ladder_top.png` — saved ladder-sheet prompt copied below and paired with Ladder Top text.
- [x] `z1_living_moved_shortcut.png` — reconstructed composite paired with Living Room text and rug/shortcut states below.
- [x] `z1_living_shortcut.png` — reconstructed shortcut state paired with Living Room text below.
- [x] `z1_machine_room.png` — reconstructed prompt paired with Machine Room description below.
- [x] `z1_maintenance.png` — saved room-sheet prompt excerpt copied below and paired with Maintenance Room text.
- [x] `z1_mine_dead_end.png` — reconstructed prompt paired with Dead End text; coal remains a separate hand-drawn sprite.
- [x] `z1_mine_entrance.png` — reconstructed prompt paired with Mine Entrance description below.
- [x] `z1_mirror_broken.png` — saved state-edit prompt paired with the smashed Mirror Room text below.
- [x] `z1_mirror_north.png` — saved route-sheet prompt excerpt paired with the matching Mirror Room descriptions below.
- [x] `z1_mirror_south.png` — saved route-sheet prompt excerpt paired with the matching Mirror Room descriptions below; retained art, runtime uses north asset for both rooms.
- [x] `z1_narrow_passage.png` — reconstructed prompt paired with Narrow Passage description below.
- [x] `z1_north_south_passage.png` — reconstructed prompt paired with North-South Passage description below.
- [x] `z1_rear_open.png` — saved window-state prompt copied below and paired with Behind House text.
- [x] `z1_reservoir_drained.png` — saved reservoir-state prompt paired with the drained Reservoir and Reservoir North descriptions below.
- [x] `z1_reservoir_north.png` — saved base and edit prompts paired with the full-lake descriptions below.
- [x] `z1_reservoir_south_dry.png` — saved drained-state edit prompt paired with Reservoir South state text below.
- [x] `z1_river_bend.png` — saved river-sheet prompt paired with Frigid River room 174 text below.
- [x] `z1_river_rapids.png` — saved rapids-sheet prompt paired with Frigid River room 53 text below.
- [x] `z1_rainbow_top.png` — reconstructed from production art and paired with On the Rainbow text below.
- [x] `z1_rocky_ledge.png` — reconstructed prompt paired with Rocky Ledge description below.
- [x] `z1_round_room.png` — reconstructed prompt paired with Round Room description below.
- [x] `z1_squeaky_room.png` — reconstructed prompt paired with Squeaky Room description below.
- [x] `z1_strange_passage.png` — saved route-sheet prompt paired with Strange Passage description below.
- [x] `z1_temple.png` — reconstructed prompt paired with Temple description below.
- [x] `z1_torch_room.png` — saved Treasure-sheet panel prompt paired with Torch Room text below.

## Item sprites

- The table maps every Zork I `RoomItem` entry to its `items/frames.json` frame, a story line or state, and the saved, shared, reconstructed, or code-drawn prompt source.
- Full Zork I sheet prompts are copied under [Zork I item prompt sheets](#zork-i-item-prompt-sheets); reused trilogy prompts are consolidated in [Shared prompts and assets](shared.md).
- Coal, lunch, and broken timber are hand-drawn pixels, so no ImageGen prompt applies to those art entries.

### Zork I item sprite prompt crosswalk

For an item with no separate first-look sentence in the story, the story column records its in-game item name or state and does not invent descriptive prose. “Code-drawn” means the pixels are authored in `src/room_visuals.c`.

| Story object / object ID | Art frame | In-game text or story state | ImageGen prompt source or status |
| --- | --- | --- | --- |
| Jade figurine (#10) | `new_props.png` → JadeIdol | “There is an exquisite jade figurine here.” | Reconstructed atlas prompt below |
| Ivory torch (#12) | `torch.png` | Torch Room pedestal holds a flaming ivory torch. | Shared: [Fixtures and long items](shared.md#fixtures-and-long-items), item 5 |
| Lunch (#14) | code sprite | When exposed: “A hot pepper sandwich is here.” | Code-drawn; no ImageGen prompt |
| Matchbook (#17) | `matchbook.png` | “There is a matchbook whose cover says ‘Visit Beautiful FCD#3’ here.” | Shared: [Lantern and tools](shared.md#lantern-and-tools), item 5 |
| Poseidon's trident (#23) | `trident.png` | “On the shore lies Poseidon's own crystal trident.” | Shared: [Treasures](shared.md#treasures), item 4 |
| Map (#24) | `new_props.png` → Map | Map is kept in the trophy case until the story exposes it. | Reconstructed atlas prompt below |
| Candles (#26; off/on) | `candles.png` | “On the two ends of the altar are burning candles.” | Zork I: [ritual sheet](#zork-i-item-prompt-sheets), cells 2–3 |
| Troll's axe (#36) | `axe.png` | The Troll Room calls the troll “brandishing a bloody axe.” | Shared: [Lantern and tools](shared.md#lantern-and-tools), item 4 |
| Owner's manual / white-book pose (#41) | `book_white.png`; wall pose `leaflet.png` | Studio: “Loosely attached to a wall is a small piece of paper.” | Shared: [White book](shared.md#white-book); leaflet: [Tabletop items](shared.md#tabletop-items), item 3 |
| Rope (#58) | `rope.png` | Coiled in the Dome Room; the game uses a hanging pose after it is tied to the railing. | Zork I: [upstairs sheet](#zork-i-item-prompt-sheets), cells 2 and hanging-rope edit |
| Coal (#60) | code sprite | “There is a small pile of coal here.” | Code-drawn; no ImageGen prompt |
| Punctured boat (#68) | `boat.png` → Punctured | State of the player's rubber boat after it is punctured. | Zork I: [marine sheet](#zork-i-item-prompt-sheets), cell 3 |
| Leaflet (#76) | `leaflet.png` | Story places a small leaflet on the ground after it is exposed from the mailbox. | Shared: [Tabletop items](shared.md#tabletop-items), item 3 |
| Clockwork canary (#80) | `new_props.png` → Canary | “There is a golden clockwork canary nestled in the egg. It has ruby eyes and a silver beak.” | Reconstructed atlas prompt below |
| Brass bell (#83) | `bell.png` | The Temple has a brass bell. | Shared: [Curios](shared.md#curios), item 4 |
| Brass lantern (#91) | `lantern.png` → Off/On | “A battery-powered brass lantern is on the trophy case.” | Shared: [Lantern and tools](shared.md#lantern-and-tools), items 1–2 |
| Painting (#92) | `new_props.png` → Painting | Gallery: “on the far wall is a painting of unparalleled beauty.” | Reconstructed atlas prompt below |
| Rusty key (#96) | `rusty_key.png` | The story identifies it as the rusty key used with the locked grate. | Reconstructed prompt below |
| Leather bag of coins (#97) | `coins.png` | “An old leather bag, bulging with coins, is here.” | Zork I: [upstairs sheet](#zork-i-item-prompt-sheets), cell 5 |
| Brown sack (#99) | `sack.png` | Kitchen: “On the table is an elongated brown sack, smelling of hot peppers.” | Shared: [Household items and the embedded sword](shared.md#household-items-and-the-embedded-sword), item 4 |
| Jeweled egg (#105) | `egg.png` | Up a Tree: “The egg is covered with fine gold inlay, and ornamented in lapis lazuli and mother-of-pearl.” | Shared: [Curios](shared.md#curios), item 1 |
| Basket (#108) | `basket.png` | “At the end of the chain is a basket.” | Zork I: [shaft sheet](#zork-i-item-prompt-sheets), cell 1 |
| Hand-held air pump (#109) | `pump.png` | “There is a hand-held air pump here.” | Zork I: [controls sheet](#zork-i-item-prompt-sheets), cell 1 |
| Screwdriver (#114) | `screwdriver.png` | “There is a screwdriver here.” | Zork I: [controls sheet](#zork-i-item-prompt-sheets), cell 3 |
| Broken egg (#115) | `egg_broken.png` | The opened egg's broken-shell state; the clockwork canary is a separate item. | Zork I: [broken-egg sheet](#zork-i-item-prompt-sheets), cell 2 |
| Emerald (#119) | `new_props.png` → Emerald | Story object label: emerald. | Reconstructed atlas prompt below |
| Scarab (#126) | `new_props.png` → Scarab | Story object label: scarab. | Reconstructed atlas prompt below |
| Shovel (#132) | `shovel.png` | Sandy Beach: “There is a shovel here.” | Zork I: [marine sheet](#zork-i-item-prompt-sheets), cell 5 |
| Brass bauble (#133) | `new_props.png` → Bauble | Story object label: brass bauble. | Reconstructed atlas prompt below |
| Bird's nest (#135) | `nest.png` | Up a Tree: “Beside you on the branch is a small bird's nest.” | Zork I: [upstairs sheet](#zork-i-item-prompt-sheets), cell 1 |
| Viscous material (#136) | `new_props.png` → Viscous | Story object label: viscous material. | Reconstructed atlas prompt below |
| Bottle (#138; empty/full) | `bottle.png` | Kitchen: “A bottle is sitting on the table.” Its contents line is “A quantity of water.” | Shared: [Household items and the embedded sword](shared.md#household-items-and-the-embedded-sword), cells 2–3 |
| Crystal skull (#140) | `skull.png` | “In the corner is a beautifully carved crystal skull. It appears to be grinning at you rather nastily.” | Shared: [Curios](shared.md#curios), item 2 |
| Vitreous slag (#142) | `new_props.png` → Slag | Story object label: vitreous slag. | Reconstructed atlas prompt below |
| Pile of mangled bodies (#144) | `pile_bodies.png` | Entrance to Hades: “a pile of mangled bodies in one corner.” | Reconstructed prompt below |
| Brass lantern (#146) | `lantern.png` → Off/On | Same brass-lantern story object in its second room placement. | Shared: [Lantern and tools](shared.md#lantern-and-tools), items 1–2 |
| Broken canary (#149) | `new_props.png` → BrokenCanary | Broken clockwork-canary state. | Reconstructed atlas prompt below |
| Pot of gold (#154) | `pot_of_gold.png` | Pot of gold at the rainbow's end. | Shared: [Treasures](shared.md#treasures), item 5 |
| Leaves (#157) | `leaves.png` | Clearing: “On the ground is a pile of leaves.” | Zork I: [shaft sheet](#zork-i-item-prompt-sheets), cell 4 |
| Useless lantern (#163) | `broken_lantern.png` | Maze: “The deceased adventurer's useless lantern is here.” | Shared: [Broken lantern](shared.md#broken-lantern) |
| Nasty knife (#165) | `knife_nasty.png` | Attic: “On a table is a nasty-looking knife.” | [Nasty knife prompt](#nasty-knife-knife_nastypng) |
| Red-hot bell (#168) | `bell_hot.png` | Heated state of the brass bell. | Zork I: [ritual sheet](#zork-i-item-prompt-sheets), cell 4 |
| Gold coffin (#179; closed/open) | `coffin.png` | Egyptian Room: “The solid-gold coffin used for the burial of Ramses II is here.” | Zork I: [coffin states](#coffin-states), copied below |
| Boat label (#180) | `boat_label.png` | Small tan instruction label associated with the rubber boat. | Zork I: [boat-label sheet](#zork-i-item-prompt-sheets), cell 4 |
| Broken timber (#181) | code sprite | Broken timber item state. | Code-drawn; no ImageGen prompt |
| Red buoy (#185) | `buoy.png` | “There is a red buoy here (probably a warning).” | Zork I: [marine sheet](#zork-i-item-prompt-sheets), cell 4 |
| Water (#186) | `new_props.png` → Water | Bottle contents: “A quantity of water.” | Shared: [Water sprite prompt](shared.md#water-sprite); the atlas reconstruction is also retained below |
| Diamond (#192) | `new_props.png` → Diamond | Story object label: diamond. | Reconstructed atlas prompt below |
| Platinum bar (#201) | `new_props.png` → PlatinumBar | Story object label: platinum bar. | Reconstructed atlas prompt below |
| Toothpaste-style tube (#195) | `tube.png` | “There is an object which looks like a tube of toothpaste here.” | Zork I: [controls sheet](#zork-i-item-prompt-sheets), cell 4 |
| Black prayer book (#196) | `ritual_book.png` → Closed/Open | Altar: “On the altar is a large black book, open to page 569.” | Zork I: [ritual-book sheet](#zork-i-item-prompt-sheets), cell 1 |
| Egyptian sceptre (#204) | `sceptre.png` | One of the Egyptian tomb's carried objects; the open coffin supplies its story context. | Shared: [Royal sceptre](shared.md#royal-sceptre) |
| Skeleton (#206) | `skeleton.png` | Maze: “A skeleton, probably the remains of a luckless adventurer, lies here.” | Zork I: [upstairs sheet](#zork-i-item-prompt-sheets), cell 4 |
| Inflated boat (#208) | `boat.png` → Inflated | Inflated state of the rubber boat. | Zork I: [marine sheet](#zork-i-item-prompt-sheets), cell 2 |
| Dam bolt (#210) | `bolt.png` | Dam: “There is a control panel here, on which a large metal bolt is mounted.” | Shared: [Fixtures and long items](shared.md#fixtures-and-long-items), item 1 |
| Sapphire bracelet (#214) | `bracelet.png` | Gas Room: “There is a sapphire-encrusted bracelet here.” | [Bracelet prompt](#sapphire-encrusted-bracelet) |
| Dam guidebook (#215) | `brochure.png` | Dam Lobby: “Some guidebooks entitled ‘Flood Control Dam #3’ are on the reception desk.” | Zork I: [controls sheet](#zork-i-item-prompt-sheets), cell 5 |
| Garlic (#217) | `new_props.png` → Garlic | Brown sack contents include “A clove of garlic.” | Reconstructed atlas prompt below |
| Folded boat (#219) | `boat.png` → Folded | Dam Base: “There is a folded pile of plastic here which has a small valve attached.” | Zork I: [marine sheet](#zork-i-item-prompt-sheets), cell 1 |
| Elvish sword (#227) | `sword.png` | “Above the trophy case hangs an elvish sword of great antiquity.” | Shared: [Lantern and tools](shared.md#lantern-and-tools), item 3 |
| Jewel trunk (#229) | `trunk.png` | Reservoir: “Lying half buried in the mud is an old trunk, bulging with jewels.” | Zork I: [shaft sheet](#zork-i-item-prompt-sheets), cell 5 |
| Mailbox (#230; closed/open) | `mailbox.png` | West of House: “There is a small mailbox here.” | Shared: [Mailbox](shared.md#mailbox), items 1–2 |
| Rusty knife (#232) | `knife.png` | Maze: “Beside the skeleton is a rusty knife.” | Reconstructed prompt below |
| Wrench (#236) | `wrench.png` | “There is a wrench here.” | Zork I: [controls sheet](#zork-i-item-prompt-sheets), cell 2 |
| Tool chests (#237) | `tool_chests.png` | “There is a group of tool chests here.” | Zork I: [tool-chest sheet](#zork-i-item-prompt-sheets), cell 5 |
| Silver chalice (#242) | `chalice.png` | Treasure Room: “There is a silver chalice, intricately engraved, here.” | Shared: [Treasures](shared.md#treasures), item 3 |
| Stiletto (#246) | `new_props.png` → Stiletto | Story object label: stiletto. | Reconstructed atlas prompt below |

## Encounter sprites

[Shared encounter prompts](shared.md#shared-encounter-prompts) and the [Zork I character directions](#zork-i-encounter-prompts) are cataloged here.

Historical visual references include the [Zork I encounter board](../../docs/art-history/encounter-options/imagegen-zork-i.png) and [lineup study](../../docs/art-history/encounter-options/imagegen-lineup-i.png). They provide design context; the prompt text is cataloged in this file and `shared.md`.


## Consolidated prompt text

### Background prompts from the scene-art guide

## West of House · `west.png`

- In-game description:
  > You are standing in an open field west of a white house, with a boarded front door. A secret path leads southwest into the forest. There is a small mailbox here.

> Use case: illustration-story. Asset: one production background for a handheld fantasy adventure, landscape 3:2, designed to become 240x110. A solitary little weathered white clapboard house in a clearing in the woods, from west of the house. Straight-on slightly angled first-person viewpoint, house centered slightly to the right. An old rust-red gable roof, deep shaded porch with an obviously boarded front door and low stone steps, tall firs and golden meadow grasses. A worn dirt footpath curves to the front door. On the left-middle ground leave an unobstructed patch of grass for a small mailbox sprite to be drawn over the artwork later; do not draw a mailbox. Muted olive, warm straw and copper with near-black pine outlines and ivory siding. Old-school 16-bit pixel art with carefully clustered pixels and chunky silhouettes, textured like a 1990s adventure game scene. Twilight with a strip of pale blue sky above the pines, quiet and subtly ominous. Keep the house and path away from the top and bottom edges for wide cropping. Illustration fills frame, no UI, text, borders, humans or logos.

## North of House · `north.png`

- In-game description:
  > You are facing the north side of a white house. There is no door here, and all the windows are boarded up. To the north a narrow path winds through the trees.

> Use case: illustration-story. A 3:2 landscape background for a 1990s 16-bit handheld adventure, composed for a wide center crop down to 240x110. Side view of a small old white clapboard cottage on its north side at dusk. Cream siding with a boarded side window on the right, edge of a rusty red shingle roof, dark narrow trail hugging the north wall on the left leading away under a canopy of tall pines. Near-black pine outlines, olive shadows, touches of twilight blue, warm dry copper grasses. Chunky clustered old-school pixel art, legible large shapes, no smooth rendering. No characters, interface, text, borders or logos.

## South of House · `south.png`

- In-game description:
  > You are facing the south side of a white house. There is no door here, and all the windows are boarded.

> Use case: illustration-story. A landscape 3:2 background for an atmospheric 1990s fantasy handheld adventure, crop-safe at 240x110. From the south side of a little white clapboard house in a forest, viewed in first person; long warm ivory paneled wall at left with a pair of small firmly boarded windows and rusty red gable roof. A path around the wall disappears to the right in tall dry gold grass. Nearby shadowed pines lean in behind the cottage. Dusk in distressed old-school 16-bit pixel art with visibly clustered, unsmoothed pixels. Olive greens, cream, red-brown, shaded walnut. No characters, borders, text, logos or interface.

## Behind House · `rear.png`

- In-game description:
  > You are behind the white house. A path leads into the forest to the east. In one corner of the house there is a small window which is slightly ajar.
- Story state: entering through the window opens its lower sash farther; the Kitchen description then says the small window is open.

> Use case: illustration-story. One seamless raster background asset for a 240px-wide 1990s handheld adventure. Landscape composition 3:2 with a focal center band to survive cropping. Step around the back of a tiny weathered white clapboard house in a dark pine forest at twilight. Point of view close to the rear wall, worn cream horizontal wood siding on the left and center, intact four-pane window near center with its lower sash almost fully lowered in vertical tracks, and a dark path through pine trees on the right. Old rust-red roof edge visible at the top, ground has dark moss and dried copper grass. Clustered authentic-looking 16-bit pixel art, subdued earthy copper and olive against ivory highlights, deep spruce green shadows. An atmospheric game background with readable large silhouettes. No characters, no text, no border, no UI, no logos.

## Kitchen · `kitchen.png`

- Room: Kitchen.
- In-game description:
  > You are in the kitchen of the white house. A table seems to have been used recently for the preparation of food. A passage leads to the west and a dark staircase can be seen leading upward. A dark chimney leads down and to the east is a small window which is open.

> Use case: illustration-story. Production background for a fantasy 16-bit handheld adventure, landscape 3:2 designed to crop to 240x110, no writing or UI. A cramped rustic kitchen inside a long-abandoned white clapboard house. An uneven plank table left of center, iron cooking hearth set into rough stone at the left edge, and a small intact four-pane window on the right. The upper two panes remain in the frame; the lower sash slides vertically upward to leave the lower half open to the cool dusk forest. Empty shelves, wood floor, worn olive and muted sepia ochre, walnut shadows. At the extreme right edge, immediately to the right of the window, exactly two short wooden stair treads rise rightward and continue offscreen; show no doorway or stairwell. The closed-window companion uses the same stair detail. Table top visible in the middle of the frame for items to be added by the game later. No food, characters or movable foreground accessories. Chunky, tightly clustered 16-bit pixel art with no smooth painterly gradients and no fine noisy detail. Frame the main features in center band for wide crop. A quiet and slightly eerie atmosphere.

## Living Room · `living.png` and `living_moved.png`

- Room: Living Room.
- In-game description:
  > You are in the living room. There is a doorway to the east, a wooden door with strange gothic lettering to the west, which appears to be nailed shut, a trophy case, and a large oriental rug in the center of the room.
  > Above the trophy case hangs an elvish sword of great antiquity.
  > A battery-powered brass lantern is on the trophy case.
- After moving the rug, the game says: “With a great effort, the rug is moved to one side of the room, revealing the dusty cover of a closed trap door.” This is the `living_moved.png` state.

> Use case: illustration-story. One authentic 16-bit pixel-art background for an atmospheric handheld adventure, 3:2 landscape composed for a wide 240x110 crop. View into the aging living room of a tiny abandoned cottage. In the middle foreground a richly woven faded rust red rectangular rug lies on rough parallel wooden floorboards, easily visible. A shut door with heavy nails on the left wall, an empty glass trophy cabinet against the back wall toward the right; leave room just to its left for a lantern game sprite to be overlaid. A simple kitchen doorway on the right edge. Twilight light with somber wood, pine-shadow greens and a few gold highlights. Chunky pixel clusters and expressive large silhouettes, no smooth gradients. No characters, logos, writing, HUD or borders.

> Edit the living room background for the same game's alternate room state. Preserve the exact scene, camera, all furniture, walls, window, room geometry, image dimensions, composition, and 16-bit clustered pixel art. Only change the foreground red floor rug. Roll or bunch that same rug off to the left beside the armchair. Under the place the rug covered expose a rectangular closed wooden trap door with dark edges and a small black iron handle, flush in the floorboards and fully within the center foreground, around 75% of the way down the image. Patch around it with matching brown floorboards. No text or effects.

## Cellar · `cellar.png`

- Room: Cellar.
- In-game description:
  > You are in a dark and damp cellar with a narrow passageway leading north, and a crawlway to the south. On the west is the bottom of a steep metal ramp which is unclimbable.

> Use case: illustration-story. One authentic 16-bit pixel-art adventure background for a handheld videogame, 3:2 landscape composed for center crop to 240x110. The floor of a subterranean stone cellar beneath an old wooden house. A narrow wooden staircase disappears into the ceiling on the right, while a broad black tunnel mouth on the left leads down into rough dungeon masonry. A rough westward ramp in deep shadow, damp irregular stone floor. Candle-warm dim ochre lighting falls across the center-left stone, deepest spruce-charcoal and burgundy elsewhere, as if the viewer carries an oil lamp. Readable shapes and purposeful, chunky pixel clusters. No figures, interface, captions, logos or borders.

> Edit this exact 16-bit pixel-art cellar background. Remove the single upright lit candle on the low stone-wall shelf, replacing the small candle and flame with continuous surrounding wall and shelf pixels. Retain the existing dim amber bounce lighting as if from a lantern carried by the player just outside the frame. Keep the same scene, palette, framing, image dimensions, stairs at right, dark archway at left, foreground objects, proportions and authentic clustered pixel rendering. Add no other candle, lamp, torch, person, lettering or UI.

## The Troll Room · `troll_room.png`

- Room: The Troll Room.
- In-game description:
  > This is a small room with passages to the east and south and a forbidding hole leading west. Bloodstains and deep scratches (perhaps made by an axe) mar the walls.
  > A nasty-looking troll, brandishing a bloody axe, blocks all passages out of the room.

> Use case: illustration-story. Pixel-art location background for a first-person Game Boy Advance adventure. A compact damp dungeon chamber, rough-hewn gray-green stone walls with a few old gouges, worked entrance arch on the far right and a forbidding low black passage on the left. Amber bounce light from an off-screen lantern over slate-gray and olive rocks, hints of rust-brown masonry and damp stone. Strong readable shapes in an ultrawide center crop, 240 by 76 pixels in game. Clustered, pixelated 16-bit handheld fantasy graphics, no luminous lamp, no people, creature, axe, blood, props, lettering, UI or borders. A quiet ominous room that can be entered before and after the encounter.

## Canyon View · `canyon.png`

- Room: Canyon View.
- In-game description:
  > You are at the top of the Great Canyon on its west wall. From here there is a marvelous view of the canyon and parts of the Frigid River upstream. Across the canyon, the walls of the White Cliffs join the mighty ramparts of the Flathead Mountains to the east. Following the Canyon upstream to the north, Aragain Falls may be seen, complete with rainbow. The mighty Frigid River flows out from a great dark cavern. To the west and south can be seen an immense forest, stretching for miles around. A path leads northwest. It is possible to climb down into the canyon from here.

> Use case: illustration-story. An atmospheric first-person 16-bit clustered pixel-art background for an authentic Game Boy Advance fantasy adventure. Landscape wide composition with the key props confined to the middle horizontal band so it reads at a 240 by 76 pixel viewport after cropping. Deliberate chunky, hand-clustered pixels, subdued early-1990s fantasy palette, readable shapes in deep shadow, no UI, text, letters, borders, numbers, watermarks, people, characters, or collectible props. View from the western rim of a deep wilderness canyon. In the middle distance a broad turbulent waterfall descends at upper left from pale sheer cliffs into a narrow cold-blue river far below. Very faint natural rainbow in the mist. Pine forest in the foreground and moss and ochre in the craggy cliff. Far banks cold slate gray and mountain silhouettes. Late evening light. Dramatic cinematic scale, minimal foreground clutter.

## Dam · `dam.png`

- Room: Dam.
- In-game description:
  > You are standing on the top of the Flood Control Dam #3, which was quite a tourist attraction in times far distant. There are paths to the north, south, and west, and a scramble down.
  > The sluice gates on the dam are closed. Behind the dam, there can be seen a wide reservoir. Water is pouring over the top of the now abandoned dam.
  > There is a control panel here, on which a large metal bolt is mounted. Directly above the bolt is a small green plastic bubble.
- The gate, water-level, and bubble states change later in play; those edits are paired with their state text in the Zork I state-art section below.

> Use case: illustration-story. An atmospheric first-person 16-bit clustered pixel-art background for an authentic Game Boy Advance fantasy adventure. Landscape wide composition with the key props confined to the middle horizontal band so it reads at a 240 by 76 pixel viewport after cropping. Deliberate chunky, hand-clustered pixels, subdued early-1990s fantasy palette, readable shapes in deep shadow, no UI, text, letters, borders, numbers, watermarks, people, characters, or collectible props. The viewpoint stands on the immense moss-stained stone walkway atop an abandoned underground flood-control dam. Heavy stone parapet, a wide blue-gray reservoir beyond it between ragged cavern walls, a descending zigzag stone stair at right, heavy masonry spillway and mist rather than prominent falling water. In the foreground center, below the horizon, an old tarnished brass control plate set in a squat stone console, leaving large blank metal face to draw a bolt and indicator over it in game. Desaturated jade, timber bronze, near-black spruce.

## Egyptian Room · `egyptian.png`

- Room: Egyptian Room.
- In-game description:
  > This is a room which looks like an Egyptian tomb. There is an ascending staircase to the west.
  > The solid-gold coffin used for the burial of Ramses II is here.

> Use case: illustration-story. An atmospheric first-person 16-bit clustered pixel-art background for an authentic Game Boy Advance fantasy adventure. Landscape wide composition with the key props confined to the middle horizontal band so it reads at a 240 by 76 pixel viewport after cropping. Deliberate chunky, hand-clustered pixels, subdued early-1990s fantasy palette, readable shapes in deep shadow, no UI, text, letters, borders, numbers, watermarks, people, characters, or collectible props. A long-abandoned small Egyptian-style tomb hidden underground, with carved dusty sandstone walls, carved lotus column at right and ascending earthen stone stairs into darkness at left. Central low empty stone plinth in the foreground, with clear floor around it, there is no coffin or casket in the background so the game can show it as an item. Dim amber lantern light with slate-charcoal and faded red ochre accents. Decorative geometric wall bands with no lettering or glyphs.

## Atlantis Room · `atlantis.png`

- Room: Atlantis Room.
- In-game description:
  > This is an ancient room, long under water. There is an exit to the south and a staircase leading up.
  > On the shore lies Poseidon's own crystal trident.
- The trident is a separate portable sprite.

> **Saved ImageGen prompt:** First-person environment backdrop for a handheld Game Boy Advance fantasy adventure in authentic clustered 16-bit pixel art. Compose as a landscape with the key features in the middle horizontal band for a centered 240 by 76 pixel in-game crop. Readable large silhouettes, purposeful chunky pixels, subdued colors, no letters, game interface, framing, watermark, or characters. A reclaimed ancient stone chamber below a drained reservoir, recently exposed after centuries underwater. From a shallow damp shore look over reflective pools and eroded blocks, a sturdy moss-covered stair rising out of view at right, black opening in rough masonry toward the left. Pale oxidized green and cold blue on ancient carved limestone, amber light from an offscreen lantern, a broad wet rock shelf in the foreground. No statues, trident, weapons or movable loot.

## Treasure Room · `treasure_room.png`

- Room: Treasure Room.
- In-game description:
  > This is a large room, whose east wall is solid granite. A number of discarded bags, which crumble at your touch, are scattered about on the floor. There is an exit down a staircase.

> **Saved ImageGen prompt:** First-person environment backdrop for a handheld Game Boy Advance fantasy adventure in authentic clustered 16-bit pixel art. Compose as a landscape with the key features in the middle horizontal band for a centered 240 by 76 pixel in-game crop. Readable large silhouettes, purposeful chunky pixels, subdued colors, no letters, game interface, framing, watermark, or characters. A spacious thieves' hideout deep beneath an ancient kingdom, with a solid dark gray granite wall across the middle distance on the right, a few ruined burlap bags crumbled on a low stone recess or floor, and stone steps down into darkness on the left. Uncluttered foreground with an empty low stone ledge in the middle, suitable for a small separate prop drawn by the game. Cool soot-gray stone, rusty brown bagcloth and muted amber lamplight from out of frame. No treasure, chalice, weapons or movable loot depicted in this backdrop.

## Cyclops Room · `cyclops_room.png`

- Room: Cyclops Room.
- In-game description:
  > This room has an exit on the northwest, and a staircase leading up.
  > A cyclops, who looks prepared to eat horses (much less mere adventurers), blocks the staircase. From his state of health, and the bloodstains on the walls, you gather that he is not very friendly, though he likes people.

> Use case: illustration-story. First-person location backdrop for a handheld Game Boy Advance fantasy adventure, authentic clustered 16-bit pixel art. Compose for a 240 by 76 pixel center crop with all major features in the middle horizontal band. Chunky hand-clustered pixels, strong readability, somber old-school palette, no game UI, lettering, borders, watermark, or portable treasures. An uncomfortable underground stone room with a worn staircase climbing out of sight at the upper right and a cramped rocky passage out on the left, visible in offscreen lantern light. Large dark damp granite stones, pine-green shadows, restrained amber and old muted rust stains in the rough masonry. Leave a clear patch of uneven flagstone in front of the staircase where the game can render a character separately. No blood, characters, barrels, or props.

## Aragain Falls · `aragain_falls.png`

- Room: Aragain Falls.
- In-game description:
  > You are at the top of Aragain Falls, an enormous waterfall with a drop of about 450 feet. The only path here is on the north end.
- When the rainbow is made solid, the game adds: “A solid rainbow spans the falls.”

> Use case: illustration-story. First-person location backdrop for a handheld Game Boy Advance fantasy adventure, authentic clustered 16-bit pixel art. Compose for a 240 by 76 pixel center crop with all major features in the middle horizontal band. Chunky hand-clustered pixels, strong readability, somber old-school palette, no game UI, lettering, borders, watermark, or portable treasures. A view from a damp rocky overlook near the top of a roaring waterfall in a remote fantasy forest. A white vertical torrent breaks into vivid silver mist at left, a pale natural rainbow arches across the gorge between dark silver cliffs in the middle distance. Lush dark forest and rain-dark granite, faint warm emerald light. Include a clear visible path along a wet rock ledge at right. No figures, treasure, bridge, lettering or symbols.

## End of Rainbow · `end_of_rainbow.png`

- Room: End of Rainbow.
- In-game description:
  > You are on a small, rocky beach on the continuation of the Frigid River past the Falls. The beach is narrow due to the presence of the White Cliffs. The river canyon opens here and sunlight shines in from above. A rainbow crosses over the falls to the east and a narrow path continues to the southwest.
- After the rainbow becomes solid, the description adds: “A shimmering pot of gold appears at the end of the rainbow.” The pot is a separate story object, not part of this background prompt.

> Use case: illustration-story. Input image is a style and geography reference for the opposite end of the same rainbow. Draw a NEW first-person location backdrop of the End of Rainbow for a Game Boy Advance game. The camera is now downstream from these falls at water level, on a small narrow rocky beach in the sunlight at the opening of the river canyon. The huge chalk-white cliffs border the left bank with a narrow path visible at the left edge; the shimmering blue-green river flows at right, and the white waterfall is far away at the right edge upstream. A pale but clearly recognizable natural rainbow spans the water from the falls toward the beach and ends in rocky mist near the middle. Keep that middle landing clear of scenery so the game can draw a small optional treasure there. A wide composition with significant details in the middle horizontal band, intended to read at a 240x76 center crop. Match the reference's rich chunky clustered 16-bit pixel art, rain-washed forest greens, chalk silver, cold turquoise water, subdued warm sunlight. No people, treasure, UI, labels, text, borders, or watermarks.

## Stone Barrow ending · `z1_barrow_inside.png`

- Ending description on entering the completed Barrow:
  > Around you it is dark, but ahead is an enormous cavern, brightly lit. Through its center runs a wide stream. Spanning the stream is a small wooden footbridge, and beyond a path leads into a dark tunnel.
- The full ending narration and trilogy text display over this view.

Zork I's ending view from the dark barrow into the cavern. The stream flows left to right; a narrow wooden footbridge crosses it front to back, from the viewer's bank to the far bank. Both deck ends meet solid landings, and the far-bank path continues to the distant tunnel. Water passes beneath the supported span. Do not rotate the bridge to run with the stream or leave it as a floating dock. The ending text and UI are layered separately.

### Zork I follow-up generation and edit prompts

The production PNGs use the built-in ImageGen tool. Room plates are cropped and scaled to 240 × 102, and the GBA shows rows 10 through 85. The item atlas uses native-sized transparent silhouettes with floor, tabletop, and container placements tied to the story.

## Room sheet prompt

You are making production background plates for first-person Zork I on a 240×160 GBA. Large readable deliberately clustered 16-bit pixels, restrained highlights, grounded perspective, and worn materials. Camera at player eye height looking slightly down. Leave the ground support clear and within the middle and lower parts of each view. Match supplied reference art in palette and rendering. Return exactly one 2x2 image composed of four separate edge-to-edge rectangular game backgrounds, locked to equal-size quadrants with exact center seams, no margin or gutters. Each quadrant is a wide 2.35:1 panorama of an entirely different view. No captions, text, figures, icons, borders, interface, or stickers. Important geometry and floor contact should read when each separate quadrant is downsampled to 240x102 (only rows 10 through 85 will be visible).

### dam rooms

Style reference set `dam.png`, `technology_museum.png`

1. TOP LEFT, a clearly indoor abandoned dam visitor lobby. Cut gray-green masonry and worn floor, a simple wooden reception desk across the center-left with empty flat tabletop around 60% height, blue-gray filtered light from open exit south, doors to north and east, no books or loose props.
2. TOP RIGHT, the dam maintenance room. Squat damp green-gray masonry chamber, copper water pipe on east/right wall, two doorways left/back and shallow water channels in the flagstones up front. A central box with FOUR separate blank matching round metal button sockets in one horizontal line at x=30, 42, 54, 66 percent, y around 44 percent. Room for colored controls added separately. Space on floor under sockets for tools. No water over floor yet.
3. BOTTOM LEFT, reservoir north facing south in a vast cavern, muddy slate ledge with a detritus waterline, tall chalky slate-white cliff at right. Full steel-blue water covers the middle and foreground so a narrow near ledge remains. In the far south left, recognizable straight masonry dam wall.
4. BOTTOM RIGHT, exactly the SAME reservoir immediately after draining, same camera, left masonry dam and white chalk cliff to the right, same ledges. Replace high water with broad muddy exposed basin, old waterline, moist gray shingle and only a narrow silver stream far away. Flat accessible basin in center foreground for treasure added separately.

### river

Style reference set `dam.png`, `aragain_falls.png`, `cliff_base.png`

1. TOP LEFT, the base of the huge masonry dam as seen from a low west landing looking downstream to the southeast. Huge regular mossy dam abutment left behind our shoulder, towering pale gray-white limestone cliffs on EAST (screen left while looking south from this position use them visibly across the opposite right bank), dark blue-gray flowing water, low accessible stone landing at lower left and center. No boat.
2. TOP RIGHT, first clear reach ON the Frigid River looking DOWNSTREAM SOUTH. Dam is behind the viewer. Tall pale chalky limestone east bank on left if looking south, a continuous massive chalk bluff on screen left, dark gray rock shoals on the right west bank leave no landing. Broad calm central slate-blue downstream channel fills foreground so an inflatable boat sprite can sit on the water. Natural cavern lighting.
3. BOTTOM LEFT, farther along the same blue-gray river looking south, visibly faster current bends between the pale east-side cliffs and a low narrow strip of gray shingle on west/right. White water ripples kept to the sides with open central water in foreground for a boat. Distant hazy valley and strong geological continuity with the prior view, dark slate and pale chalk, no boat.
4. BOTTOM RIGHT, next downstream stretch of the same Frigid River. Crouching pale cliffs along left east bank draw away to reveal an accessible warm sandy bay on the LEFT, small slate landing under towering broken gray cliffs on west/right. Increasingly strong current towards a distant misty waterfall downstream center, water foreground for boat, no boat or buoy.

### river ends

Style reference set `aragain_falls.png`, `cliff_base.png`, `water.png`

1. TOP LEFT, Sandy Beach at water level on the EAST shore of Frigid River. First-person view standing on broad level pale sand across lower half of frame, dark damp sand touching the steel blue-gray river on left, water flows past toward distant spray and same pale chalk cliffs. Low partly buried tunnel mouth on upper right. Empty open sand for a beached boat and shovel.
2. TOP RIGHT, west shore below White Cliffs. Tall dominant rugged pale-gray-white chalk cliff rises behind a narrow rocky landing that occupies the foreground right; continuing blue-grey river with haze on left. A few chalk boulders and no objects. Looks connected to the previous paintings and distinct from sandy east shore.
3. BOTTOM LEFT, final very fast rapids ABOVE Aragain Falls from water level, the same pale blue-gray cliff walls part at the edge of a mighty drop, heavy mist ahead, strong flowing froth recedes; open foreground water for boat; no boat. Show where the current is going.
4. BOTTOM RIGHT, reservoir's south bank at the top of the dam. Shallow slightly elevated stone landing foreground, reservoir and atmospheric blue slate cliffs ahead, distinctive low built masonry on the right and quiet water in center. Near foreground stone patch largely dry and visibly walkable.

## Added river path scenes (Nov 19)

All three are independent 240×102 production plates; the game shows source rows 10–85.
Their style references are `z1_river_valley.png`, `z1_river_beach.png`, `aragain_falls.png`,
`z1_sandy_beach.png`, `z1_canyon_bottom.png`, `cavern.png`, and `z1_reservoir_south.png`.

- **Z1 room 40, Shore (`z1_shore.png`):** east-bank path with the river on the right (the art was flipped
  after generation), running north-south and bending west toward Aragain Falls. Preserve a continuous walking
  surface, chalk cliffs, treacherous water, and clear foreground for item overlays.
- **Z1 room 67, Stream View (`z1_stream_view.png`):** a modest damp-rock stream flowing
  west to east, with the path following it and bending toward Reservoir South. Keep a low
  access point to the water for the conditional south route; avoid the broad Frigid River.
- **Z1 room 86, Stream (`z1_stream.png`):** low water-level view in a tighter twisting
  limestone channel, upstream visibly too narrow for navigation, downstream hidden around
  a bend, and a narrow beach connected directly to the water for landing.

These were checked as 240×76 game crops against their connected scenes. Their mGBA overlays,
drop states, and persistence are still unchecked.

### treasure

Style reference set `forest.png`, `kitchen.png`, `cavern.png`

1. TOP LEFT, tree canopy high above the White House forest. Camera on a thick broad horizontal pine branch spanning foreground about 68–82 percent height, needles and faded evening blue around it, ground visibly many feet below through gaps, branch fork slightly left of center where a separate tiny bird nest overlay can rest. No bird, nest, or egg.
2. TOP RIGHT, the attic of the very small wood house. Low angled roof rafters sloping down left and right, rough old tan pine beams, worn boards, dusty wall, faint late dusk from a tiny high vent. A small low empty rectangular wooden table at center-right with the top clearly visible at about 58–67 percent height. floor space near foreground. No clutter or loose items.
3. BOTTOM LEFT, maze dead end containing remains of a long-dead adventurer. Same twisty rough cave style but clearly a low dead-end alcove, warm amber glancing across empty ground in foreground, bone-colored crumbling limestone at edges. Blank patch near center for a separate skeleton and several props. No bones or collectible things baked in.
4. BOTTOM RIGHT, the underground Torch Room overlooking the Dome Room. Warm brown rock and old worked stone, a single low wide hewn stone pedestal near center with visible small empty top at 58–62 percent height, quiet tomb atmosphere, distinct passages at rear and left. The left doorway visibly contains a short stone staircase descending away into darkness; keep its treads within the doorway and connected to the floor. No torch or flame.

- Output: `z1_torch_room.png`, Zork I room 18, Torch Room.
- In-game description:
  > This is a large room with a prominent doorway leading to a down staircase. Above you is a large dome. Up around the edge of the dome (20 feet up) is a wooden railing. In the center of the room sits a white marble pedestal.
  > A piece of rope descends from the railing above, ending some five feet above your head.
  > Sitting on the pedestal is a flaming torch, made of ivory.

### routes

Style reference set `cavern.png`, `engravings.png`, `hall.png`

1. TOP LEFT, a square subterranean Mirror Room. Huge single aged dark glass West Empire mirror fills one far wall, rough rectangular carved stone frame, glass has muted teal slate reflections with broad clean unbroken surface, other walls and side exits visible, floor uncluttered. Camera aimed at the North wall with side passages visible either side.
2. TOP RIGHT, the companion Mirror Room on the other side of the mirror. Huge far-wall mirror in a closely matching frame, slightly warmer brown and blue stones, irregular bands and changed side columns to tell the two ends apart. Camera aimed at the SOUTH wall, exits visible both sides. Low neutral amber lighting, empty floor, no characters.
3. BOTTOM LEFT, Dome Room, atop a rounded underground dome looking out over the drop. The floor abruptly ends into a central near-black abyss; a simple horizontal old wooden railing, two sturdy round posts, across near edge at 55 to 68 percent of height, creates readable foreground ledge with space left of middle to tie a separate rope down the drop. Curved worked-stone dome in shadow across gap, no hanging rope or accessories.
4. BOTTOM RIGHT, top of a deep hand-worked vertical mine shaft. One wide black shaft opening toward center-left in a rough flagstone floor, stone rim with small rusty winch mechanism, chain will be drawn by game from overhead, leave its path clear at center. No drawn chain, rope, people or basket. Cool moss-grey mine masonry and faint bronze reflected light.

### other routes

Style reference set `forest.png`, `cavern.png`, `barrow.png`, `water.png`

1. TOP LEFT, small quiet pine clearing in the same evening forest with a footpath receding south. Level earthy patch across center foreground for a grated opening to be composited after leaves are moved, flat dark soil and a few yellow leaf accents outside that patch. No baked hatch, grating, leaf pile or props.
2. TOP RIGHT, Grating Room underground just below a clearing. Low fractured stone ceiling with an iron-reinforced but dark rectangular aperture at center-top, silhouette shaped to admit a separate metal grate and relatively small, nearby textured dirt ceiling/roots. Warm lamp light on charcoal walls, a chamber below with irregular stone walls and crawlway at far right. No grate baked into art. Preserve clear distinction between overhead aperture and ground. Forest greenery hinted from its edges only.
3. BOTTOM LEFT, sunlight-dappled forest exterior approach to the Stone Barrow, a massive ancient earthen tomb retaining wall with gray boulders and massive open doorway on its east face directly ahead in the right half, dark interior visible. Packed-earth path leads in right across foreground, tall cool firs on both sides, match the original house's forest dusk and live outside atmosphere. No people.
4. BOTTOM RIGHT, finale looking FROM the dark barrow into its enormous brightly lit cavern. Warm amber-gray stone threshold surrounds composition, blue-white light from the broad open cavern, central wide stream visibly running horizontally across foreground and a plain little wooden footbridge across it near center connecting to a trail towards a small dark tunnel deep in background. Strong near-to-far, no readable sign, no people.

### shaft lower

Style reference set `cavern.png`, `hall.png`

1. TOP LEFT, Drafty Room at the FOOT of the same old vertical mine shaft, from ground level looking toward a shaft recess and rough stone tunnel. Ceiling is hidden high only within the vertical chimney, with center overhead stone lip. Leave an open flat round patch of grey-brown stone below the opening in the middle foreground for the lowered wicker basket overlay. Old close rock, hints of amber and cold green, no chains already painted.
2. TOP RIGHT, inside Zork I's Strange Passage, a tight long rough rock tunnel with a low wide opening, there is a massive broken old first floor plank door beyond, splintered panels around a very large broken Cyclops-sized hole through which the tiny cottage interior has warm low daylight, with old cave rock near the camera. No visible people.
3. BOTTOM LEFT, viewed inside the cellar facing up toward a small trapdoor aperture at the top of a short crude wooden staircase. Dark grey-green stone basement with chute in deep shadows, first person plane wide as references. The overhead hatch is visible and closed, not part of any central floor, no props.
4. BOTTOM RIGHT, camp for miscellaneous lost adventurer coin and key art reference only, an empty quiet underground slate wall tunnel, no objects.

## Transparent item sheet prompt

Create one horizontal strip of FIVE separate small transparent sprite cutouts for Zork I on Game Boy Advance. Late 16-bit first-person adventure style, warm gray shadows, muted slate, upper-left warm light, grouped deliberate pixels and precise readable silhouettes at tiny screen scale of about 7 to 48 px across. Camera looks slightly down from the front in three-quarter perspective, every sprite can be staged as a native overlay. Equal-width cells in one left-to-right line with large fully transparent gutters. Authentic transparent alpha. No floor, characters, background, screen UI, panels, lettering, typography or cast shadows outside the objects.

### marine

Style reference set `dam.png`, `aragain_falls.png`

1. Small folded pile of tan-gray rubberized cloth, origami-like creases and tiny bronze valve sticking out of one side, visibly a compact deflated boat, low lying silhouette.
2. The same boat inflated into a low oval two-ended old flexible tan-gray rubberized boat, beige rounded tube and inside wooden slats, diagonal runs left back to right front. Slightly worn muted tan, simple opaque black water-dark interior, no flag or oars, clearly not a rigid modern powerboat.
3. Same boat deflated and collapsed from a puncture, same warm tan worn material and floor angle and a little hole in one sagging edge.
4. One small red fabric-coated navigational buoy, oval flared shape and dark attachment near the top, red with faded pale ring, no lettering, upright half-submerged profile so the lower part of the silhouette is softly level.
5. One plain broad iron-bladed shovel, weathered brown wood grip, laid low horizontally on a solid surface with stone-gray blade at left.

### upstairs

Style reference set `living.png`, `forest.png`, `cavern.png`

1. One small bird's nest only, angled slightly down into a coil of dark warm twig and straw, bowl empty and deep dark amber, chunky readable natural texture.
2. One loosely coiled brown hemp rope with two readable thicker overlapping loops and a loose end, laid horizontally on old wood, unadorned.
3. One short nasty old steel knife, visibly worn triangular blade and dark leathery grip. Angle lies horizontally on a table, blade light slate steel not reflective polished chrome.
4. One complete ancient human skeleton gently slumped at the foot of a cave wall, all connected anatomically, mostly pelvis, dangling legs and ribcage, tarnished pale bone and dark sienna occlusion, seated low and compact, no weapon, props or gore.
5. One small dark brown battered leather drawstring bag of old coins. One highlight on a visible bronze coin just inside its mouth, low soft silhouette, no lettering.

### ritual

Style reference set `egyptian.png`, `hades.png`, `engravings.png`

1. One ceremonial Egyptian sceptre with low horizontal tapered gold shaft and tiny colored enamel at flared end, readable metal sheen, blade-like point at one end. Lies almost horizontal and low to fit inside the coffin sprite.
2. One joined pair of short worn beige ritual candles with dark wicks, small melted pool inside a dark stubby holder, UNLIT, front angle.
3. EXACT same pair of beige candles in same holder, same width and size, LIT with one small amber flame over each wick and no stray glow. Render whole pair.
4. One small red-hot brass bell tipped on its side, readable small curved dark bronze brim, hot reddish copper body, selective warm bright near-white edge but no smoke.
5. One thick old black prayer book laid shut, worn slate-black leather binding, faint dark-red spine and muted parchment pages exposed at right edge, no symbol or lettering.

### controls

Style reference set `dam.png`, `hall.png`

1. One tiny straight-sided hand held bicycle-style air pump, worn golden brown and brass tube with a dark plunger T handle, horizontal on surface.
2. One heavy short tarnished steel open-end wrench with one hole near the grip, lying diagonal, no other tools.
3. One small old brass and wood screwdriver with compact handle and bright gleam on slender shaft, placed horizontal.
4. One old flattened metal toothpaste-style tube with a folded base and dark cap, lies on its side, off-white and tarnished blue, no writing.
5. One closed small visitor guidebook with dusty pale teal cover, thin ochre page edge and two faded broad unreadable stripes on it. Lies flat, antique paper.

### shaft

Style reference set `cavern.png`, `forest.png`

1. One sturdy round wicker mining basket with dark empty open top, low wall and two little metal hanger tabs, suspended by the scene later, view slightly into the basket and wide, warm brass highlight on edges. No chains.
2. One one-piece rectangular antique iron bar grate in a weathered frame, read as a horizontal cover viewed slightly down obliquely, square grid with open black spaces between. Chunky discrete struts not a fine texture. No surrounds or soil.
3. Cover for the same iron grate seen upward and swung open vertically, tilted slightly backwards. Same rectangular size and iron, holes open transparent, pale green daylight glances on top edge.
4. One small low pile of dead dark umber, ochre and weathered yellow leaves, looks naturally collected on the clearing floor. Only leaves, contained silhouette.
5. One forgotten rectangular treasure trunk, dark ochre-brown riveted wood and clear cameo of a few jewels near a separated lid gap. Long mud-smeared sides. Simple closed-looking horizontal floor profile.

### Ritual book, broken egg, hanging rope, boat label, and tool chests

Create one horizontal strip of FIVE isolated small transparent game sprites in a row for Zork I, Game Boy Advance. Adjacent cells with very broad gutters, same approximate scale across. Style is tight warm shaded late 16-bit fantasy adventure pixel art matching the supplied reference, clear readable chunky 8–28-pixel silhouettes, real transparent alpha. No floors, cast shadows, writing or text. Left to right: (1) one very large open black leather ritual book, viewed at a shallow angle almost horizontal such that both yellow ivory pages are visible, has understated short dark illegible abstract strokes that read as writing but no lettering, rectangular book exterior; (2) one broken jewel-encrusted golden egg in two touching shell halves, studded burgundy red and small sapphire enamel, lying open and cracked, show dark interior with tiny bent-gold gear; (3) one long slender vertical hanging hemp rope with two tightly tied little loops around an unseen narrow rail at its top, slightly tapered shape, parallel fibers in few muted ochre pixels, no rail; (4) one small folded rectangular tan yellowed boat instruction card, lying low, narrow brown edge, no writing; (5) low open pile of two squat rusted dark steel tool chests with hinges and aged brown metal latches, simple group in museum maintenance room, no tools visible.

## State-specific artwork

### rear open

Reference `rear.png`

Keep the exterior composition, camera, clapboard house, forest, ground, palette, and framing unchanged. The intact four-pane kitchen window is open for entry: the lower sash slides straight upward, leaving the lower half of the frame as a dark rectangular aperture while the upper two panes remain in place. Do not show the interior floor or hearth through the opening. No hinge, broken glass, added objects, person, or text.

### kitchen shut

Reference `kitchen.png`

Keep the kitchen composition, table, hearth, shelves, shadows, doorway, and perspective unchanged. Show the same intact four-pane window from inside with the lower sash down in its vertical tracks and the dusk forest visible through all four panes. No hinge or broken glass. No figures, captions, UI, or new props.

### kitchen open

Reference `kitchen.png`

Keep the kitchen composition and furnishings unchanged. Show the same window with its lower sash slid straight upward; retain the upper two panes and leave the lower half as an open view to the dusk forest. Keep the opening aligned with the exterior view. No hinged pane, added props, captions, or UI.

### hatch open

Reference `living_moved.png`

Edit this exact 16-bit living room artwork. Preserve camera, scale, all objects, walls, lighting, foreground, palette and framing exactly. On the floor in the center immediately right of the rolled-up rug, open the very same wide closed rectangular trap door on its back hinge. Replace the area inside the frame with a readable dark rectangular hole in the floor revealing the first two treads of rough rickety wooden stairs descending into black. Put the plank hatch upright behind the hole, along its farther edge at floor level. Its lower rectangular opening remains in precisely the existing position, similar projected width, preserves perspective of parallel floorboards. Keep existing left and right doors, furniture and width. No highlights or outlines from UI, no words or people.

### shortcut open

Reference `living_moved.png`

Edit this exact first-person 16-bit pixel art Living Room frame. Keep the old cottage, rug rolled up, the closed central hatch, floorboard direction, cabinet, fully unchanged camera and lighting. ONLY change the old very left-edge closed wooden door against the wall behind the chair. The Cyclops has burst through it. Turn the central part of that door into a large ragged dark walkable opening with splintered old plank edges and a little glimpse of a grey rocky passage. Keep its frame, right trim, floor, chair, rug and surroundings intact. Work within the leftmost 20 percent. No cyclops, captions, UI, flames or props.

### dam open

Reference `dam.png`

Edit this exact wide faded green-blue pixel art background. Preserve camera, platform, antique console, mounting plate, stone parapet, reservoir lake height, colors, cliff geometry. Only modify the monumental stone dam wall at upper right and the water immediately below it. Draw open broad black rectangular sluice gates with pale fast foaming blue-white water pouring prominently from their low gates into the downstream channel, clearly readable at 240x76. Confine the edit to the dam on screen right. No lighting changes on its console or foreground, no text, people or game UI.

### dam low

Reference `dam.png`

Edit this exact wide 16-bit GBA Dam background. Preserve camera, placed foreground with blank metallic console and mossy parapet, dark slate large cavern and regular huge stone dam structure at upper right. The reservoir behind this dam HAS DRAINED. Remove the broad high-standing water behind the parapet, revealing darker muddy stone slopes, a receded flat slate-brown exposed basin and a narrow ribbon of water down at the bottom. Show high damp waterline. Sluice openings on the dam visibly open and only a limited volume flowing through the old dam. Do not alter the console, left foreground or overall lighting. No text, people or props.

### coffin

Reference `egyptian.png`

TWO transparent game sprite cutouts side by side, wide clear alpha gutter. Draw a solid-gold Egyptian sarcophagus for the exact raised flat wide stone plinth in the attached 16-bit Zork I Egyptian Room. Treat the plinth as the perspective guide only, keep any floor and plinth OUT of the output. Camera square to the carved wall, very shallow downward look. Crucial axis: both the long front edge of the coffin and its long top run perfectly HORIZONTALLY left-to-right, parallel to the long front edge of the tan plinth behind it in the reference. No diagonal tilt of the coffin axis, no foreshortened one-point three-quarter view, no feet under it. A slim low, solid ancient gold anthropoid coffin, head relief at LEFT, feet at RIGHT; burnished dull gold with selective blue enamel and detailed hand-clustered warm brown pixel shading. LEFT sprite is it closed, the face is on top in shallow perspective. RIGHT sprite is the same identical lower box and footprint, lid opened on its far long hinge toward the back wall with the opening dark and visibly empty, lid rim and base stay level and completely horizontal. The empty trough mouth is wide enough for a separate very small horizontal sceptre in the game. Texture must read within 65 render pixels wide. Authentic transparent RGBA around and between both cutouts. No background, floors, writing, shadow outside silhouettes, stands, character, or UI.

### dam refill

Reference `z1_dam_low.png`

Edit this exact GBA pixel art backdrop of the drained Flood Control Dam. Same perspective, framing, stone console, setting, fully drained near basin and low damp waterline exactly. Only the metal sluice gates on the right are now SHUT and water has just begun to collect. Insert shut dark weathered metal gate doors into the visible open dam apertures, remove the small trickles from those apertures, add a few faint shallow blue-gray pools low in the basin floor without hiding the muddy foreground. Preserve image scale, colors and sharp 16-bit pixel style. No extra features, text or objects.

### reservoir south dry

Reference `z1_reservoir_south.png`

Edit this exact GBA first-person pixel art Reservoir South backdrop. Preserve reference camera, cliff geometry, temperature, masonry abutment on right, foreground stone landing and pixel rendering. The reservoir is now DRAINED. Remove the high still-water surface behind the near shore across the middle of the view. Reveal the newly exposed beige-brown slate sediment floor below a clearly visible damp waterline on same far cliffs. One small distant narrow channel of dark blue water still drains away. Natural deep underground ambience, dry-accessible near ground. No treasure chest, sprites, objects, UI, lettering or figures.

### altar

Reference `egyptian.png`

A first-person wide 2.35:1 GBA pixel-art location backdrop for the Altar in Zork I, compatible with the game view of the adjacent Egypt tomb reference and its warm earth hues. A small quiet underground temple chamber, mitered warm dark limestone blocks, facing a single ancient modest freestanding carved stone altar placed near center, with its level bare slab top visually clear at around 55–63 percent height of the image. Leave top EMPTY for a black prayer book and candle sprite placed separately. Stairs descending into the shadow at bottom right. Give the altar clear horizontal tabletop plane, distinct stone rim, no other furniture or mobile objects. Selective warm lantern bounce, slate shadows, no wallpaper, no text, people, light source, torches, UI or border. Detailed 16-bit pixel clusters and decisive large silhouettes.

### cellar hatch open

Reference `z1_cellar_hatch.png`

Edit this exact first-person Zork I cellar scene for the open trap door state. Preserve camera and all decoration or stone. At the top of the stairs change only the small overhead dark wooden hatch slab, now open, leaving the overhead opening visibly empty. Let faint warm house light fall over its upper treads, preserve very dark green slate cellar tone. No items, person or text, same wide framing, same pixel art.

### Walkable ledge at Reservoir North

Edit this exact wide 16-bit Zork I Reservoir North location. Preserve pixel palette and texture, far southern dam left, white chalk cliff right, and wide full high-water surface. In the NEAR foreground add a low narrow visibly walkable stone ledge on the lower right, rendered from exactly the current camera and below the same slate-white cliff. It should have an accessible level area from about x 55–88% of frame and fill at most bottom quarter, connect to the land at right, and show a dark waterline as the blue-gray lake laps the left edge. Keep the reservoir body in the center and left, do not turn the view into a beach. Actual game crop shows rows 10 to 85 of a 240x102 plate, so the dry shelf should be visible before row 85. Flat patch intentionally empty for a little portable air pump. No boat, prop, people, writing, borders or interface.

### South White Cliffs Beach

- Room 166 uses [z1_white_cliffs_south.png](../z1_white_cliffs_south.png). Room 184 keeps [the north beach](../z1_white_cliffs.png), the ImageGen reference for geology, river, palette, and pixel style.
- Room 166 is a narrow rocky beach on the west bank. This view looks north along the footpath to room 184, with the Frigid River at right. It is also the west landing from Frigid River room 182.
- The same background serves the aboard and ashore states. The game draws the boat and dropped items separately.

**Built-in ImageGen prompt**

> Use case: illustration-story. Draw exactly one first-person GBA game background for the SOUTH White Cliffs Beach, Zork I room 166, from the attached shipped NORTH White Cliffs Beach image. The reference defines one continuous place, its cliff geology, Frigid River water, daylight, palette and clustered 16-bit pixel style. Draw a new viewpoint farther south and looking BACK NORTH, at adult eye level. The towering pale cool-gray fractured cliff is now on SCREEN LEFT (west). The blue-green Frigid River is on SCREEN RIGHT (east). Between them is a narrow, significantly rockier strip of shore. From the viewer's feet an unbroken, adult-walkable path of bare gray-brown gravel and worn flat limestone follows the dry riverbank upstream and recedes around a small limestone spur in the central left distance. A distinctive low three-tier block of split limestone at the water's edge in the middle distance recalls the bluff/ledge on the reference shore. Make the path clearly continuous around rocks and at the same elevation; most shoreline boulders are beside the path, so an adult can traverse the gap without climbing or wading. In the foreground leave a small shore landing with shallow river lapping naturally onto low stones at screen right. The above-water horizontal strip is playable ground and should look continuous. Match the reference's pale slate limestone vertical fractures, cool rock shadows, dark teal ripples, soft mist in the distance and thin band of subdued evergreen above the cliff. Clear late-16-bit clustered pixel rendering with short broken edges and readable granular rock shapes. Keep depth perspective, wider river on the right and cliff on left; this is a distinct rockier shore with its own nearby ledges, not a simple mirror flip of the reference. The north path is the only terrestrial exit, with no cave opening or dark recess shaped like a second entrance, no buildings, stairs, bridge, objects, character, signage, boats, text, UI or borders. One opaque wide panorama with ratio 240:102 (2.35:1). When reduced to 240×102, source rows 10–85 make the 240×76 playable crop, so keep the river contact, path bend and limestone landmark in that band, with several pixels of clear path visible at its lower edge.

**mGBA review.** Pass for the native crop and shoreline access, boat placement from aboard and ashore, the cliff and river targets, and floor drops. Walked north to room 184 and returned south. Saving and restoring after dropping the label restored its place on the south beach. [Aboard capture](../../qa/mgba-room-gallery/zork-i/room-166.png).

## Added distinct room backgrounds (Nov 19)

- **Z1 room 25, Damp Cave (`z1_damp_cave.png`):** distinct damp limestone chamber with
  east and west walking tunnels and an irregular, floor-level south crack. References:
  `z1_sandy_cave.png`, `z1_tiny_cave.png`, `z1_white_cliffs.png`, `z1_loud_room.png`.
- **Z1 room 162, Deep Canyon (`z1_deep_canyon.png`):** south canyon ledge above running
  water, level passage approaches and one descending stair toward the Loud Room. References:
  `z1_canyon_bottom.png`, `z1_chasm_south.png`, `z1_chasm_east.png`, `z1_loud_room.png`.
- **Z1 room 220, Studio (`z1_studio.png`):** paint-splattered room, open painted door
  toward the Gallery, and a separate fireplace with a dark narrow chimney. Object 41, the
  ZORK owner's manual described as a small piece of paper on the wall, is a separate sprite
  anchored fully on the painted wall at (48,50), clear of the doorway edge; it is not baked
  into the background. The room's
  two floor-drop anchors remain at (75,86) and (168,86). References: `z1_gallery.png`, `z1_torch_room.png`,
  `z1_attic.png`, `z1_maze.png`.
- **Z1 room 238, Forest Path (`z1_forest_path.png`):** a clear north-south earth path beside
  a large low-branched tree that matches `z1_tree_canopy.png`; the branch does not block the
  path. References: `forest.png`, `z1_tree_canopy.png`, `north.png`.

All four are 240×102 plates with the important geometry inside visible rows 10–85. Their
room-ID mappings and floor anchors are in `src/chapter.c` and `src/room_visuals.c`. They have
not yet been checked in mGBA.

### Reconstructed backgrounds paired with in-game descriptions

The following full prompts were reconstructed from the production PNGs and the bundled Zork I story. They are not recovered historical prompts. The quoted room text is copied from the game's output.

#### z1_damp_cave.png

- Room: Zork I room 25, Damp Cave. [Production reference](../z1_damp_cave.png).
- In-game description:
  > This cave has exits to the west and east, and narrows to a crack toward the south. The earth is particularly damp here.

> **Reconstructed ImageGen prompt:** Create the Damp Cave background for Zork I, first-person GBA scene in detailed late-16-bit clustered pixels, native 240×102 with all entrances and floor contacts inside source rows 10–85. Match the production reference's damp pale limestone chamber and eye-level camera. Show a broad east tunnel at the right, a broad west tunnel at the left, and one irregular, narrow southward crack in the center rock wall. Both walking tunnels meet the flat cave floor continuously; the south crack begins at floor level but stays visibly narrower and rougher than a human doorway. Damp earth and shallow mineral sheen on the ground, with muted gray-beige stone and soft amber lantern light. Keep a clear patch of near floor for drops. No water pool, extra exits, stairs, people, portable props, text, UI or border.

#### z1_deep_canyon.png

- Room: Zork I room 162, Deep Canyon. [Production reference](../z1_deep_canyon.png).
- In-game description:
  > You are on the south edge of a deep canyon. Passages lead off to the east, northwest and southwest. A stairway leads down. You can hear the sound of flowing water from below.

> **Reconstructed ImageGen prompt:** Create the Deep Canyon background for Zork I, a first-person view from the south edge of a deep underground canyon. Match the production reference's pale blocky limestone walls, broad central chasm with a stream far below, and close rock floor. Show the east, northwest and southwest passages in the same positions as the supplied image, each connected to its own level rock approach; one short stone stair descends from the south-edge landing toward the water below. The canyon drop is deep and dangerous, not a walkable foreground surface. Let the water be visible far beneath the ledge and use cool canyon light with subdued gray-tan stone. Detailed late-16-bit clustered pixels, native 240×102, all passage mouths and descending steps in rows 10–85. No bridge, extra stairs, railing, people, props, text, UI or border.

#### z1_studio.png

- Room: Zork I room 220, Studio. [Production reference](../z1_studio.png).
- In-game description:
  > This appears to have been an artist's studio. The walls and floors are splattered with paints of 69 different colors. Strangely enough, nothing of value is hanging here. At the south end of the room is an open door (also covered with paint). A dark and narrow chimney leads up from a fireplace; although you might be able to get up it, it seems unlikely you could get back down. Loosely attached to a wall is a small piece of paper.

> **Reconstructed ImageGen prompt:** Create the Studio background for Zork I, a first-person abandoned artist's room in detailed late-16-bit clustered pixels. Match the production reference's arched painted ceiling, walls and flagstone floor speckled with many small dabs of varied paint, plus one open paint-covered door at the south end and a separate low stone fireplace with a dark narrow chimney rising from it. Keep the doorway floor-level and open; the chimney is a vertical shaft, not a second doorway. Leave a clear painted wall patch at source coordinates around (48,50) for the game's separate small-paper sprite, and preserve both floor-drop areas around (75,86) and (168,86). Warm subdued light, native 240×102 with features in rows 10–85. No framed artwork, valuable objects, fireplace flame, people, extra exits, readable writing, UI or border.

#### z1_forest_path.png

- Room: Zork I room 238, Forest Path. [Production reference](../z1_forest_path.png).
- In-game description:
  > This is a path winding through a dimly lit forest. The path heads north-south here. One particularly large tree with some low branches stands at the edge of the path.

> **Reconstructed ImageGen prompt:** Create the Forest Path background for Zork I, a dim forest location in detailed late-16-bit clustered GBA pixel art, native 240×102. Match the production image and connected Forest/Up a Tree references: a clear earth path runs north to south through dense dusk-lit fir trees, beside one very large tree on the right with a thick low branch extending over the scene. Keep the branch and roots at the path edge so they do not block or narrow the walking route. Use the same deep spruce shadows, muted olive undergrowth and twilight violet-blue light as the forest references. Leave a readable dirt surface in the foreground. No house, grating, nest, bird, characters, extra paths, text, UI or border.

#### z1_smelly_room.png

- Room: Zork I room 93, Smelly Room. [Production reference](../z1_smelly_room.png).
- In-game description:
  > This is a small nondescript room. However, from the direction of a small descending staircase a foul odor can be detected. To the south is a narrow tunnel.

> **Reconstructed ImageGen prompt:** Create a small nondescript stone room in Zork I, matching the production reference's close square masonry, flat flagstone floor and eye-level first-person camera. A narrow south tunnel recedes from the center of the far wall. In the near floor, show the small descending stair that marks the source of the foul odor: a short, rough set of steps descending into a dark floor opening, with its top landing flush with the room floor. Keep the tunnel and stair distinct. Use warm subdued lantern light, worn brown-gray stone and detailed late-16-bit clustered pixels. Native 240×102, keep the stair and tunnel within rows 10–85 and leave some clear foreground floor. Do not illustrate smell, smoke, gas, extra exits, people, props, text, UI or border.

#### z1_slide_room.png

- Room: Zork I room 31, Slide Room. [Production reference](../z1_slide_room.png).
- In-game description:
  > This is a small chamber, which appears to have been part of a coal mine. On the south wall of the chamber the letters "Granite Wall" are etched in the rock. To the east is a long passage, and there is a steep metal slide twisting downward. To the north is a small opening.

> **Reconstructed ImageGen prompt:** Create the Slide Room background for Zork I, a small former coal-mine chamber in detailed late-16-bit clustered pixel art. Match the production reference's rough dark rock walls and low first-person camera. Place the exact in-scene inscription GRANITE WALL, etched on the south wall at the left; it is the only readable writing. Show a long eastbound passage and a separate small north opening. A steep smooth metal slide twists downward through the room, with its upper portion visibly entering a supported rock opening and its lower end reaching the floor at the west side; keep it clear of the walking passage. Native 240×102, all entrances and the slide inside visible rows 10–85. No additional doors, people, loose props, UI, captions or border.

#### z1_forest167.png

- Room: Zork I room 167, Forest. [Production reference](../z1_forest167.png).
- In-game description:
  > The forest thins out, revealing impassable mountains.

> **Reconstructed ImageGen prompt:** Create the Zork I Forest room 167 background in detailed late-16-bit clustered pixel art, matching the existing dusk forest palette and production reference. From a clear forest path, show the trees thinning toward a broad wall of steep, jagged mountain peaks ahead; the peaks are distant and visibly impassable, with no pass, trail or open route through them. Tall firs frame the left and right edges, while the path fades into rocky foothills before reaching the mountains. Twilight violet-blue sky behind cool slate peaks, warm muted undergrowth and readable large shapes. Native 240×102; keep the mountains and path in visible rows 10–85. No added exit, buildings, people, animals, props, text, UI or border.

#### z1_barrow_outside.png

- Room: Zork I room 244, Stone Barrow. [Production reference](../z1_barrow_outside.png).
- In-game description:
  > You are standing in front of a massive barrow of stone. In the east face is a huge stone door which is open. You cannot see into the dark of the tomb.

> **Reconstructed ImageGen prompt:** Recreate the Stone Barrow background for Zork I from the production reference, as a first-person late-16-bit pixel-art scene at native 240×102. Show a massive weathered stone burial mound rising behind a flat, grassy approach, with a single huge open rectangular stone door set into its east-facing wall. The entry must be visibly open but nearly black inside, with no interior details revealed. Use cool gray and muted olive stone under overcast dusk light, chunky pixel clusters and clear silhouettes. Keep the doorway and foreground landing within the center crop; leave the approach clear for game objects. No people, tomb contents, torches, extra openings, text, UI or border.

#### z1_bat_room.png

- Room: Zork I room 235, Bat Room. [Production reference](../z1_bat_room.png).
- In-game description:
  > You are in a small room which has doors only to the east and south.
- Additional game text: “A large vampire bat, hanging from the ceiling, swoops down at you!” The bat and jade figurine are separate game sprites.

> **Reconstructed ImageGen prompt:** Recreate the Bat Room background for Zork I, matching the production image's small, bare, dark stone chamber and close first-person camera. Include exactly two unobstructed floor-level exits, one east and one south, in their reference positions. Use muted blue-gray masonry, a simple flagstone floor, and subdued amber lantern light with deep shadow in the exit mouths. Leave the ceiling and the foreground floor clear: the vampire bat and jade figurine are drawn by the game as separate sprites. Native 240×102, clustered 16-bit pixel art. No bat, treasure, furniture, extra doors, people, writing, UI or border.

#### z1_coal_mine.png

- Rooms: Zork I rooms 3, 90, 112, and 173. [Production reference](../z1_coal_mine.png).
- In-game description:
  > This is a nondescript part of a coal mine.

> **Reconstructed ImageGen prompt:** Recreate the generic Coal Mine background for Zork I from the production reference, in first-person 16-bit clustered pixel art at native 240×102. Show a rough, irregular tunnel cut through dark coal-bearing rock, supported by sturdy weathered timber braces. Keep the tunnel route broad and readable, with uneven charcoal seams, brown-gray stone, sparse coal glints, and warm dim lantern bounce. Match the production framing and maintain a clear walkable floor in front. This is an unmarked nondescript mine section: no signs, carts, rails, people, loose tools, extra props, text, UI or border.

#### z1_cold_passage.png

- Room: Zork I room 139, Cold Passage. [Production reference](../z1_cold_passage.png).
- In-game description:
  > This is a cold and damp corridor where a long east-west passageway turns into a southward path.

> **Reconstructed ImageGen prompt:** Recreate the Cold Passage background for Zork I to match the supplied production image: a cold, damp stone corridor in first-person view, with the long passage continuing east-west and a distinct branch turning south. Preserve the reference's blue-gray palette, wet rock highlights, close corridor walls, and floor-level junction geometry. Keep all three route directions readable and connected to the same flagstone floor. Detailed late-16-bit pixel clusters, native 240×102, subdued lantern illumination. No water pool, ice, people, props, extra exits, text, UI or border.

#### z1_dam_base.png

- Room: Zork I room 111, Dam Base. [Production reference](../z1_dam_base.png).
- In-game description:
  > You are at the base of Flood Control Dam #3, which looms above you and to the north. The river Frigid is flowing by here. Along the river are the White Cliffs which seem to form giant walls stretching from north to south along the shores of the river as it winds its way downstream.
- Separate room object: “There is a folded pile of plastic here which has a small valve attached.”

> **Saved ImageGen prompt:** TOP LEFT, the base of the huge masonry dam as seen from a low west landing looking downstream to the southeast. Huge regular mossy dam abutment left behind our shoulder, towering pale gray-white limestone cliffs on EAST (screen left while looking south from this position use them visibly across the opposite right bank), dark blue-gray flowing water, low accessible stone landing at lower left and center. No boat. This is a quadrant excerpt from the Zork I follow-up room sheet; shared style instructions specify a first-person 2.35:1 GBA plate, deliberately clustered 16-bit pixels, restrained highlights, worn materials, and clear ground support.

#### z1_dam_lobby.png

- Room: Zork I room 120, Dam Lobby. [Production reference](../z1_dam_lobby.png).
- In-game description:
  > This room appears to have been the waiting room for groups touring the dam. There are open doorways here to the north and east marked “Private”, and there is a path leading south over the top of the dam.
- Separate objects: guidebooks and a matchbook rest on the desk.

> **Saved ImageGen prompt:** TOP LEFT, a clearly indoor abandoned dam visitor lobby. Cut gray-green masonry and worn floor, a simple wooden reception desk across the center-left with empty flat tabletop around 60% height, blue-gray filtered light from open exit south, doors to north and east, no books or loose props. This is a quadrant excerpt from the Zork I follow-up room sheet; shared style instructions specify a first-person 2.35:1 GBA plate, deliberately clustered 16-bit pixels, restrained highlights, worn materials, and clear ground support.

#### z1_dam_open.png

- Room: Zork I room 178, Dam top, open-sluice state. [Production reference](../z1_dam_open.png).
- In-game state description: “The sluice gates are open, and water rushes through the dam. The water level behind the dam is still high.”
- State event: “The sluice gates open and water pours through the dam.”

> **Reconstructed ImageGen prompt:** Recreate the open-sluice state of the Zork I Flood Control Dam #3 background from the production image. Preserve the exact viewpoint, dam-top paths, stone control console, scale, and 16-bit pixel-art construction. Show the metal sluice gates open with forceful streams of water rushing through the apertures; keep the reservoir behind the dam visibly high. Maintain the reference's cool gray masonry and muted blue water. The control console is part of the background, but keep its controls blank and unlettered. Native 240×102. No people, extra structures, signs, captions, UI or border.

#### z1_dam_low.png

- Room: Zork I room 178, Dam top, sluices open after the reservoir has drained. [Production reference](../z1_dam_low.png).
- Story pairing: the dam sluices open after the wrench turns the bolt. From Reservoir North, the lowered-water description is: “You are in a large cavernous room, the south of which was formerly a lake. However, with the water level lowered, there is merely a wide stream running through there.”

- In-game state event (Dam, room 178): “The sluice gates open and water pours through the dam.”

> **Saved ImageGen prompt:** Edit this exact wide 16-bit GBA Dam background. Preserve camera, placed foreground with blank metallic console and mossy parapet, dark slate large cavern and regular huge stone dam structure at upper right. The reservoir behind this dam HAS DRAINED. Remove the broad high-standing water behind the parapet, revealing darker muddy stone slopes, a receded flat slate-brown exposed basin and a narrow ribbon of water down at the bottom. Show high damp waterline. Sluice openings on the dam visibly open and only a limited volume flowing through the old dam. Do not alter the console, left foreground or overall lighting. No text, people or props.

#### z1_dam_refill.png

- Room: Zork I room 178, Dam top, refill state. [Production reference](../z1_dam_refill.png).
- In-game state description: “The sluice gates close and water starts to collect behind the dam.”
- Saved edit prompt copied in full below.

> **Saved ImageGen prompt:** Edit this exact GBA pixel art backdrop of the drained Flood Control Dam. Same perspective, framing, stone console, setting, fully drained near basin and low damp waterline exactly. Only the metal sluice gates on the right are now SHUT and water has just begun to collect. Insert shut dark weathered metal gate doors into the visible open dam apertures, remove the small trickles from those apertures, add a few faint shallow blue-gray pools low in the basin floor without hiding the muddy foreground. Preserve image scale, colors and sharp 16-bit pixel style. No extra features, text or objects.

#### z1_altar.png

- Room: Zork I room 129, Altar. [Production reference](../z1_altar.png).
- In-game description:
  > This is the south end of a large temple. In front of you is what appears to be an altar. In one corner is a small hole in the floor which leads into darkness. You probably could not get back up it.
  > On the two ends of the altar are burning candles.
  > On the altar is a large black book, open to page 569.
- The candles and book are separate game sprites staged on the altar surface.

> **Saved ImageGen prompt:** A first-person wide 2.35:1 GBA pixel-art location backdrop for the Altar in Zork I, compatible with the game view of the adjacent Egypt tomb reference and its warm earth hues. A small quiet underground temple chamber, mitered warm dark limestone blocks, facing a single ancient modest freestanding carved stone altar placed near center, with its level bare slab top visually clear at around 55–63 percent height of the image. Leave top EMPTY for a black prayer book and candle sprite placed separately. Stairs descending into the shadow at bottom right. Give the altar clear horizontal tabletop plane, distinct stone rim, no other furniture or mobile objects. Selective warm lantern bounce, slate shadows, no wallpaper, no text, people, light source, torches, UI or border. Detailed 16-bit pixel clusters and decisive large silhouettes.

#### z1_maintenance.png

- Room: Zork I room 224, Maintenance Room. [Production reference](../z1_maintenance.png).
- In-game description:
  > This is what appears to have been the maintenance room for Flood Control Dam #3. Apparently, this room has been ransacked recently, for most of the valuable equipment is gone. On the wall in front of you is a group of buttons colored blue, yellow, brown, and red. There are doorways to the west and south.
- The colored buttons, tools, and tool chests are separate game sprites; the panel sockets and room geometry are in the background.

> **Saved ImageGen prompt:** TOP RIGHT, the dam maintenance room. Squat damp green-gray masonry chamber, copper water pipe on east/right wall, two doorways left/back and shallow water channels in the flagstones up front. A central box with FOUR separate blank matching round metal button sockets in one horizontal line at x=30, 42, 54, 66 percent, y around 44 percent. Room for colored controls added separately. Space on floor under sockets for tools. No water over floor yet. This is a quadrant excerpt from the Zork I follow-up room sheet; shared style instructions specify a first-person 2.35:1 GBA plate, deliberately clustered 16-bit pixels, restrained highlights, worn materials, and clear ground support.

#### z1_dome.png

- Room: Zork I room 11, Dome Room. [Production reference](../z1_dome.png).
- In-game description:
  > You are at the periphery of a large dome, which forms the ceiling of another room below. Protecting you from a precipitous drop is a wooden railing which circles the dome.

> **Reconstructed ImageGen prompt:** Recreate the Dome Room background for Zork I from the production reference. First-person view from the perimeter of a vast circular stone dome, with a continuous wooden safety railing curving around the edge and a sheer central drop into the room far below. Match the original camera height, circular geometry, railing construction, stone color and subdued underground lighting. Preserve the steep open void beyond the railing and keep the near-side floor walkable. Detailed late-16-bit clustered pixel art, native 240×102. No characters, furniture, extra openings, text, UI or border.

#### z1_east_west_passage.png

- Room: Zork I room 130, East-West Passage. [Production reference](../z1_east_west_passage.png).
- In-game description:
  > This is a narrow east-west passageway. There is a narrow stairway leading down at the north end of the room.

> **Reconstructed ImageGen prompt:** Recreate the East-West Passage background for Zork I to match the production image: a narrow first-person stone corridor running east-west, with one narrow stairway descending at the north end. Preserve the reference's corridor width, viewpoint, stonework and placement of the single stair opening. Use muted gray-brown masonry, dim warm bounce light and clear floor-level connections in detailed late-16-bit clustered pixels. Native 240×102. No additional exits, people, loose props, writing, UI or border.

#### z1_engraving_cave.png

- Room: Zork I room 69, Engravings Cave. [Production reference](../z1_engraving_cave.png).
- In-game description:
  > You have entered a low cave with passages leading northwest and east.
- Additional game text: “There are old engravings on the walls here.”

> **Reconstructed ImageGen prompt:** Recreate the Engravings Cave background for Zork I from the production reference, in first-person late-16-bit clustered pixel art at native 240×102. Show a low, warm-brown limestone cave with two distinct dark passage mouths, one leading northwest at the left and one east at the right. Fill the central wall with weathered ancient geometric engravings—simple spirals, zigzags, and angular motifs—matching the reference; they should look hand-cut and old, not like modern writing. Keep the cave low and the floor continuous between exits. No people, furniture, readable text, extra passage, props, UI or border.

#### z1_mine_entrance.png

- Room: Zork I room 188, Mine Entrance. [Production reference](../z1_mine_entrance.png).
- In-game description:
  > You are standing at the entrance of what might have been a coal mine. The shaft enters the west wall, and there is another exit on the south end of the room.

> **Reconstructed ImageGen prompt:** Recreate the Mine Entrance background for Zork I from the production reference, a first-person 16-bit pixel-art chamber at the mouth of an abandoned coal mine. Show a timber-braced mine shaft entering through the west wall and a separate rough exit at the south end. Preserve the image's close uneven gray-brown rock, heavy dark support beams, central open stone floor, and warm low lantern bounce. Keep both passages distinct and connected to a walkable foreground. Native 240×102, strong clustered pixels. No coal pile, people, carts, rails, signs, extra exits, text, UI or border.

#### z1_narrow_passage.png

- Room: Zork I room 228, Narrow Passage. [Production reference](../z1_narrow_passage.png).
- In-game description:
  > This is a long and narrow corridor where a long north-south passageway briefly narrows even further.

> **Reconstructed ImageGen prompt:** Recreate the Narrow Passage background for Zork I to match the production reference: a long straight north-south cave corridor viewed at eye level, where the already narrow passage pinches tighter around its middle before continuing onward. Use layered pale limestone walls, a low irregular ceiling, and a flat dusty stone floor that remains continuous through the constriction. Preserve the reference's near-symmetry and strong central vanishing point, with subdued warm-gray lantern light and crisp late-16-bit pixel clusters. Native 240×102. No side exits, doors, people, props, writing, UI or border.

#### z1_north_south_passage.png

- Room: Zork I room 175, North-South Passage. [Production reference](../z1_north_south_passage.png).
- In-game description:
  > This is a high north-south passage, which forks to the northeast.

> **Reconstructed ImageGen prompt:** Recreate the North-South Passage background for Zork I from the production reference, a high vaulted underground corridor running north-south with one clearly visible branch opening to the northeast. Preserve the tall repeating stone arches, central flagstone route, and right-hand side opening as shown in the reference. Use cool blue depth at the far end, muted slate masonry, and warm amber lantern highlights on nearby arches. Keep the fork readable as a separate passage without interrupting the main walkable floor. Detailed clustered 16-bit pixels, native 240×102. No additional exits, people, torches, props, text, UI or border.

#### z1_temple.png

- Room: Zork I room 2, Temple, north end. [Production reference](../z1_temple.png).
- In-game description:
  > This is the north end of a large temple. On the east wall is an ancient inscription, probably a prayer in a long-forgotten language. Below the prayer is a staircase leading down. The west wall is solid granite. The exit to the north end of the room is through huge marble pillars.
- The prayer, bell, and stair target are rendered separately by the game.

> **Reconstructed ImageGen prompt:** Recreate the north end of the Zork I Temple from the production reference in first-person late-16-bit pixel art. Show an imposing ancient stone chamber with huge pale marble pillars framing the north exit, a solid granite west wall, and a carved rectangular panel area on the east wall reserved for the separate prayer sprite. At the east wall's base, preserve the reference's dark stair opening and landing for the separate stair target. Use warm lantern light over ochre-gray block masonry and a broad clear flagstone floor. Native 240×102, deliberate clustered pixels. Do not add readable writing, a bell, people, extra columns or exits, UI or border.

#### z1_machine_room.png

- Room: Zork I room 89, Machine Room.
- In-game description:
  > This is a large, cold room whose sole exit is to the north. In one corner there is a machine which is reminiscent of a clothes dryer. On its face is a switch which is labelled “START”. The switch does not appear to be manipulable by any human hand (unless the fingers are about 1/16 by 1/4 inch). On the front of the machine is a large lid, which is closed.
- [Production reference](../z1_machine_room.png) includes the machine and switch as room scenery; the machine and switch are focus targets over that painted form. [Open lid](../z1_machine_room_open.png) uses the same room with the lid region replaced.

> **Reconstructed ImageGen prompt:** Recreate Zork I's Machine Room background from the supplied production reference, a large cold underground stone chamber in first-person 16-bit pixel art. Show one doorway to the north, a broad cracked flagstone floor, and a single compact dryer-like machine in the right corner with a closed circular lid and a small red START switch integrated into its face. Keep the machine's switch legible at 240×102 scale while the rest of the room stays plain and cold. Use cool blue-gray masonry and restrained amber edge light. Do not add any other machine, doorway, loose object, character, readable text beyond START, UI or border.

> **Revision prompt:** Match the Drafty Room's green-gray mine rock and warm lantern bounce. Place the single north passage at left and the compact dryer-like machine at right. Keep its small red switch on the face. Use an irregular natural rock opening with a continuous stone floor. For the open state, open only the front lid to reveal the drum. Preserve the camera and all surrounding architecture. The open production image retains the closed background outside the lid and machine region.

#### z1_shaft_bottom.png and z1_shaft.png

- Zork I rooms 249 (Drafty Room) and 245 (Shaft Room).
- [Drafty Room](../z1_shaft_bottom.png) is the bottom of the shaft, with a south passage to room 89 and a very narrow east passage to room 8. [Shaft Room](../z1_shaft.png) has north and west exits and a small floor shaft under a metal framework.
- The chain and wicker basket are separate runtime layers. The basket moves between the two rooms. The shaft is too small for the player.

> **Drafty Room proposal:** Retain the earlier linked proposal's close green-gray rock, overhead shaft lip, narrow timber approach and natural rock passage. Leave the middle floor clear for the lowered basket and chain. Use warm lantern highlights and clustered 16-bit pixels.

> **Passage revision prompt:** Replace the constructed blue-gray brick arch on both sides of the Drafty–Machine route with a simple irregular opening in the surrounding green-gray mine rock. Keep the mouth at the same position and standing height, with the floor continuing into the passage. Preserve all other architecture and lighting.

> **Shaft Room revision prompt:** Show a large underground stone room with a small floor shaft under a metal framework, pulley and winch. Align the pulley above the shaft. Leave the chain and basket for separate game sprites. Match the Drafty Room's green-gray rock and warm lantern lighting. Keep the shaft too small for a person.

#### z1_mine_dead_end.png

- Room: Zork I room 156, Dead End. [Production reference](../z1_mine_dead_end.png).
- In-game description:
  > You have come to a dead end in the mine.
- Separate room object: “There is a small pile of coal here.” Coal is drawn by the game, not baked into the background.

> **Reconstructed ImageGen prompt:** Recreate the Zork I mine Dead End background from the production reference. Show a low, heavily timber-braced coal-mine tunnel that runs forward and terminates at a solid rough rock wall, with dark coal seams and a little loose stone in the walls. Preserve the warm near-field lantern light, the heavy oak supports across the ceiling and sides, and a flat clear floor leading to the dead end. Leave the small coal pile out for the separate game sprite. Detailed late-16-bit clustered pixels, native 240×102. No side opening, people, cart, tools, lettering, UI or border.

#### z1_kitchen_shut.png

- Room: Zork I room 27, Kitchen. [Production reference](../z1_kitchen_shut.png).
- In-game description:
  > You are in the kitchen of the white house. A table seems to have been used recently for the preparation of food. A passage leads to the west and a dark staircase can be seen leading upward. A dark chimney leads down and to the east is a small window which is slightly ajar.
- The image is the closed-window state selected from the kitchen window's open flag. The bottle, water, and brown sack are separate game objects.

> **Saved ImageGen prompt:** Keep the kitchen composition, table, hearth, shelves, shadows, doorway, and perspective unchanged. Show the same intact four-pane window from inside with the lower sash down in its vertical tracks and the dusk forest visible through all four panes. No hinge or broken glass. No figures, captions, UI, or new props.

#### z1_rear_open.png

- Room: Zork I room 85, Behind House. [Production reference](../z1_rear_open.png).
- In-game description:
  > You are behind the white house. A path leads into the forest to the east. In one corner of the house there is a small window which is slightly ajar.
- This is the opened state of the same kitchen window seen from outside; the lower sash slides up for entry.

> **Saved ImageGen prompt:** Keep the exterior composition, camera, clapboard house, forest, ground, palette, and framing unchanged. The intact four-pane kitchen window is open for entry: the lower sash slides straight upward, leaving the lower half of the frame as a dark rectangular aperture while the upper two panes remain in place. Do not show the interior floor or hearth through the opening. No hinge, broken glass, added objects, person, or text.

#### z1_hatch_open.png

- Room: Zork I room 75, Living Room. [Production reference](../z1_hatch_open.png).
- Base in-game description:
  > You are in the living room. There is a doorway to the east, a wooden door with strange gothic lettering to the west, which appears to be nailed shut, a trophy case, and a large oriental rug in the center of the room.
  > Above the trophy case hangs an elvish sword of great antiquity.
  > A battery-powered brass lantern is on the trophy case.
- This state shows the rug moved and the trap door open, exposing stairs into the cellar.

- In-game state event:
  > The door reluctantly opens to reveal a rickety staircase descending into darkness.

> **Saved ImageGen prompt:** Edit this exact 16-bit living room artwork. Preserve camera, scale, all objects, walls, lighting, foreground, palette and framing exactly. On the floor in the center immediately right of the rolled-up rug, open the very same wide closed rectangular trap door on its back hinge. Replace the area inside the frame with a readable dark rectangular hole in the floor revealing the first two treads of rough rickety wooden stairs descending into black. Put the plank hatch upright behind the hole, along its farther edge at floor level. Its lower rectangular opening remains in precisely the existing position, similar projected width, preserves perspective of parallel floorboards. Keep existing left and right doors, furniture and width. No highlights or outlines from UI, no words or people.

#### z1_living_shortcut.png

- Room: Zork I room 75, Living Room. [Production reference](../z1_living_shortcut.png).
- Base in-game description: same Living Room text quoted under `z1_hatch_open.png` above.
- Story state: the Cyclops has broken through the west door; the rug remains in place and the trap door is not exposed.

- In-game story event (Cyclops Room, room 78):
  > The cyclops, hearing the name of his father's deadly nemesis, flees the room by knocking down the wall on the east of the room.

> **Reconstructed ImageGen prompt:** Recreate the Living Room shortcut background for Zork I from the production image, preserving the old cottage room's camera, furniture, wood-paneled walls, trophy cabinet, and warm dusk palette. Keep the oriental rug fully spread across the center floor and leave the cellar trap door concealed beneath it. At the far left, change only the west door into a large dark walkable breach with splintered plank edges, showing a glimpse of gray rock beyond. Do not draw the Cyclops, sword, or lantern; those remain separate sprites. Native 240×102, detailed 16-bit clustered pixels. No other damage, extra passage, text, UI or border.

#### z1_living_moved_shortcut.png

- Room: Zork I room 75, Living Room. [Production reference](../z1_living_moved_shortcut.png).
- Base in-game description: same Living Room text quoted under `z1_hatch_open.png` above.
- Story state: the rug is rolled to the left, revealing the closed trap door, and the Cyclops shortcut through the west door is open.

- In-game state events:
  > With a great effort, the rug is moved to one side of the room, revealing the dusty cover of a closed trap door.
  > The cyclops, hearing the name of his father's deadly nemesis, flees the room by knocking down the wall on the east of the room.

> **Reconstructed ImageGen prompt:** Recreate the combined Living Room state for Zork I from the production image. Preserve the exact cottage camera, walls, trophy cabinet, right kitchen doorway, floorboard perspective, dusk lighting, and 16-bit clustered pixels. Roll the center rug off to the far left beside the chair, exposing the same flush rectangular wooden cellar hatch in the floor with its small dark handle; keep the hatch closed. At the far left, show the Cyclops-created dark breach through the west door with rough splintered edges and a glimpse of gray rock. Leave the breach and hatch visually distinct. Do not draw the Cyclops, sword, or lantern, which are separate game sprites. Native 240×102. No other damage, props, writing, UI or border.

#### z1_hatch_open_shortcut.png

- Room: Zork I room 75, Living Room. [Production reference](../z1_hatch_open_shortcut.png).
- Base in-game description: same Living Room text quoted under `z1_hatch_open.png` above.
- Story state: both changes are active—the west-door Cyclops shortcut is broken open, and the uncovered floor hatch opens onto the descending cellar stairs.

- In-game state events:
  > The door reluctantly opens to reveal a rickety staircase descending into darkness.
  > The cyclops, hearing the name of his father's deadly nemesis, flees the room by knocking down the wall on the east of the room.

> **Reconstructed ImageGen prompt:** Recreate the combined open-hatch and Cyclops-shortcut state of the Zork I Living Room from the production image. Preserve the old cottage camera, furniture, paneling, floorboard perspective, trophy cabinet, right kitchen doorway, warm dusk lighting, and clustered 16-bit pixel art. Keep the rug rolled to the left. Show the central rectangular floor opening with its hinged wooden hatch raised behind it and the first rough steps descending into darkness. At the far left, show the separate large breach through the west door with splintered plank edges and a glimpse of gray rock. Do not merge the two openings or draw the Cyclops, sword, or lantern. Native 240×102. No extra damage, props, writing, UI or border.

#### z1_cellar_hatch_open.png

- Room: Zork I room 33, Cellar. [Production reference](../z1_cellar_hatch_open.png).
- In-game description:
  > You are in a dark and damp cellar with a narrow passageway leading north, and a crawlway to the south. On the west is the bottom of a steep metal ramp which is unclimbable.
- Story state: the hatch is open overhead after entry through the Living Room trap door; the stair target is separate.

> **Saved ImageGen prompt:** Edit this exact first-person Zork I cellar scene for the open trap door state. Preserve camera and all decoration or stone. At the top of the stairs change only the small overhead dark wooden hatch slab, now open, leaving the overhead opening visibly empty. Let faint warm house light fall over its upper treads, preserve very dark green slate cellar tone. No items, person or text, same wide framing, same pixel art.

#### z1_mirror_north.png and z1_mirror_south.png

- Rooms: Zork I rooms 52 and 110, Mirror Room. Both have the same in-game description:
  > You are in a large square room with tall ceilings. On the south wall is an enormous mirror which fills the entire wall. There are exits on the other three sides of the room.
- Production references: [north asset](../z1_mirror_north.png), [south asset](../z1_mirror_south.png). The saved route sheet describes two companion renderings; the current runtime uses `z1_mirror_north.png` for both rooms, while `z1_mirror_south.png` is retained art.

> **Saved ImageGen prompt for `z1_mirror_north.png`:** TOP LEFT, a square subterranean Mirror Room. Huge single aged dark glass West Empire mirror fills one far wall, rough rectangular carved stone frame, glass has muted teal slate reflections with broad clean unbroken surface, other walls and side exits visible, floor uncluttered. Camera aimed at the North wall with side passages visible either side.

> **Saved ImageGen prompt for `z1_mirror_south.png`:** TOP RIGHT, the companion Mirror Room on the other side of the mirror. Huge far-wall mirror in a closely matching frame, slightly warmer brown and blue stones, irregular bands and changed side columns to tell the two ends apart. Camera aimed at the SOUTH wall, exits visible both sides. Low neutral amber lighting, empty floor, no characters.

#### z1_mirror_broken.png

- Rooms/state: Zork I rooms 52 and 110, Mirror Room, once global 35 records the smashed mirror. [Production reference](../z1_mirror_broken.png).
- In-game state text:
  > Unfortunately, the mirror has been destroyed by your recklessness.

> **Saved ImageGen prompt:** Edit `z1_mirror_north.png`. Use `aquarium_broken.png` only as a reference for how broken glass is painted in this game. Zork I Mirror Room after the mirror is smashed. Keep the camera, carved stone frame, pillars, side passages, lighting and palette exactly as they are. Most of the glass has fallen out: a few large jagged pieces of the same muted teal glass still cling to the frame, with plain dark masonry behind. Broken glass lies on the floor below the frame, leaving the foreground clear. Detailed late-16-bit clustered pixels, restrained edges, no bright outlines. 240x102 composition, key details inside rows 10-85. No opening or passage behind the mirror, no people, text, UI or border.

#### z1_reservoir_north.png

- Rooms: Zork I rooms 95, Reservoir, and 191, Reservoir North, when the lake is full. [Production reference](../z1_reservoir_north.png).
- In-game descriptions:
  > You are on the lake. Beaches can be seen north and south. Upstream a small stream enters the lake through a narrow cleft in the rocks. The dam can be seen downstream.
  > You are in a large cavernous room, north of a large lake. There is a slimy stairway leaving the room to the north.
- The hand-held air pump is a separate sprite in Reservoir North.

> **Saved base ImageGen prompt:** BOTTOM LEFT, reservoir north facing south in a vast cavern, muddy slate ledge with a detritus waterline, tall chalky slate-white cliff at right. Full steel-blue water covers the middle and foreground so a narrow near ledge remains. In the far south left, recognizable straight masonry dam wall.

> **Saved edit prompt for this production asset:** Edit this exact wide 16-bit Zork I Reservoir North location. Preserve pixel palette and texture, far southern dam left, white chalk cliff right, and wide full high-water surface. In the NEAR foreground add a low narrow visibly walkable stone ledge on the lower right, rendered from exactly the current camera and below the same slate-white cliff. It should have an accessible level area from about x 55–88% of frame and fill at most bottom quarter, connect to the land at right, and show a dark waterline as the blue-gray lake laps the left edge. Keep the reservoir body in the center and left, do not turn the view into a beach. Actual game crop shows rows 10 to 85 of a 240x102 plate, so the dry shelf should be visible before row 85. Flat patch intentionally empty for a little portable air pump. No boat, prop, people, writing, borders or interface.

#### z1_reservoir_drained.png

- Rooms: Zork I rooms 95, Reservoir, and 191, Reservoir North, after the lake drains. [Production reference](../z1_reservoir_drained.png).
- In-game descriptions:
  > You are on what used to be a large lake, but which is now a large mud pile. There are “shores” to the north and south.
  > Lying half buried in the mud is an old trunk, bulging with jewels.
  > You are in a large cavernous room, the south of which was formerly a lake. However, with the water level lowered, there is merely a wide stream running through there. There is a slimy stairway leaving the room to the north.
- The trunk, air pump, water and stair targets are separate game items/targets.

> **Saved ImageGen prompt:** BOTTOM RIGHT, exactly the SAME reservoir immediately after draining, same camera, left masonry dam and white chalk cliff to the right, same ledges. Replace high water with broad muddy exposed basin, old waterline, moist gray shingle and only a narrow silver stream far away. Flat accessible basin in center foreground for treasure added separately.

#### z1_reservoir_south_dry.png

- Room: Zork I room 123, Reservoir South, after the water level falls. [Production reference](../z1_reservoir_south_dry.png).
- In-game description:
  > You are in a long room on the south shore of a large lake, far too deep and wide for crossing.
  > The water level is now quite low here and you could easily cross over to the other side.
- In the earlier draining state, the game says: “You notice, however, that the water level appears to be dropping at a rapid rate. Before long, it might be possible to cross to the other side from here.”

> **Saved ImageGen prompt:** Edit this exact GBA first-person pixel art Reservoir South backdrop. Preserve reference camera, cliff geometry, temperature, masonry abutment on right, foreground stone landing and pixel rendering. The reservoir is now DRAINED. Remove the high still-water surface behind the near shore across the middle of the view. Reveal the newly exposed beige-brown slate sediment floor below a clearly visible damp waterline on same far cliffs. One small distant narrow channel of dark blue water still drains away. Natural deep underground ambience, dry-accessible near ground. No treasure chest, sprites, objects, UI, lettering or figures.

#### z1_river_bend.png

- Room: Zork I room 174, Frigid River. [Production reference](../z1_river_bend.png).
- In-game description:
  > The river turns a corner here making it impossible to see the Dam. The White Cliffs loom on the east bank and large rocks prevent landing on the west.

> **Saved ImageGen prompt:** BOTTOM LEFT, farther along the same blue-gray river looking south, visibly faster current bends between the pale east-side cliffs and a low narrow strip of gray shingle on west/right. White water ripples kept to the sides with open central water in foreground for a boat. Distant hazy valley and strong geological continuity with the prior views, dark slate and pale chalk, no boat.

#### z1_river_rapids.png

- Room: Zork I room 53, Frigid River. [Production reference](../z1_river_rapids.png).
- In-game description:
  > The sound of rushing water is nearly unbearable here. On the east shore is a large landing area.

> **Saved ImageGen prompt:** BOTTOM LEFT, final very fast rapids ABOVE Aragain Falls from water level, the same pale blue-gray cliff walls part at the edge of a mighty drop, heavy mist ahead, strong flowing froth recedes; open foreground water for boat; no boat. Show where the current is going.

#### z1_rocky_ledge.png

- Room: Zork I room 21, Rocky Ledge. [Production reference](../z1_rocky_ledge.png).
- In-game description:
  > You are on a ledge about halfway up the wall of the river canyon. You can see from here that the main flow from Aragain Falls twists along a passage which it is impossible for you to enter. Below you is the canyon bottom. Above you is more cliff, which appears climbable.

> **Reconstructed ImageGen prompt:** Recreate the Rocky Ledge background for Zork I from the production reference, a first-person view from a narrow shelf halfway up a towering river canyon wall. A precarious stone path clings to the left cliff and recedes along the rock face; beyond its edge, the deep canyon falls away to a distant river and Aragain Falls. Show more climbable cliff continuing above, but no route into the main river channel. Use warm sandstone in the near wall, cool violet-gray canyon depths, distant green valley and misty waterfall. Detailed late-16-bit clustered pixel art, native 240×102. Keep a narrow but walkable ledge in the foreground; no railing, bridge, people, extra paths, props, text, UI or border.

#### z1_round_room.png

- Room: Zork I room 15, Round Room. [Production reference](../z1_round_room.png).
- In-game description:
  > This is a circular stone room with passages in all directions. Several of them have unfortunately been blocked by cave-ins.

> **Reconstructed ImageGen prompt:** Recreate the Round Room background for Zork I from the production reference: a circular underground chamber with a domed ring of fitted stone blocks, worn flagstone floor, and several arched passages around the walls. Keep the main far arch open and readable while other passage mouths are visibly blocked by rough cave-in rubble, matching the reference arrangement. Use dim amber lantern bounce, brown-gray stone and deliberate late-16-bit pixel clusters at native 240×102. No people, extra exits, props, text, UI or border.

#### z1_squeaky_room.png

- Room: Zork I room 171, Squeaky Room. [Production reference](../z1_squeaky_room.png).
- In-game description:
  > You are in a small room. Strange squeaky sounds may be heard coming from the passage at the north end. You may also escape to the east.

> **Reconstructed ImageGen prompt:** Recreate the Squeaky Room background for Zork I from the production reference: a small, plain stone chamber with a dark north passage straight ahead and one separate east exit through the right wall. Preserve the low rough ceiling, close-set gray-brown masonry, broad level stone floor and the reference's warm pool of lantern light. Keep the two exits clearly distinct and floor-level. Detailed clustered 16-bit pixel art, native 240×102. Do not visualize sound, add a creature, furniture, loose props, additional exits, lettering, UI or border.

#### z1_strange_passage.png

- Room: Zork I room 117, Strange Passage. [Production reference](../z1_strange_passage.png).
- In-game description:
  > This is a long passage. To the west is one entrance. On the east there is an old wooden door, with a large opening in it (about cyclops sized).

> **Saved ImageGen prompt:** BOTTOM RIGHT, inside Zork I's Strange Passage, a tight long rough rock tunnel with a low wide opening, there is a massive broken old first floor plank door beyond, splintered panels around a very large broken Cyclops-sized hole through which the tiny cottage interior has warm low daylight, with old cave rock near the camera. No visible people.

#### hades_inside.png

- Room: Zork I room 13, Land of the Dead. [Production reference](../hades_inside.png).
- In-game description:
  > You have entered the Land of the Living Dead. Thousands of lost souls can be heard weeping and moaning. In the corner are stacked the remains of dozens of previous adventurers less fortunate than yourself. A passage exits to the north.
  > Lying in one corner of the room is a beautifully carved crystal skull. It appears to be grinning at you rather nastily.
- The piled remains and crystal skull are separate game sprites.

> **Reconstructed ImageGen prompt:** Recreate the Land of the Dead background from the production reference as a barren infernal landscape in late-16-bit clustered pixel art, native 240×102. Use a low first-person view across cracked dark stone and ash, with jagged red-lit cavern walls and a distant northbound passage opening at the left. Keep the central path and foreground floor broad and clear for the separate pile-of-remains and crystal-skull sprites. Use deep crimson and ember red in the cavern roof, muted charcoal and violet stone below, with no visible people despite the distant wailing. No bodies, skull, portable objects, writing, UI, border or outside sky.

### Zork I mine prompts

Generated with the built-in ImageGen tool. The ladder sheet supplies two native 240 × 102 plates. The Gas Room has its own 240 × 102 plate. The transparent bracelet is packed into `items/bracelet.png` and `items/frames.json`.

The room descriptions place a rickety downward ladder and a separate upward staircase at Ladder Top, the ladder foot with west and south passages at Ladder Bottom, and stairs plus an eastern tunnel at the Gas Room. The Gas Room lighting is compatible with the brass lantern used in the safe traversal.

## Ladder Top and Ladder Bottom

References `cavern.png`, `z1_shaft.png`, `z1_shaft_bottom.png`.

Create a two-panel production background sheet for Zork I on Game Boy Advance. Two equal ultra-wide images STACKED vertically, exact horizontal seam in the center, NO border, gap, text or UI. Overall canvas about 1.18:1 width to height, each half independently 2.35:1 wide. Important art in rows 10–85 of each 240×102 game crop. Both are connected views of the EXACT SAME mine ladder and shaft. Use reference art for late 16-bit pixel clusters, subdued brown slate, wet amber bounce, cool charcoal seams, worn mine timber, and first-person camera near human eye level. Use a simple NARROW rickety vertical wooden ladder (two dry dark-oak rails and regularly spaced worn pale rungs), never a rope ladder. No visible lamp, person, UI, words, loose objects, signage, or decoration.
TOP PANEL, Ladder Top. Very small rough coal-mine chamber. In the right-hand corner (around x=153 of 240), the one ladder is set down in a square deep shadowed floor opening. Camera from near the entrance looks a little down at the first few rungs just below the visible lip. Both rails continue above the lip just enough to grip them. Leave a clearly distinct short cut-rock staircase leading UP at screen left. Blank walkable near foreground left and near-center so the game can place a dropped item there.
BOTTOM PANEL, Ladder Bottom. Much wider rough mined-out room directly below that same opening. Camera looks toward the base of the exact same narrow ladder on the right, its two matching oak rails and rungs rising into a small dim rectangular opening above, right-center around x=159. Wider dark western passage visible left, low southern side passage at right edge, leave those openings clearly distinct. Ground at the ladder foot is stable and open. Flat clear floor in foreground (especially x 70–145) for a dropped item. Color and stone layers continuations of the first plate. The ladder must be a strong traceable silhouette from bottom to top at actual game resolution.

### Ladder scene story pairings

#### `z1_ladder_top.png`

- Room: Zork I room 16, Ladder Top. [Production reference](../z1_ladder_top.png).
- In-game description:
  > This is a very small room. In the corner is a rickety wooden ladder, leading downward. It might be safe to descend. There is also a staircase leading upward.
- Prompt: the TOP PANEL in the saved [Ladder Top and Ladder Bottom](#ladder-top-and-ladder-bottom) sheet above.

#### `z1_ladder_bottom.png`

- Room: Zork I room 72, Ladder Bottom. [Production reference](../z1_ladder_bottom.png).
- In-game description:
  > This is a rather wide room. On one side is the bottom of a narrow wooden ladder. To the west and the south are passages leaving the room.
- Prompt: the BOTTOM PANEL in the saved [Ladder Top and Ladder Bottom](#ladder-top-and-ladder-bottom) sheet above.

### Grating-room scene states

These five prompts describe the actual exported state images. The saved `other routes` sheet above supplies the underlying clearing and Grating Room compositions, but it calls for a blank grate area; the visible grate, leaf-cover, and opened-aperture details below are reconstructed from the production images.

#### `z1_grate_clearing.png`

- Room: Zork I room 160, Clearing. [Production reference](../z1_grate_clearing.png).
- In-game description:
  > You are in a clearing, with a forest surrounding you on all sides. A path leads south.
  > There is a grating securely fastened into the ground.
- Reconstructed ImageGen prompt:
  > Recreate the Zork I Clearing background from the production reference, native 240×102 first-person 16-bit pixel art. Keep the forest path centered and receding into deep blue-green dusk between dark pine trunks, with low golden ferns at both edges and a broad bare brown-earth foreground. Place one small rectangular iron grid grate flush with the earth at the center of the clearing, clearly closed and secured, with dark square openings and a thick worn frame. No leaf pile covers it. Preserve the reference's centered vanishing point, dense tree silhouettes, muted amber foliage and readable floor. No characters, other props, added paths, text, UI or border.

#### `z1_grate_clearing_leaves.png`

- Room: Zork I room 160, Clearing. [Production reference](../z1_grate_clearing_leaves.png).
- In-game description:
  > You are in a clearing, with a forest surrounding you on all sides. A path leads south.
  > On the ground is a pile of leaves.
- Story transition: disturbing the pile reveals the grating.
- Reconstructed ImageGen prompt:
  > Recreate the covered-grate state of the Zork I Clearing from the production reference, native 240×102 first-person 16-bit pixel art. Preserve the same centered dirt path, deep blue-green pines, dark trunks and low ochre ferns as the uncovered clearing. In the center foreground, put one compact irregular pile of dry brown, ochre and muted gold leaves directly over the ground grate so the metal is completely hidden. Keep the pile small against the open earth and forest scale. No visible grate, other props, characters, extra paths, text, UI or border.

#### `z1_grate_clearing_open.png`

- Room: Zork I room 160, Clearing. [Production reference](../z1_grate_clearing_open.png).
- In-game description:
  > You are in a clearing, with a forest surrounding you on all sides. A path leads south.
  > There is an open grating, descending into darkness.
- Reconstructed ImageGen prompt:
  > Recreate the open-grate state of the Zork I Clearing from the production reference, native 240×102 first-person 16-bit pixel art. Keep the same centered dusk forest path, deep blue-green pines, trunks and low golden ferns. In the center foreground, show a dark square shaft opening in the earth with a thick worn rectangular iron frame; its heavy grid cover has been lifted and rests just beyond the far edge of the opening, visibly ajar. The black opening must read as a descent, not a flat shadow. No leaf pile, people, other props, extra paths, text, UI or border.

#### `z1_grate_cellar.png`

- Room: Zork I room 216, Grating Room. [Production reference](../z1_grate_cellar.png).
- In-game description:
  > You are in a small room near the maze. There are twisty passages in the immediate vicinity.
  > Above you is a grating locked with a skull-and-crossbones lock.
- Reconstructed ImageGen prompt:
  > Recreate the locked Grating Room background for Zork I from the production reference, native 240×102 first-person 16-bit pixel art. Show a low underground chamber of irregular gray-brown stone, with a narrow dark crawlway entering at the right wall and a rough, broken rock ceiling. At the center of the ceiling, install a rectangular iron floor grate viewed from below; its grid is closed and its silhouette is plain as in the reference. Warm amber light grazes the left wall and floor while the right passage stays dark. Preserve the low ceiling and broad foreground floor. No trees visible through the grate, no leaf pile, people, extra exits, props, text, UI or border.

#### `z1_grate_cellar_open.png`

- Room: Zork I room 216, Grating Room. [Production reference](../z1_grate_cellar_open.png).
- In-game description after opening the grating:
  > The grating opens to reveal trees above you.
  > A pile of leaves falls onto your head and to the ground.
- Reconstructed ImageGen prompt:
  > Edit the locked Grating Room background to match the open state in the production reference. Keep the same low irregular stone chamber, right-side crawlway, foreground floor, camera and warm amber wall light. Replace the closed overhead iron grid with a rectangular open ceiling aperture; through it show a small bright view of green forest canopy and daylight directly above. Keep the aperture edges rough and stone-lined, and make the daylight a contained opening rather than a large skylight. The leaves are story sprites and must not be baked into the room background. No grate across the opening, people, extra exits, props, text, UI or border.

### On the Rainbow · `z1_rainbow_top.png`

- Room: Zork I room 202, On the Rainbow. [Production reference](../z1_rainbow_top.png).
- In-game description:
  > You are on top of a rainbow (I bet you never thought you would walk on a rainbow), with a magnificent view of the Falls. The rainbow travels east-west here.
- Reconstructed ImageGen prompt:
  > Recreate `z1_rainbow_top.png` for Zork I as a wide first-person 16-bit pixel-art vista, native 240×102. Match the production reference: a broad white waterfall drops over a distant green cliff into a slate-blue river, with pale mist at the base and a faint natural rainbow curving across the gorge. Dense dark-green forest crowns both sides of the cliffs, with cool blue mountain shapes in the distance and a low edge of foliage framing the near foreground. This is the high east-west rainbow crossing above the Falls; let its pale colored arch read clearly against the mist without adding a bridge, walkway, or character. Keep the waterfall and gorge as the main view, with restrained highlights and chunky readable pixel clusters. No extra structures, props, text, UI or border.

## Gas Room

References `cavern.png`, `z1_maze_skeleton.png`, `z1_shaft_bottom.png`.

- Room: Zork I room 46, Gas Room. [Production reference](../z1_gas_room.png).
- In-game description:
  > This is a small room which smells strongly of coal gas. There is a short climb up some stairs and a narrow tunnel leading east.
  > There is a sapphire-encrusted bracelet here.
- The bracelet is drawn as a separate transparent item sprite; the room prompt leaves its floor position clear.

Produce one location background for the Gas Room in Zork I on GBA. Wide 2.35:1 landscape first-person late 16-bit pixel art, same handheld cluster scale, earthy mine lighting and rock geology as the supplied Zork art. A SMALL cramped coal-mine chamber, narrowing towards a low rough dark crawlway leading EAST visibly to the right and a short flight of rough stone steps leading UP out toward the Smelly Room on the left. One shallow seam of black coal in the middle wall, bits of soot and dull gray-brown mineral rock, a faint desaturated wisp of dusty stale air across the recess that never reads as green magic or a visible toxic cloud. Coal gas here has a smell and is ordinarily invisible. Ambient pale amber lighting as if from a shielded battery lantern outside the frame. Absolutely no torches, open flames, smoke source, characters, skull signs, captions, icons, interface or words. Leave a low patch of clean walkable stone between x~105–175 near rows 70–84 of the 240×102 crop for the game to draw a separate sapphire bracelet. Put all exit mouths, steps, and the reserved floor within the central 75% vertically. Coherent with adjacent caves. Strong readable route shapes, deliberate precise clusters and subtle highlights.

## Sapphire-encrusted bracelet

References `items/chalice.png`, `items/egg.png`, `z1_maze_skeleton.png`.

Draw ONE separate transparent sprite for a sapphire-encrusted bracelet from Zork I, matching matted warm metal and cool restrained highlights of the reference late 16-bit Game Boy Advance pixel-art adventure. Tiny legible 14-pixel game scale. One old jewelled gold band with several blue sapphire settings, dropped on flat dark ground, front shallow downward three-quarter camera view showing soft oval hollow and thin band, small select blue glints. Compact silhouette, floor-level resting pose, warm shadow within its own shape. Use proper alpha around and inside the ring. Absolutely no ground or shadow outside it, no hand, no captions, no other item, no interface.

### Zork I encounter prompts

### Zork I

#### Troll · `assets/encounter-options/imagegen-sprites/troll.png`

- In-game story pairing, Troll Room (room 127): “A nasty-looking troll, brandishing a bloody axe, blocks all passages out of the room.”

> Exactly three frames, in 48×46, 48×46, and 56×26 cells: armed with a chipped iron axe, unarmed with open hands, then down on his side. Same muscular grey-olive troll, angular jaw and leather wrap. Use slightly warmer olive skin and readable midtone planes for contrast with the cool stone. Keep nose and brow consistent as his eyes close.

#### Thief · `assets/encounter-options/imagegen-sprites/thief.png`

- In-game story pairing: the thief is a roaming encounter. His item listing states, “The thief is holding: A stiletto.” The Treasure Room’s static description does not include him.

> **Reconstructed ImageGen prompt:** Create one isolated transparent 48×50 Zork I thief sprite from the production reference. Use the shared human construction and late-16-bit pixel style: a lean, wary adult in a dark charcoal hood and close-fitting travel clothes, with muted olive-gray cloth planes and small warm highlights. Keep the face partly shadowed beneath the hood, the hands visible, and the short stiletto held low in one hand as the story specifies. Full figure, compact readable silhouette, front three-quarter view, feet on one baseline. No room, floor, cast shadow, extra weapon, text, UI or border; genuine transparent alpha.

#### Bat · `assets/encounter-options/imagegen-sprites/bat.png`

- In-game story pairing, Bat Room (room 235): “A large vampire bat, hanging from the ceiling, swoops down at you!”

> One 66×32 flying cave bat, dark smoky plum. Two broad folded-membrane shapes at the shoulders and one small attached body. Aim for two or three large warm and cool planes per wing, with no thin vein clutter or detached claws.

#### Cyclops · `assets/encounter-options/imagegen-sprites/cyclops.png`

- In-game story pairing, Cyclops Room (room 78): “A cyclops, who looks prepared to eat horses (much less mere adventurers), blocks the staircase.”

> Two frames. Left 48×52 awake standing broadly with a single unambiguous central amber eye; right 56×30 the same giant asleep on his side, eye closed and knees bent. Same head size, heavy brow, skin and tan leather wrap. Large flesh clusters and muted shapes with human-lineup face construction adapted to one eye.

#### Ghosts · `assets/encounter-options/imagegen-sprites/ghosts.png`

- In-game story pairing, Entrance to Hades (room 38): “The way through the gate is barred by evil spirits, who jeer at your attempts to pass.”

> One 76×48 encounter cell with two distinct ragged dungeon spirits on a shared line, separated by a visible gap. Each is a clean cloak-like silhouette with two or three pale smoky blue-green value planes and ragged hems. Use a dark hood recess and tiny intentional eye shadows. Bodies have fully readable silhouettes, with no smoky aura, extra wisps, or unrelated floating fragments.

### Ceiling-hanging bat

- In-game story pairing: the Bat Room description says the vampire bat hangs from the ceiling and swoops down at the player; the garlic response uses this upside-down pose.

> Edit this approved Zork cave bat design into exactly one upside-down full-body pixel sprite. In the game the vampire bat hangs by its two hind claws from the ceiling in a corner, with mostly folded smoky-plum wings, and comically holds its nose at the smell of garlic. Body and head hang down from the claws, ears toward the floor, tucked wings still recognizable and joined to the shoulders. One small wing thumb near the snout is enough to convey the gesture, keep it anatomically coherent. Preserve the tan fur, smoky plum membrane colors, big ears, simple light/shadow clusters and same crisp 16-bit adventure game style. The final body will be about 20–26 pixels high at GBA resolution. Real transparent alpha, no ceiling or rock pixels, no text, one bat only.

### Zork I sprite audit prompt

## Nasty knife · `knife_nasty.png`

> Use case: illustration-story. Asset type: one isolated Zork I portable knife sprite. Draw one short nasty-looking old knife lying almost horizontal, silver-blue steel blade pointing left, dark worn brown wrapped grip to the right, small plain guard, a subtly nicked edge and a blackened blunt spine so it looks menacing and used. It is NOT rusty: no orange rust, no blood, no jewels. Slight downward three-quarter view, flat resting pose. Match detailed late-16-bit adventure pixel art with deliberate chunky clusters, warm upper-left highlights, cool muted shadows, colored metal edges, very little black outline. Readable at about 22 by 8 native pixels; fill most of the wide image. Real transparent alpha. One knife only. No hand, sheath, floor, projected shadow, glow, background, text, UI, or border.

### Zork I item prompt sheets

The following prompt bodies are copied from the Zork I follow-up art record and paired with the object lines in the crosswalk above.

#### Shared Zork I item-sheet direction

Create one horizontal strip of FIVE separate small transparent sprite cutouts for Zork I on Game Boy Advance. Late 16-bit first-person adventure style, warm gray shadows, muted slate, upper-left warm light, grouped deliberate pixels and precise readable silhouettes at tiny screen scale of about 7 to 48 px across. Camera looks slightly down from the front in three-quarter perspective, every sprite can be staged as a native overlay. Equal-width cells in one left-to-right line with large fully transparent gutters. Authentic transparent alpha. No floor, characters, background, screen UI, panels, lettering, typography or cast shadows outside the objects.

#### Marine sheet

Style references: `dam.png`, `aragain_falls.png`.

1. Small folded pile of tan-gray rubberized cloth, origami-like creases and tiny bronze valve sticking out of one side, visibly a compact deflated boat, low lying silhouette.
2. The same boat inflated into a low oval two-ended old flexible tan-gray rubberized boat, beige rounded tube and inside wooden slats, diagonal runs left back to right front. Slightly worn muted tan, simple opaque black water-dark interior, no flag or oars, clearly not a rigid modern powerboat.
3. Same boat deflated and collapsed from a puncture, same warm tan worn material and floor angle and a little hole in one sagging edge.
4. One small red fabric-coated navigational buoy, oval flared shape and dark attachment near the top, red with faded pale ring, no lettering, upright half-submerged profile so the lower part of the silhouette is softly level.
5. One plain broad iron-bladed shovel, weathered brown wood grip, laid low horizontally on a solid surface with stone-gray blade at left.

#### Upstairs sheet

Style references: `living.png`, `forest.png`, `cavern.png`.

1. One small bird's nest only, angled slightly down into a coil of dark warm twig and straw, bowl empty and deep dark amber, chunky readable natural texture.
2. One loosely coiled brown hemp rope with two readable thicker overlapping loops and a loose end, laid horizontally on old wood, unadorned.
3. One short nasty old steel knife, visibly worn triangular blade and dark leathery grip. Angle lies horizontally on a table, blade light slate steel not reflective polished chrome.
4. One complete ancient human skeleton gently slumped at the foot of a cave wall, all connected anatomically, mostly pelvis, dangling legs and ribcage, tarnished pale bone and dark sienna occlusion, seated low and compact, no weapon, props or gore.
5. One small dark brown battered leather drawstring bag of old coins. One highlight on a visible bronze coin just inside its mouth, low soft silhouette, no lettering.

#### Ritual sheet

Style references: `egyptian.png`, `hades.png`, `engravings.png`.

1. One ceremonial Egyptian sceptre with low horizontal tapered gold shaft and tiny colored enamel at flared end, readable metal sheen, blade-like point at one end. Lies almost horizontal and low to fit inside the coffin sprite.
2. One joined pair of short worn beige ritual candles with dark wicks, small melted pool inside a dark stubby holder, UNLIT, front angle.
3. EXACT same pair of beige candles in same holder, same width and size, LIT with one small amber flame over each wick and no stray glow. Render whole pair.
4. One small red-hot brass bell tipped on its side, readable small curved dark bronze brim, hot reddish copper body, selective warm bright near-white edge but no smoke.
5. One thick old black prayer book laid shut, worn slate-black leather binding, faint dark-red spine and muted parchment pages exposed at right edge, no symbol or lettering.

#### Controls sheet

Style references: `dam.png`, `hall.png`.

1. One tiny straight-sided hand held bicycle-style air pump, worn golden brown and brass tube with a dark plunger T handle, horizontal on surface.
2. One heavy short tarnished steel open-end wrench with one hole near the grip, lying diagonal, no other tools.
3. One small old brass and wood screwdriver with compact handle and bright gleam on slender shaft, placed horizontal.
4. One old flattened metal toothpaste-style tube with a folded base and dark cap, lies on its side, off-white and tarnished blue, no writing.
5. One closed small visitor guidebook with dusty pale teal cover, thin ochre page edge and two faded broad unreadable stripes on it. Lies flat, antique paper.

#### Shaft sheet

Style references: `cavern.png`, `forest.png`.

1. One sturdy round wicker mining basket with dark empty open top, low wall and two little metal hanger tabs, suspended by the scene later, view slightly into the basket and wide, warm brass highlight on edges. No chains.
2. One one-piece rectangular antique iron bar grate in a weathered frame, read as a horizontal cover viewed slightly down obliquely, square grid with open black spaces between. Chunky discrete struts not a fine texture. No surrounds or soil.
3. Cover for the same iron grate seen upward and swung open vertically, tilted slightly backwards. Same rectangular size and iron, holes open transparent, pale green daylight glances on top edge.
4. One small low pile of dead dark umber, ochre and weathered yellow leaves, looks naturally collected on the clearing floor. Only leaves, contained silhouette.
5. One forgotten rectangular treasure trunk, dark ochre-brown riveted wood and clear cameo of a few jewels near a separated lid gap. Long mud-smeared sides. Simple closed-looking horizontal floor profile.

#### Ritual book, broken egg, hanging rope, boat label, and tool chests sheet

Create one horizontal strip of FIVE isolated small transparent game sprites in a row for Zork I, Game Boy Advance. Adjacent cells with very broad gutters, same approximate scale across. Style is tight warm shaded late 16-bit fantasy adventure pixel art matching the supplied reference, clear readable chunky 8–28-pixel silhouettes, real transparent alpha. No floors, cast shadows, writing or text. Left to right: (1) one very large open black leather ritual book, viewed at a shallow angle almost horizontal such that both yellow ivory pages are visible, has understated short dark illegible abstract strokes that read as writing but no lettering, rectangular book exterior; (2) one broken jewel-encrusted golden egg in two touching shell halves, studded burgundy red and small sapphire enamel, lying open and cracked, show dark interior with tiny bent-gold gear; (3) one long slender vertical hanging hemp rope with two tightly tied little loops around an unseen narrow rail at its top, slightly tapered shape, parallel fibers in few muted ochre pixels, no rail; (4) one small folded rectangular tan yellowed boat instruction card, lying low, narrow brown edge, no writing; (5) low open pile of two squat rusted dark steel tool chests with hinges and aged brown metal latches, simple group in museum maintenance room, no tools visible.

#### Coffin states

TWO transparent game sprite cutouts side by side, wide clear alpha gutter. Draw a solid-gold Egyptian sarcophagus for the exact raised flat wide stone plinth in the attached 16-bit Zork I Egyptian Room. Treat the plinth as the perspective guide only, keep any floor and plinth OUT of the output. Camera square to the carved wall, very shallow downward look. Crucial axis: both the long front edge of the coffin and its long top run perfectly HORIZONTALLY left-to-right, parallel to the long front edge of the tan plinth behind it in the reference. No diagonal tilt of the coffin axis, no foreshortened one-point three-quarter view, no feet under it. A slim low, solid ancient gold anthropoid coffin, head relief at LEFT, feet at RIGHT; burnished dull gold with selective blue enamel and detailed hand-clustered warm brown pixel shading. LEFT sprite is it closed, the face is on top in shallow perspective. RIGHT sprite is the same identical lower box and footprint, lid opened on its far long hinge toward the back wall with the opening dark and visibly empty, lid rim and base stay level and completely horizontal. The empty trough mouth is wide enough for a separate very small horizontal sceptre in the game. Texture must read within 65 render pixels wide. Authentic transparent RGBA around and between both cutouts. No background, floors, writing, shadow outside silhouettes, stands, character, or UI.

#### Reconstructed new-props atlas

- Story pairing: the sixteen-cell atlas supplies the Map, clockwork Canary and BrokenCanary, JadeIdol, Painting, Emerald, Scarab, Bauble, Viscous material, Slag, Diamond, PlatinumBar, Garlic, Stiletto, and Water cells used by the trilogy. The Valuables cell is used by Zork III.
- Production reference: [source atlas](../items/new_props_source.png), reduced output strip [`new_props.png`](../items/new_props.png), and cell bounds in [`frames.json`](../items/frames.json).
- Example exact game lines paired to cells: “There is an exquisite jade figurine here”; “There is a golden clockwork canary nestled in the egg”; “on the far wall is a painting of unparalleled beauty”; and “A clove of garlic.” The remaining cells use their story object labels; no extra prose is invented.

> **Reconstructed ImageGen prompt:** Recreate the `new_props` source atlas from the production reference as one transparent 4×4 sheet of sixteen isolated fantasy-adventure objects. Use the same warm, detailed, softly shaded treasure-art style and upper-left highlights as the existing atlas, with consistent small three-quarter poses that remain distinct when reduced to about 11–20 native pixels. Arrange objects left-to-right, top-to-bottom: (1) an open parchment map with faded blue-green land shapes and one red X, no readable labels; (2) a compact golden clockwork canary with ruby eye and small visible gears; (3) the same canary broken down, with a loose gear and detached pieces kept close to its silhouette; (4) a small green jade figurine of a seated person; (5) a framed landscape painting in an ornate old-gold frame; (6) a single large vivid emerald; (7) an Egyptian scarab ornament with jewel accents; (8) a small round engraved brass bauble; (9) a low irregular translucent gray-green lump of viscous material; (10) a sharp purple vitreous slag shard; (11) one clear faceted diamond; (12) a short rectangular platinum bar; (13) one whole garlic clove; (14) one narrow old stiletto dagger with a dark grip; (15) one small irregular puddle of water; (16) a low heap of mixed coins and jewels for Zork III. Keep generous transparent gutters, no cell lines, no background, no labels, no text, no cast shadows outside each object, and no added objects. Preserve real transparent alpha. These are reconstructions from the checked-in art; the historical atlas-generation prompt was not found.

#### Pile of remains · `pile_bodies.png`

- Story pairing: Entrance to Hades describes “a pile of mangled bodies in one corner”; the Land of the Dead describes the remains of dozens of previous adventurers stacked in a corner.

> **Reconstructed ImageGen prompt:** Recreate the small Zork I pile-of-remains sprite from the production reference as one compact transparent cutout. Show a low, tangled heap of several old adventurers' bodies and worn clothing, with muted umber, brown-gray and faded flesh tones, readable overlapping heads and limbs, and no exposed gore. Keep the wide horizontal silhouette recognizable at 64×28 native pixels with deliberate late-16-bit clusters and warm upper-left light. One pile only. No floor, walls, individual standing figure, weapons, readable text, cast shadow, backdrop or UI; genuine transparent alpha.

#### Rusty key · `rusty_key.png`

- Story pairing: the story calls this the rusty key; it is the key used with the skull-and-crossbones lock above the maze.

> **Reconstructed ImageGen prompt:** Recreate the Zork I rusty key sprite from the production reference. Draw one small old iron key with a simple round bow, narrow shaft and a single-toothed bit, dark steel-gray metal with restrained orange-brown rust and a few cool edge highlights. Lay it diagonally in a shallow downward three-quarter view, with a compact clear silhouette readable at its native game size. Match late-16-bit clustered adventure-game pixels. No lock, ring of keys, hand, floor, cast shadow, backdrop, lettering, UI or border; real transparent alpha.

#### Old rusty knife · `knife.png`

- Story pairing: Maze: “Beside the skeleton is a rusty knife.” This is the old rusty knife, distinct from the Attic's nasty knife.

> **Reconstructed ImageGen prompt:** Recreate the small old rusty knife sprite from the production reference. Draw one plain short iron knife resting almost horizontally, with a pointed gray steel blade dulled and mottled by brown rust, a simple dark worn grip and a compact guard. Keep its silhouette low and readable at the native sprite size, with deliberate late-16-bit pixel clusters and modest warm upper-left light. It should look older and rustier than the separate Nasty Knife sprite, with no blood or jewels. No hand, sheath, floor, cast shadow, backdrop, text, UI or border; real transparent alpha.

Shared item-sheet prompt text is copied into shared.md; it is part of this trilogy-wide prompt set.

### Derived scenery with no ImageGen prompt

#### `z1_maze_dead_end.png`

- Rooms: Zork I 141, 143, 147, and 153.
- In-game story pairing: “You have come to a dead end in the maze.”
- Derived from `z1_maze.png`, not generated: the three passage openings are filled with rock copied from the source image at native scale. The skeleton maze room (218) continues to use `z1_maze.png`, with the skeleton, knife, key, and bag as separate sprites. The earlier off-style `z1_maze_skeleton.png` is archived under `docs/art-history/encounter-options/retired-backgrounds/`.

## Room sprite overlays

### Attic stair railing · `assets/items/attic_railing.png`

- Story pairing, Attic (room 187):
  > This is the attic. The only exit is a stairway leading down.
- The railing is a separate 42×25 transparent sprite placed over the room background; it is not a portable item.

> **Reconstructed ImageGen prompt:** Recreate the small Zork I attic stair railing from the production reference as one isolated transparent 42×25 pixel sprite. Show a short dark, aged wooden guard rail seen in perspective along the stair opening: a thick slanted top rail, compact upright balusters, and a lower rail, with the near end slightly wider than the far end. Use warm brown wood, dark creases between the posts, restrained amber highlights, and deliberate late-16-bit pixel clusters. Keep the railing silhouette legible at native size. No stairs, attic floor, wall, rope, person, cast shadow, text, UI or border; genuine transparent alpha.
