# Development tools

## GBA UI mockups

`ui_mockup.py` draws pixel-sharp 240×160 UI previews using the glyph table in
`src/video.c` and the current UI palette in `src/ui/theme.h`. It includes reusable
screen, text, selection, badge, chevron, footer, and contact-sheet primitives.

Render the current achievement concepts into a scratch directory:

```sh
python3 tools/ui_mockup.py achievements --out /tmp/zork-achievement-mocks
```

The command writes six full-size screens, including one achievements list for
each chapter, and an overview image. Generated
previews are not game assets or build inputs; keep them outside the repository.
The module can also be imported to compose future screen mockups with the same
font, palette, and 240×160 canvas.
