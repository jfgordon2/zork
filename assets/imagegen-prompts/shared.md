# Shared ImageGen prompt text

This file contains the canonical prompt text reused across the trilogy and grouped item-sheet prompts. Per-game files contain game-specific scenes, items, and character poses.

## Reusable background prompts

## Cavern · `cavern.png`

> Use case: illustration-story. Wide first-person 16-bit pixel art background for fantasy dungeon adventure on Game Boy Advance. View down an uneven rocky cavern and passage with stalactites, a low split between rocks, and a few wet stone highlights, as seen by the light of a carried lamp outside the frame. Rich subdued earthy emerald and moss grays, burnt amber under-light, near black depth. Readable chunky pixel clusters at an ultrawide 240 by 80 crop. Natural rock geometry, no furniture, no visible light source, focal shapes in middle horizontal band. No UI, lettering, people, or border.

## Underground water · `water.png`

> Use case: illustration-story. First-person game background, atmospheric old-school 16-bit clustered pixel-art for Game Boy Advance. Deep underground lake or slow river with cavern arch and reflected cold green-blue light, black indigo passages, a narrow damp ledge seen from ankle height, hints of amber from the player's offscreen lantern. Quiet with large legible stone and water silhouettes, center band composed for an ultrawide 240x80 crop. No figures, writing, UI, borders, signage, boats or props. Fill the frame.

## Stone passage · `hall.png`

> Use case: illustration-story. 16-bit clustered pixel-art game environment background, handheld fantasy adventure. Deep below a ruined ancient kingdom, a generic worked-stone passage with heavy amber-gray arches, bottle-green masonry, and worn flagstones fading to darkness. A side recess hints at more chambers. A lantern carried offscreen casts low rust-colored bounce light, no visible light source. Strong readable shape at 240 by 80 cropped through the center band, subtle old-school game palette, detailed but no fine noise. No characters, writing, labels, border, statues, or UI.

## Forest · `forest.png`

> Use case: illustration-story. First-person game environment for a 16-bit handheld fantasy adventure, 3:2 landscape composed for ultrawide 240x80 center crop. A narrow dirt trail lined by giant pines, wind-bent hemlocks and dim golden ferns in a dense forest at late dusk. Forest depths in near-black spruce, olive, bronze and layered blue-gray twilight. The path disappears among branches. Carefully clustered old-school 16-bit pixels, big legible silhouettes. No buildings, people, letters, borders or user interface.

## Shared encounter prompts

## Human character model

Give every human the same drawing rules. Age, build, complexion, hairstyle, posture, and costume distinguish individuals. Keep the head and hand sizes, camera angle, light direction, and number of shading values consistent.

Use this shared prompt with the character's directions below.

> Draw 2D 16-bit adventure-game pixel sprites for the human cast of a first-person GBA dark-fantasy game. Follow one construction and rendering model for every person. The attached game room is a reference for amber key light from the upper left, cool slate shadows, and muted material colors. Export isolated full-body figures on genuine transparent RGBA.
>
> Use a 48 × 50 logical pixel cell for a typical standing adult. Allow around 44–47 pixels from sole to crown, about 6 heads tall with a roughly 7–8-pixel chin-to-crown head, ignoring hats and hair volume. Hands are about 3–4 pixels across. Use a front three-quarter view at eye level, body turned slightly toward screen right, face looking back toward the player. Keep feet on one baseline, fully visible, and avoid foreshortening. Characters may be slight or sturdy or have different features and complexions, while the head and hand scale and drawing technique stay consistent.
>
> Draw the face as a clear head silhouette with just three connected skin-tone groups: midtone, upper-left forehead and nose light, cool shadow along the far cheek and under the chin. Place a small, dark eye cluster on the near side and a single shaded far eye if visible. Put the nose in the boundary between those value planes and use a single short connected seam for a mouth only when it reads. No white eyeballs, stray cheek dots, crosshatch, or marks floating on the face. Group hair and beards into solid readable masses with a shade plane.
>
> Use a limited palette per material, typically three flat values with a fourth only for a small highlight. Long uninterrupted light and dark clusters should define folds and planes. Give hems and outer edges a darker version of the material's own color. Keep the same shadow depth, colored edge treatment, pixel grid, and level of detail for skin, wool and leather across figures. Use crisp pixel steps, no airbrush, no black contours, no gradients, no dithering, and no fine surface speckling. Age, clothing, posture, features, and one prominent prop can identify the individual. Retain visible hands when possible. Keep all boots on the same baseline.

