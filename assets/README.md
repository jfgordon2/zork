# Scene artwork

The [ImageGen prompt catalogs](imagegen-prompts/README.md) are the single Markdown home for background and sprite prompts, with each prompt paired to the relevant game text or state. Shared directions live in `imagegen-prompts/shared.md`; game-specific prompts live in the Zork I, II, and III catalogs.

Use [scenery rules and acceptance checks](SCENERY_RULES.md) for new generations and edits. Production room backgrounds are stored as PNGs; the game displays a 240×76 center crop from 240×102 source images.

Every background is one row of [`data/scenes.tsv`](../data/scenes.tsv): its name, source PNG and any mirror, its Zork II room, and where figures stand. The build generates the ROM scene list, the C declarations, the floor table, and the test stubs from that file. The game then selects scene art through the room and state logic in `src/chapter.c` and `src/room_visuals.c`. These files control rendering and placement; they do not store prompt prose.

Structured sprite-frame data such as `items/frames.json` remains runtime metadata. It describes sprite bounds and poses; prompt descriptions stay in the Markdown catalogs.

Historical encounter boards and retired background/sprite studies remain under `docs/art-history/encounter-options/` as visual references. They are not alternate production prompt catalogs.
