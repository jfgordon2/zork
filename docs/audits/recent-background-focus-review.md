# Recent background focus review

Reviewed background changes from `7d67b1b` through `0a2afb6` and the pending Round Room recolors. The review includes the Cyclops shortcut, mirrored rooms, museum door states, and connected passages.

The host game renderer produced 168 focused frames across 24 room IDs and 57 scene states. Each frame was checked for target ownership, gold corner pixels, art-band bounds, and agreement with the reported visual rectangle. Four scene states had no selectable targets. Door overlays were exercised in both positions. The review used synthetic state flags for the relevant doors, earthquake, and Cyclops shortcut, alongside the normal story and button replays.

Visual review found the finished Jewel Room cage box ending inside the cage. Its anchor now covers the full visible cage, matching the 947 view. A regression assertion protects both views.

`make -j4` and `make test` passed. These captures use the shared host renderer. Fresh mGBA screenshots were not taken.

## Reproducing the export

Build `build/transcript-replay-test` and create an output directory. Supply a text file containing one changed scene symbol per line through `ZORK_RECENT_FOCUS_ASSETS` and the output directory through `ZORK_RECENT_FOCUS_DIR`. Running the test writes per-chapter scene and focus manifests and 240 × 76 PPM frames. Composite door artwork is exercised through the corresponding base room and door flags.

For the reviewed range, scene names can be collected with `git diff --name-only 7d67b1b^ -- assets` and by removing the `assets/` prefix and `.png` suffix from PNG paths.
