# Scene artwork

The [ImageGen prompt catalogs](imagegen-prompts/README.md) are the single Markdown home for background and sprite prompts, with each prompt paired to the relevant game text or state. Shared directions live in `imagegen-prompts/shared.md`; game-specific prompts live in the Zork I, II, and III catalogs.

Use [scenery rules and acceptance checks](SCENERY_RULES.md) for new generations and edits. Production room backgrounds are stored as PNGs; the game displays a 240×76 center crop from 240×102 source images.

The game selects scene art through its runtime C scene and state mappings in `src/zork1_scenes.def`, `src/zork2_scenes.def`, `src/chapter.c`, and `src/room_visuals.c`. These files control rendering and placement; they do not store prompt prose.

Structured sprite-frame data such as `items/frames.json` remains runtime metadata. It describes sprite bounds and poses; prompt descriptions stay in the Markdown catalogs.

Historical encounter boards and retired background/sprite studies remain under `docs/art-history/encounter-options/` as visual references. They are not alternate production prompt catalogs.