When generating more characters, attach the human lineup as the reference for figure construction and pixel handling. Use room art to cue the palette and lighting. Keep the head, hands, and costume landmarks at the standing scale when drawing a shorter seated or kneeling frame. On a concealed face, let the hood carry the value shapes. Check every face and hand at native size, alongside the others, before reviewing them in their rooms. [Human style reference](../../docs/art-history/encounter-options/imagegen-human-lineup.png) · [Study in the game rooms](../../docs/art-history/encounter-options/imagegen-humans.png)

### Common prompt for all encounters

> Draw a new encounter sprite sheet for a first-person GBA adaptation of Zork. The FIRST attached image is the approved visual style: look at the large grouped planes, thin colored edges, and clean decisive features on those three figures. Use EXACTLY that pixel-art technique. The SECOND image is the subject design, which supplies the creature or person, props, palette family, and existing poses. Draw only the subject of the second image, completely isolated, applying exactly the pixel scale and rendering conventions of the first. Maintain the second image's identity, pose scale, number of poses, and recognizable geometry.
>
> One art direction across the cast: hand-clustered 16-bit pixel art. Build the silhouette from a few readable shapes and each material from three broad flat value groups, with a small fourth highlight only when useful. Warm muted amber on top and left; compact cool plum or slate shadow below and on the far side. Edges are darker local colors, with darkest pixels reserved for crevices and contact. One shared crisp square pixel pitch, with meaningful orthogonal and diagonal pixel steps even if delivered enlarged. No black outline, airbrushed gradients, noise, individual fur strands, dithering, or photorealistic detailing. A detail should still read when fitted to its logical sprite box. Keep all anatomy attached at real joints. Render a grounded eye-level view, with the playable character in front of the subject. Use genuine transparent alpha with ample outer padding and wide clear gutters. No labels, frames, cast shadows, floor art, terrain, scenery, or props beyond those specified. Keep every whole sprite inside its cell. In multi-pose sheets, maintain one body scale; each frame is separate, ordered left to right.

### Human face and proportions

> Match the human model precisely: roughly 6 heads tall when standing, a 7–8 pixel head at standard standing height and 3–4 pixel hands. Use three connected skin-tone planes for forehead/nose light, midtone, and far cheek/chin shadow. Use one compact dark near-eye cluster and just one far-eye shape if visible. No cheek speckles, heavy black faces, giant eyes, or skin outlines; model hair and beards in solid masses. Variation comes from age, build and costume.

### Gnome face

> Use the human lineup's face construction (three connected skin planes, compact dark eye cluster, solid shapes for hair and beard) and shared colors, with the subject's shorter adult proportions and distinct clothes.

## Shared item-sheet prompt and grouped sheets

The grouped sheets include both reused and game-specific objects; each game file identifies its relevant prompts.

## Shared prompt

Make exactly one horizontal sprite sheet for the first-person GBA Zork trilogy. Treat the attached art as the pixel style reference. Sharp 16-bit adventure-game pixels, deliberately grouped planes, warm light from upper left and muted slate/plum shadows, colored material edges, minimal small highlights. Eye level camera with a slight downward look at the objects, 3/4 perspective. Bottoms of the objects sit on a flat surface when composited later. Fully isolate the objects, no projected shadows, floor, hands, lettering, frames, labels or UI, real transparent RGBA. Render exactly the objects listed, once each, in LEFT-TO-RIGHT order in a single horizontal row. Use clearly separated equal-width cells with broad fully transparent gutters. Use a 20–40 pixel logical scale per piece with crisp deliberate pixels even if output is delivered enlarged.

### Lantern and tools

