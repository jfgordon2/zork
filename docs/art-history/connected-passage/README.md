# Zork III connected passage artwork

The [manifest](manifest.json) maps each room to its production background,
full source image and generation prompt. The sources are preserved here so
the game sized images can be regenerated without another generation.
The three cliff views and their previous backgrounds are documented in
[Cliff views](../cliff-views/README.md).

The production images use the complete source frame resized to 240 × 76
pixels with Pillow's LANCZOS filter. The scene importer puts that image in
the visible portion of the cartridge background. For each manifest entry,
the conversion is

```python
from PIL import Image
Image.open(source).convert("RGB").resize((240, 76), Image.Resampling.LANCZOS).save(target)
```

Thirteen warm-stone rooms also use the muted-brown grade. The
[Endless Stair reference](proposals/brown-palette-reference.png) establishes
the brown stone and cool-shadow palette. The grade reduces saturated
orange stone while retaining brightness, cool scenery, moss and red
indicators. It runs after the resize and leaves the full-size sources intact.
Rebuild or verify the graded assets with
`python3 docs/art-history/connected-passage/build_color_grade.py` or add
`--check` to verify without writing. The manifest identifies the affected
rooms.

Room 93 uses the wall alignment proposal with shallow floor puddles and moss.
Its earlier source and prompt are preserved as `93-before-damp-floor`.
The supplied reference and full prompt are in `proposals/`. Room 98 uses
the paired entrance proposal. Room 163 keeps the original left aqueduct
view and uses the supplied reference for the descending slide. The
`build_water_slide.py` script joins the two sources along the end of the
original curb. The original sky remains in the left view. Earlier ImageGen
attempts and prompts are preserved alongside the selected source. Room 6 uses the version based on the original
corridor framing. The Land of Shadow views use the unified slate palette.
Rooms 23, 134 and 186 have separate backgrounds and explicit room mappings.

Room 112 uses the [rubble revision](sources/112-rubble.png), with the
[original reference](sources/112.png) and [prompt](prompts/112-rubble.txt)
preserved. Rubble and Stone Wall focus boxes frame the fallen blocks and
standing masonry separately.

Room 172 uses the preserved [open doorway proposal](sources/172-open.png)
when the secret door is open. `build_engraving_open.py` places its doorway
in the fixed closed-room frame and applies the same muted-brown grade.
Run `python3 docs/art-history/connected-passage/build_engraving_open.py`
to rebuild `assets/engravings_open.png`, or add `--check` to verify it.

The backgrounds leave changing objects to the game. The Junction rock and
sword, Key Room cover and key, beam, secret door, old man, hooded figure,
cloak, cliff rope, chest and cliff man use the existing story state and
sprite drawing code. The Junction rock and Key Room cover positions follow
the state mocks. The Button Room focus follows the button on the wall.
Scene anchors and focus boxes are in `src/story/zork3/room_art.c`.

The [review page](review/index.html) includes the production backgrounds
and the focus views reached by the host route replay. It covers the
available replay states. The views are rendered at 240 × 76 pixels.
To rebuild it, export frames with `ZORK_FOCUS_REVIEW_DIR` as described in
the [gallery instructions](../../../qa/mgba-room-gallery/README.md), then run
`python3 docs/art-history/connected-passage/build_review.py /path/to/frames`.
