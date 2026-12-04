# Room item sprites

The cartridge loads transparent, native-pixel poses from [`frames.json`](frames.json). This file contains runtime sprite bounds and pose names, not prompt text.

The canonical ImageGen prompts and story pairings are in the [shared prompt catalog](../imagegen-prompts/shared.md) and the [per-game catalogs](../imagegen-prompts/README.md). Shared object families are described once in `shared.md`; each game's crosswalk records its portable object names, story text, frame, and prompt source. Room-only overlays and encounter figures are documented in separate per-game sections.

Use [item coverage and placement rules](ITEM_COVERAGE.md) for inventory coverage and room placement. The `new_props_source.png` atlas is the source art for small Zork I props; `new_props.png` is the trimmed transparent production strip indexed by `frames.json`.

Item sprites can be drawn over floors, tables, shelves, pedestals, and containers. Story visibility rules determine when contents appear, while the frame metadata gives the renderer each sprite's native bounds and contact point.