Style reference `docs/art-history/encounter-options/imagegen-human-lineup.png`

1. unlit compact battery-powered brass lantern, thick handle loop over glass cylinder, dark glass, base plated metal
2. the exact same lantern in the same stance and size, glowing warm amber inside its chamber, glow held inside glass
3. one slender elvish steel sword with decorative leaf-shaped crossguard, an old grip, laid almost sideways diagonally across a supporting plane, blade points right from a horizontal-ish silhouette
4. one rough old axe with bloody steel crescent head, worn brown haft, resting diagonally low on a surface
5. one short red-brown folded paper matchbook with worn cream top stripe and a thin striking strip, flat, compact

### Treasures

Style reference `assets/treasure_room.png`

1. the solid gold Egyptian royal coffin of Ramses II, lifesize sarcophagus, laid flat at shallow three-quarter perspective so it reads as low and horizontal, dignified old gold pharaoh-shaped lid and indigo stripes
2. the identical low gold sarcophagus exact same orientation and scale with the lid open off to rear side, visible dark inner cavity
3. one ancient SILVER chalice with fine engraved rings around the silver bowl, short bright stem, flat foot, readable highlights
4. one near-horizontal Poseidon crystal trident with three separate blue-white clear crystalline prongs and long tapered shaft
5. one low dark old heavy pot overflowing with distinct gold coins, flat base, no glitter outside its shape

### Tabletop items

Style reference `assets/gazebo.png`

1. one white glazed china teapot with a muted blue floral band, low round belly, lid, curved handle and short spout
2. one folded discolored broadsheet newspaper lying flat, gray-beige folded corner and charcoal ink columns, illegible
3. one single off-cream leaflet lying flat, uneven fold across its middle and several restrained charcoal ink lines
4. one whole tiny round tea cake sitting flat, cream frosting and icing marks on top in green tint, one visible layer of golden cake with no plate, icing marks miniature and simple; this base gets recolored into four puzzle variants
5. one small irregular piece of tan waybread with a lightly browned crust and a pale flour crumb, resting flat

### Workshop implements

Style reference `assets/workroom.png`

1. one round clear glass-crystal sphere sitting on a surface, dark silver transparent volume, minimal compact highlights; base to make red blue clear and black variants
2. one short heavy bare receptacle stand in dark antiqued metal and brass, simple circular cup at top to nest a ball and squat foot
3. one differently shaped black glassy obsidian stand with angular cup, squat and faceted, no contents
4. one crooked old slender wooden magic wand with brass and pale tip, resting almost horizontal on stone, no aura
5. one single delicate old gold key with small filigree bow, thin shaft and single clearly shaped bit, diagonal and resting flat

### Cliff and museum

Style reference `assets/cliff_ledge.png`

1. one large worn dark plank chest with a low arched lid, iron corner bands and large central metal lock. closed
2. the exact same chest in matching three-quarter view and same size, lid raised revealing the dark hollow, same corner bands and clasp
3. one blue slate hooded cloak discarded in a low heap of thick fabric, softly folded, hood opening visible in the pile, natural gravity
4. one tiny upright glass vial with narrow neck and small stopper, containing a few colorless drops and using blue-white glass edge highlights
5. one large shiny golden antique time machine made for a human to sit in, visibly an open single seat and low console in front with single large button and one dial and a small three-aperture display, clean old brass and gold panels, readable three-quarter profile; no cube casing, no wheels, no jets

### Mailbox

Style reference `assets/west.png`

1. one small rural grey-green metal mailbox mounted on a single weathered wooden post, door SHUT, simple matching top curve and red latch; keep the whole post visible down to the foot
2. the exact same posted mailbox with front door HINGED OPEN dropping forward, the inside visible and empty, same box size same post and same viewpoint. The inside must look dark and open

### Curios

Style reference `assets/treasure_room.png`

