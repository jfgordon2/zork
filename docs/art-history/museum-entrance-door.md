# Museum Entrance closed wooden door

The approved ImageGen edit refines the central north wooden door in Zork III.
Rooms 28, 173 and 227 share the closed-door aperture in
[room_art.c](../../src/story/zork3/room_art.c). The open north doorway and the
east stone door overlays remain unchanged. The existing focus rectangles cover
the same aperture in all three rooms.

The [built-in ImageGen output](museum-entrance-door-imagegen.png) was reduced to
240 × 76 after removing its white top and bottom margins. The central door
and its surrounding arch were transferred together without reshaping the
generated door. The polygon is represented by `museum_entrance_spans` in
[room_art.c](../../src/story/zork3/room_art.c), which copies background rows
10–61 when the north door is closed. The remaining room artwork is retained.
The game converts the background to RGB555 during the build.

## Prompt

Built-in imagegen edit. The first reference is the closed Museum Entrance game frame. The second is its open state.

Edit image 1, the closed Museum Entrance game background. Image 2 is the matching open state and is a reference for the exact existing doorway and room geometry. Change ONLY the large central north wooden door leaf inside the existing stone arch. Fit two heavy oak door leaves precisely inside the arch's inner curved silhouette, from the threshold to the very apex, with curved tops following the arch and a narrow dark contact shadow along the jambs. Align the bottom exactly with the horizontal threshold. Use restrained aged warm brown oak planks, a subtle central seam and modest dark iron straps, with the existing room's dim golden-green lighting. Make it look installed in this stone opening, with no orange glowing flat panel or gaps above or beside the leaves. Preserve the stone arch and every other door, wall, floor, steps, perspective, color and lighting outside the central door exactly. Match the original chunky pixel-art texture and wide composition. No UI, text, people, new objects, changed architecture or borders.

The review composite retains original game pixels outside the central door aperture.
