# Cliff views

The three views share the tree, rock face and projecting shelf. Room 109 is
the top, room 218 is the shelf below it, and room 73 is the base below the
shelf. The path northeast from the base climbs toward Hairpin Loop.

The source images and complete generation prompts are kept here alongside
the previous production backgrounds. The production PNGs in `assets/` fit
the entire source to the visible 240 by 76 pixels. The build expands these
images into rows 10 through 85 of the 240 by 102 background.

The conversion used Pillow's RGB conversion and LANCZOS resize:

```python
from PIL import Image
Image.open(source).convert("RGB").resize((240, 76), Image.Resampling.LANCZOS).save(target)
```

The scene floor contacts, feature boxes, rope anchors and cliff encounter
placement follow the fitted images. The chest and man use smaller versions
of their existing sprites to suit the view. Room 218 keeps the man at the
upper rim and the chest on the lower shelf.