1. a small jewel-encrusted egg in delicate gold filigree with jewel facets visible in the shell, upright
2. one clear icy carved crystal skull with readable eye sockets and grin
3. one small wrought gold dragon statuette, elegant curling tail and folded wings, sits on own low gold base
4. one sturdy tarnished brass handbell with a small wooden handle at the top
5. one flat carefully stacked pile of old dull-valued pale brown paper currency notes with subtle successive edges and decorative printed borders, no readable numbers

### Shared standalone item prompts

These bodies include copied item prompts and a reconstructed Water sprite prompt shared across the Zork trilogy.

#### Water sprite

Reconstructed from the Water cell in `items/new_props.png`. The Zork I, II, and III catalogs pair it with each game's room description.

> Create one isolated transparent sprite for a small quantity of Water, matching the production reference's shallow blue puddle shape from `new_props.png`. Use a low, irregular rounded pool with a pale cyan upper highlight and deeper blue-gray underside; keep it compact and legible at 17×8 native pixels. Deliberate late-16-bit pixel clusters. No bottle, container, hand, floor, cast shadow, backdrop, text, UI or border; genuine transparent alpha.

#### White book

> Use case: illustration-story. ONE transparent-background game item sprite for the established Zork II Game Boy Advance adventure. Match the attached detailed late 16-bit pixel item style: compact clear silhouette, purposeful pixel clusters, colored material shading, restrained warm highlights, NO thick black outlines. A shallow downward three-quarter camera compatible with items resting on a dungeon floor. The game will reduce this image to the specified small native pixel bounds, so emphasize readable material and shape, not tiny photographic texture. True transparent alpha around and through openings. No surrounding floor, backdrop, external cast shadow, hands, labels, UI or other items. An old book with a plain WHITE binding, CLOSED, laid flat at shallow three-quarter angle. Aged ivory-white cover with muted gray edge, cream pages, no title or words.

#### Broken lantern

> Use case: illustration-story. ONE transparent-background game item sprite for the established Zork II Game Boy Advance adventure. Match the attached detailed late 16-bit pixel item style: compact clear silhouette, purposeful pixel clusters, colored material shading, restrained warm highlights, NO thick black outlines. A shallow downward three-quarter camera compatible with items resting on a dungeon floor. The game will reduce this image to the specified small native pixel bounds, so emphasize readable material and shape, not tiny photographic texture. True transparent alpha around and through openings. No surrounding floor, backdrop, external cast shadow, hands, labels, UI or other items. A BROKEN BRASS LANTERN lying on its side. Same old upright brass Zork lamp body and loop handle, now bent and visibly crushed, cracked gray glass, no flame or glow. No separate shards or debris outside the compact sprite.

#### Green note

> Use case: illustration-story. ONE transparent-background game item sprite for the established Zork II Game Boy Advance adventure. Match the attached detailed late 16-bit pixel item style: compact clear silhouette, purposeful pixel clusters, colored material shading, restrained warm highlights, NO thick black outlines. A shallow downward three-quarter camera compatible with items resting on a dungeon floor. The game will reduce this image to the specified small native pixel bounds, so emphasize readable material and shape, not tiny photographic texture. True transparent alpha around and through openings. No surrounding floor, backdrop, external cast shadow, hands, labels, UI or other items. A small folded GREEN PIECE OF PAPER with a few dark unreadable printed line marks, worn creased pale sage-green paper, lying flat on the floor. No readable words or logo.

#### Grue repellent

> Use case: illustration-story. ONE transparent-background game item sprite for the established Zork II Game Boy Advance adventure. Match the attached detailed late 16-bit pixel item style: compact clear silhouette, purposeful pixel clusters, colored material shading, restrained warm highlights, NO thick black outlines. A shallow downward three-quarter camera compatible with items resting on a dungeon floor. The game will reduce this image to the specified small native pixel bounds, so emphasize readable material and shape, not tiny photographic texture. True transparent alpha around and through openings. No surrounding floor, backdrop, external cast shadow, hands, labels, UI or other items. A small old-fashioned metal SPRAY CAN of Frobozz Magic GRUE REPELLENT. Slender dull green-gray cylinder, plain muted cream band, simple small dark nozzle and cap. No readable label, no modern logo or poison symbol. Upright resting on its flat base.

