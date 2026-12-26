# Project documentation

- [Cartridge architecture](architecture.md) explains where chapter rules, shared code, and tests belong.
- [Player guide](player-guide.md) covers paths, hints, the map, commands, and saves.
- [Trilogy audio implementation plan](superpowers/plans/2026-12-01-trilogy-audio.md) covers music, playback and the 80-file RPG effects inventory.
- [Audio prototype benchmarks](audits/audio-prototype-benchmarks.md) record the early mGBA playback and menu timing measurements.
- [Trilogy achievements plan](superpowers/plans/2026-12-01-trilogy-achievements.md) proposes 19 optional achievements for each chapter.
- [UI mockup tool](../tools/README.md) renders 240×160 previews with the game's current bitmap font and palette.
- [audits/](audits/): the visual, story-consistency, and code reviews, newest findings last within each chapter.
- [Drawn overlay art review](audits/drawn-overlay-art-review.md): the scenes in all three chapters whose code-drawn shapes became pixel art, with the states checked.
- [images/](images/): the preview screenshots and contact sheets those reports and the main README show.
- [art-history/](art-history/): retired backgrounds and sprites, concept sheets, and encounter design notes. None of it is a build input.

The QA screen checklist lives with the other QA material at [qa/screen-checklist.md](../qa/screen-checklist.md), next to the [mGBA room gallery](../qa/mgba-room-gallery/README.md).

## Audits

| Area | Reports |
| --- | --- |
| Zork I | [Initial audit](audits/zork-i-audit.md) · [Repeat audit](audits/zork-i-re-audit.md) |
| Zork II | [Visual and QA audit](audits/zork-ii-audit.md) · [Scenery update and re-audit](audits/zork-ii-re-audit.md) · [Completion audit](audits/zork-ii-completion-audit.md) |
| Zork III | [Visual and QA audit](audits/zork-iii-audit.md) · [Re-audit](audits/zork-iii-re-audit.md) · [Connected-scene consistency pass](audits/zork-iii-consistency-pass.md) · [Route coverage](audits/zork-iii-route-coverage.md) · [Audit screens (CSV)](audits/zork-iii-audit-screens.csv) |
| All chapters | [Route-driven visual QA](audits/visual-route-qa-audit.md) · [Route state audit](audits/route-state-audit.md) · [Paired entrance/exit art](audits/paired-entrance-exit-art-audit.md) · [Background asset wiring](audits/background-asset-wiring-audit.md) · [Asset/story consistency](audits/asset-story-consistency-audit.md) · [Follow-up sweep](audits/asset-story-consistency-audit-followup.md) · [Visual consistency review](audits/visual-consistency-review.md) |
| Code | [Code review](audits/code-review.md) · [November 30 review](audits/code-review-2026-11-30.md) |
