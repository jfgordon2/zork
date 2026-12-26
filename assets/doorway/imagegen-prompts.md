# ImageGen prompts

## Empty Tiny Room

Use case: game background
Create the Zork II Tiny Room with its doorway EMPTY, no door leaf. Reference 1 is the original Tiny Room open view and reference 2 the original closed view. Preserve the original camera, room geometry, rocky wall, floor, subdued charcoal gray-brown palette and lighting exactly. No red or orange cast. At the existing doorway show a rectangular narrow weathered oak timber frame fitted into the rock, a horizontal lintel and two vertical jambs, flush with the floor. The left jamb is the latch side and contains a concealed mortise lock, with a small dark iron hinged lid closed over its keyhole on the front face. Right jamb is the concealed hinge side. No visible bolt or bar. The opening is unobstructed and shows the opposite room's dim stone interior and continuous floor. No door leaf, ring pull, movable objects, characters, text or UI. Crisp clustered late-16-bit pixel art matching original, restrained highlights. Wide landscape 240 × 102 composition with rows 10–85 visible.

## Oak frame

Use case: game asset, isolated transparent sprite
Create one straight-on orthographic view of a sturdy weathered oak doorway frame for Zork II, using the two original room references only for their muted pixel-art material style. The frame consists of a narrow horizontal wooden lintel and two vertical timber jambs, rectangular clear opening between them, no bottom threshold beam. The left jamb is the latch side and contains a concealed mortise bolt lock. On its front face is a small dark iron escutcheon with a hinged metal lid closed over the keyhole, hinge at top. The right jamb is the hinge side, with hardware concealed. No door leaf, no exposed bolt or crossbar, no ring pull, no stone wall, no floor, no room, no shadow outside the frame. The entire opening and outside area are transparent. Frame proportions approximately 52 pixels wide by 66 pixels high at game scale, timber 3–4 pixels thick. Straight verticals and horizontal lintel, centered and fully visible. Detailed late-16-bit pixel art with clustered pixels, subdued gray-brown weathered oak, dark charcoal iron, restrained highlights, no red or orange cast, no text or borders.

## Lock plate and lid

Use case: isolated transparent game sprite
Create a single wrought iron keyhole lock with a distinctive pointed shield outline. Its backplate is a narrow vertical shield, straight sides and rounded shoulders tapering to a single pointed bottom. A matching shield-shaped protective lid is hinged at the top and swung upward 180 degrees, directly above the plate, with the same size and exact pointed outline. The uncovered backplate has one clearly visible dark keyhole. Show the plate and raised lid straight-on, connected by a small iron hinge. No wood, door, room, cast shadow, text or detached parts. Use the original Zork II room references for subdued late-16-bit pixel art, dark charcoal iron, restrained gray highlights and crisp clustered pixels. Transparent background with margins.

## Door leaf

Use case: isolated game sprite on transparent background
Create a single straight-on orthographic view of a heavy weathered oak dungeon door leaf for Zork II. Original room references provide the muted late-16-bit pixel-art material style. The door is a plain rectangular slab of vertical weathered gray-brown oak planks, with two dark iron reinforcing bands, one near the top and one near the bottom, modest rivets, and a small square barred viewing grille in its upper third. A modest hanging iron ring pull on a round boss sits near the LEFT latch edge below the window. The RIGHT edge is the concealed hinge side. The lock is in the separate frame, so no lock or bolt on the leaf. No frame, wall, floor, room, perspective, detached parts, text or border. The door fills the canvas with a transparent margin. Realistic adult door proportions, width to height about 0.7. Crisp clustered pixels and restrained highlights, dark charcoal iron, subdued gray-brown wood with no red or orange cast.

## Table

Use case: isolated transparent game sprite
Create the wooden table from the original Zork II Dreary Room reference as a single isolated object. Match its low round oval top, thick weathered gray-brown oak slab, sturdy carved supports and feet, perspective and muted lighting. Show the entire table, straight-on from the same slightly elevated room camera. No wall, floor, door, crack, objects on the table or cast shadow outside the silhouette. Crisp clustered late-16-bit pixel art, restrained highlights, subdued gray-brown wood with no red or orange cast. Center it on a transparent canvas with clear margins.

## Red crack

Use case: isolated transparent game sprite
Create the glowing red crack in the stone wall from the original Zork II Dreary Room reference. Show a narrow jagged vertical fissure in rough charcoal gray-brown rock, with a restrained deep red glow spilling onto the immediately surrounding stone. Match the original crack's shape, scale relative to the room, lighting and late-16-bit clustered pixel-art style. The irregular patch of surrounding stone fades into transparent edges. No door, furniture, floor, room, text or UI. Avoid orange flames, lava, bright neon or broad red color casts. Center the complete fissure on a transparent canvas with clear margins.

The finished Dreary Room no longer uses this sprite's glow alone. `tools/build_oak_door.py` adds `crack_glow.png`, a pixel-placed layer that joins the crack to the wall and lights the rock around it.