#### Royal sceptre

> One ceremonial Egyptian sceptre with low horizontal tapered gold shaft and tiny colored enamel at flared end, readable metal sheen, blade-like point at one end. Lies almost horizontal and low to fit inside the coffin sprite.

## Fixtures and long items

Produce exactly one row of FIVE separate transparent game sprites in the left-to-right order below. Use attached weathered masonry as a style and light reference for chunky 16-bit GBA pixel art. One item each, broad empty gutters, crisp colored edges, ambient warm upper-left highlights and cool shadows, no projected shadows, no scenery, page fill, text or game UI.
1. Large dull bronze-gray HEXAGONAL steel bolt head with a washer under it, seen at a slight angle, short physically mounted profile for a dam's control panel. Use a clean metallic bevel and dark middle.
2. A tall massive upright menhir, ancient gray-green roughly hewn upright granite slab, roughly rectangular broad face, pores in rock in hand-clustered pixels, a shallow blank indent in the middle, darker side bevel and stable bottom, no lettering.
3. A separate low horizontally fallen rendition of that exact same megalith, same stone, a long slate face and angular edges, resting on its long side.
4. One ordinary slender worn hardwood walking STAFF, clean dark wood grain with two primitive color planes, blunt rough ends, laid nearly sideways low on a surface.
5. One handheld antique wooden torch with dark wrapped head and a compact warm orange flame directly at the head, no glow outside the flame, a diagonal shaft suitable for lying flat.
Actual transparent background.

## Household items and the embedded sword

Standalone transparent sprite sheet for a handheld adventure in late 16-bit pixel art. Horizontal strip of five isolated cutouts on one floor plane, with wide transparent gaps. Native GBA view reference: detailed stone, warm lantern lighting, dark copper, soft colored shadows, clear pixel clusters, restrained edges, front three-quarter fixed camera at a slight downward tilt, consistent with a classic 1990s pixel-art adventure. The small art must read at 12-34 actual game pixels. No text, captions, panels, UI, background, subdivisions, characters, and no cast shadows outside the silhouettes. Draw from left to right: (1) at the Junction in Zork III, a wide rough squat slab-like gray-brown boulder, with one old silver Elvish sword embedded almost vertically in the top with its compact brass crossguard and leather grip above the rock; the entire rock and embedded weapon form ONE cutout, sword visible in silhouette, no pedestal; (2) a round dry glass bottle with short neck and small cork, with faint blue water visible through its bottom half; (3) the same glass bottle empty, identical silhouette and cork; (4) a tied, elongated brown lunch sack of worn paper with folded creases, long and low on a table; (5) one tiny closed antique bronze oil lamp, shaped like an elongated teardrop with a pointed spout to its left and curved handle on the right, grounded in three-quarter view. Every cutout should have visible deliberate chunky pixels rather than high-res random texture. Keep all five art silhouettes fully separated and genuinely transparent.

## Rock after the sword is removed

Create one isolated transparent PNG sprite based on the FIRST cutout (the chunky gray-brown boulder with an Elvish sword) in the supplied sheet. Preserve the rock's same flattened irregular silhouette, footprint, broad warm gray top, sunken dark left facets, mottled gray-brown clefts, late 16-bit pixel clusters, and lighting from the upper left. Remove the sword completely, leaving an unobtrusive narrow dark indentation where it was embedded. Draw very nearly the same boulder in the same angle and proportions, as a before/after state on the GBA. The rock alone, centered, nothing else from the source sheet. No floor, text, drop shadow, UI, or backdrop. Real transparent alpha.


## Revised time machine

Style references `assets/jewel_room.png` and `docs/art-history/encounter-options/imagegen-human-lineup.png`. This pose is used through the museum route.

Standalone transparent sprite of Zork III's movable golden time machine for the supplied museum room in a 16-bit fantasy adventure. Follow the described object literally: relatively large surprisingly shiny gold machine, a low open mechanical seat with a simple dark plum cushion, and a distinct squat instrument console directly in FRONT of the seat with one red button, one dark round dial and one recessed small three-digit amber display. This is museum technology built to be pushed as one unit. The seat and console sit together on a compact broad low chassis with two dark-bronze feet or short rollers on the same ground plane. No circular hoop, canopy, throne back, scrolling filigree, central arch, hanging parts or tall outline. Show the front and side, with the console at front-left, the viewer looking slightly down matching the foreground stone floor perspective in the supplied image. The seat has a believable room-facing entry on its nearest side and is visibly accessible. Main forms in warm bronze, tarnished shaded gold and selective bright warm pale gold, colored edges and no hard black outline. Few deliberate large pixel clusters that will survive downscaling to around 45x32 game pixels. No prop except the golden machine, no shine outside the silhouette, no visible readable letters, no floor or cast shadow. Real transparent background.

## Cellar chute

[cellar_chute.png](../items/cellar_chute.png) is a 48×34 transparent sprite generated with built-in ImageGen. Its original references were [Slide Room](../z1_slide_room.png) for the chute material and [Cellar](../z1_cellar_hatch.png) for lighting and perspective.

> Create ONE isolated transparent-background GBA scenery sprite for the bottom end of the steep metal chute. Reference 1 establishes the SAME chute: dark worn smooth gunmetal with a continuous shallow trough and narrow curved raised edges, no rungs. Reference 2 is ONLY the target room palette and perspective: damp dim green-brown cellar. In the cellar west alcove, the chute disappears upward into deep shadow toward screen upper left, sweeps down toward camera/right, and its broad lower lip lands flush on the stone floor. End view from below, rounded curved trough with believable thickness and strong recognisable shape. Tight near-square sprite silhouette, late 16-bit clustered pixel art with muted green-gray highlights and dark bronze-grey underside, readable after resizing to around 48 by 42 actual pixels. Make entire object visible on real transparent background, no stone, no room, no stairs, no ground or cast shadow outside the silhouette, no text. It should feel like a worn metal slide integrated into an old dungeon rather than a clean geometric ramp.

Controller replay verified **Down** from Zork I Slide Room (31) to Cellar (33). The Cellar description puts the foot of the steep, unclimbable metal ramp on the west side. Both lit hatch states use the same sprite and anchor. The darkness checkpoint hides it.

The second built-in ImageGen pass used the first chute sprite and the same Cellar backdrop.

> Revise the first reference, the isolated rusty gunmetal GBA chute sprite. Keep its lower exit lip, shallow trough, narrow rolled rails, worn green gray metal, and curved diagonal profile. Change the upper-left third decisively: this is only the visible foot of a very long twisting, steep, unclimbable chute descending from an upstairs cave. The upper track curves back and up away from the viewer into pitch-dark recess of the west alcove. Progressively fade BOTH rails and interior to full transparency in the upper third, like something passing into darkness, with absolutely no visible cut-off top, upper edge, or capped end. It must read as a chute coming out of a shadowy passage, not a freestanding slide. Preserve a strong contrast gradient with the lower exit clearly readable at 47 x 44 native pixels, but upper end barely perceptible. Actual transparent background; no walls, rocks, text, floor, or surrounding effect. Second reference supplies lighting context only. Late 16-bit restrained clustered pixel art, proportion near square.

The third built-in ImageGen pass used the second chute sprite as its reference.

> Extend this dark green-gray GBA metal chute UPWARD, preserving its original lower curved exit lip, patina and shallow worn trough. Make a taller narrow sprite about 47:77 width:height, same original lower portion floor-level; add a steep, dark continuous upper segment along the LEFT of the image. Crucial: both upper rails and the dark metal between them physically cross and are cut by the TOP CANVAS EDGE, with a continuous track cross-section roughly a quarter of the sprite's width at the top. The cut is straight against the canvas edge and there is ZERO transparent padding above it; it continues off screen. No visible top cap or upper endpoint. Fade the upper metal nearly to black but keep subtly readable rails. Transparent everywhere outside the chute, no room, walls, shadows, text, or floor. Late 16-bit GBA pixel art.

The final built-in ImageGen pass used the third chute sprite as its reference. The native artwork preserves the lower curve at the larger scale and crops the upper run at the left edge.

> Redesign the placement and silhouette of this dark worn gunmetal dungeon chute sprite. It MUST enter the image THROUGH THE LEFT VERTICAL FRAME EDGE, between 22% and 42% down the canvas. At that boundary it is cropped with the chute trough and both rail edges visibly continuing leftward beyond the frame, NEVER exiting at the top. Leave the ENTIRE top 18% of the canvas transparent. Then the chute sweeps steeply down and diagonally right, rounding into a shallow lower lip that rests at the bottom-right, with the same restrained green-gray metal, bronze undertones and curled narrow rails as the reference. Side perspective, enough width for a person to slide, dark where it enters at the far left and readable near the floor. Late 16-bit GBA pixel art. A rectangle roughly 1.3:1 width to height. Transparent everywhere else, no walls, ground, extra objects or text. The left edge intersection is non-negotiable.

## Balloon envelope from inside the basket

[balloon_envelope.png](../items/balloon_envelope.png) is a 94×29 transparent sprite generated with built-in ImageGen. The shared Zork II renderer uses it for the inflated envelope whenever the player is aboard.

> One transparent-background sprite for a late 16-bit GBA fantasy dungeon: the underside of a large medieval hot-air balloon envelope seen from directly below from its wicker basket. Wide shallow rounded convex underside, viewed in perspective, dark warm flax cloth with broad muted ochre and amber panels, three curved stitched seams, visibly inflated fabric, little oval shaded neck in the bottom center, no basket, no ropes, no fire, no room, no lettering. Upper outline should be broad and curved, sprite designed to be cropped by top of room view so the player sees just the underside above them. Strong readable pixel clusters at about 85x25 game pixels, no hard black outlines. Isolate the whole envelope on true transparency. This is a utilitarian dull tan cloth sack balloon inside a dark volcanic shaft, no colorful modern balloon panels.

## Shared asset notes

## Boat interior view · `items/boat_interior.png`

- Story state: after the player enters the magic boat, the game says, “You are now in the magic boat.” The view is reused while the player rides through Zork I's river scenes; cargo remains visible above the boat floor.
- Production bounds: one 240×28 transparent foreground overlay, anchored at `(0, 68)`.
- Reconstructed ImageGen prompt from the production sprite:
  > Create one wide transparent foreground sprite for the inside view of Zork I's magic boat in a 16-bit GBA adventure. Match the production reference: a low curved tan-gray rubberized tube rim enters from both lower side edges and meets at a shallow point toward the upper center, with one dark muted-gray interior floor and a single narrow wooden slat. Keep the view as if the player is seated inside and looking over the bow; the center above the rim remains transparent so the river scene shows through. Use compact hand-clustered pixels, warm upper-left highlights, subdued gray-brown shadows and worn boat material. Native canvas 240×28, full-width shallow silhouette. No exterior boat hull, water, ground, extra slats, labels, characters, text, UI or border.

## Human lineup prompt

The same lineup supplies the Thief, Princess, and Viking Sailor references used by the game-specific encounter prompts.

> Return exactly three adult figures in one horizontal lineup of equal-width cells, with generous empty gutters between silhouettes, matching a common body scale so one could swap them between rooms. Keep the figures familiar and fairly restrained. LEFT: the Thief, wiry with a deep forest-green cowl, dark green worn laced coat, one compact back satchel, and one narrow steel blade aimed down. Use a visible face under the front of the cowl. CENTER: the Princess, an adult with auburn hair, muted dusty-rose floor-length dress with simple layered sleeves, thin brass circlet, and shoes peeking out. No other jewelry or props. RIGHT: the Viking Sailor, a sturdy older man, worn muted blue wool with broad pale blue stripes, simple low blue cap, compact low gray beard and plain boots. No props. The three faces must actually look drawn at the same pixel scale by the same artist, with similarly sized features and identical shading language. One full body per cell, no text or names, no background, no ground or shadows outside the figures, no checkerboard, no guides. Render the chunky base pixels at a larger sharp scale if needed.

