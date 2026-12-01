# Code review — November 30, 2026

Second full code review, covering `src/`, the Makefile/Docker/CI plumbing, `tools/`,
and `tests/`. Art assets and visual design are out of scope (planned for a later pass);
findings below are about code behavior and build correctness.

**Actionable worklist:** [code-review-2026-11-30-worklist.md](../superpowers/plans/2026-11-30-code-review-worklist.md)
turns every finding and coverage gap below into one tracked item (`CR-01`…`CR-48`).

**Status (same day):** 47 of 48 original items are complete; only CR-03 remains open,
blocked on dedicated Wizard's Quarters art. The final review added test-strength
follow-ups CR-49…CR-56 (see the worklist).

**December 1 follow-up.** CR-03 is complete. Wizard's Quarters now has dedicated
[spaceship](../../assets/z2_quarters_spaceship.png) and
[cloud-stuffs](../../assets/z2_quarters_clouds.png) backgrounds selected by the story
description. The test covers all eight variants, including save and restore.

Baseline: `make test` passes on this checkout (story tests, all six route replays,
save/restore, transcripts, hints, and the scene/action audits). No blocking crash was
found in a normal playthrough. The November 19 review (`code-review.md`) issues are
fixed and none regressed.

Legend: **Important** = wrong behavior in plausible play, memory safety, or a build
that can silently ship the wrong binary. **Minor** = latent/edge-case, diagnostics, or
hygiene.

---

## Important

### I-1 · Story-level `restart` resets the VM but not the port's state

`src/zmachine.c:298` (`port_restart`) memcpy's the story, reseeds, and re-runs
`initStory` — nothing else. `src/trilogy.c:656` (`begin_story`) is the only place that
clears `visited`, `trail`, `puzzle_map`, `visual_state`, and the transcript. The story's
own `restart` verb is reachable (all three dictionaries contain it; `restart` → `y`
prints the score and "Restarting."), and `opcode_restart` calls `port_restart`.

Consequences after an in-story restart:

- Map and "way back" show the previous run's rooms and links
  (`trilogy.c:760-801`, `trilogy.c:253-267`).
- `visual_state` survives; these are gameplay gates, not just pictures:
  `chapter.c:643` never offers the troll again, `trilogy.c:1783-1795` leaves the
  Cyclops clue words unlocked, and `visual_state_wizard_spells()` is only OR-ed so
  learned Zork II spells remain castable.
- `puzzle_map` and the transcript survive.
- `save.c:224-239` persists `visited` and the packed visual state, so the corruption
  survives a power cycle.

**Fix:** add a `void (*restarted)(void)` hook to `ZPlatform` and call it from
`port_restart`. In `trilogy.c`, clear the UI-side state there but do **not** call
`text_reset()`: a mid-turn restart has already appended "Restarting." and the intro to
`response`.

### I-2 · Mirror door never re-closes (case-sensitive match)

`src/visual_state.c:16-23` (`contains`) is case-sensitive. The story prints
`As you leave, the door swings shut.` (capital "A"; confirmed in
`qa/.../zork-iii-audit/route.log:984`), but `visual_state.c:129` matches the lowercase
form. The `mirror_pine_open = false` branch is dead, so `mirror_pine_open` stays set for
the rest of the chapter, disagrees with the room art (`room_visuals.c:1973`), and is
packed into saves (`save.c:256,322`) as bit 31.

**Fix:** make `contains` case-insensitive (or match the actual capitalization) and add a
regression: push the pine panel, leave, assert the flag is false and stays false through
save/restore.

### I-3 · Two of eight Wizard's Quarters descriptions are unclassified

`src/visual_state.c:98-104` recognizes six Zork II room-69 descriptions. The story also
prints:

- `The room is furnished in plastic and metal and looks like the control deck of a spaceship.`
- `The room is constructed of delicate and wispy cloud-stuffs.`

Neither matches, so the previous `quarters` value is kept; `visual_state_save()` stores
the stale 3-bit variant and `chapter.c:267-271` picks the scene from it. On a fresh game
the value is `QUARTERS_UNKNOWN`, which maps to the cave variant, so the first
unrecognized description also shows an arbitrary scene.

**Fix:** add patterns for both (choose a variant), or reset to a defined default on an
unrecognized "The room is …" line. Test all eight descriptions.

### I-4 · Trophy-case / boat contents can wrap `uint8_t` coordinates and write outside the framebuffer

`src/room_visuals.c:2227-2241` and `2842-2844` place contents with
`ScenePoint{uint8_t x, y}` (`room_visuals.c:327-329`). The trophy-case loop has no
capacity:

```c
unsigned column = slot % 5, row = slot / 5;
draw_contents_sprite(object, art, (ScenePoint){187 + column * 7, 53 - row * 6}, ...);
```

At `slot == 45` the y expression is `-1`, which wraps to `255`; `draw_contents_sprite`
(`room_visuals.c:1729-1735`) then calls unclipped `pixel(x, y)` at roughly row 250,
writing past the 240×160 `framebuffer`. The boat variant wraps at `slot >= 57`
(`draw_boat_cargo`, `room_visuals.c:1644-1649`, also unclipped). Zork I has ~60 portable
art-bearing objects, so 46 case contents is possible albeit extreme; I verified the
arithmetic and object count, not a live 46-object case.

**Fix:** cap the loops and add clipping to `draw_contents_sprite`/`draw_boat_cargo`
(mirror `draw_masked_pixels`), with an overflow indicator instead of moving y above the
safe area.

### I-5 · Primary action filter result is lost if it finishes while a picker is open

`src/trilogy.c:2234-2265`: the incremental filter only writes into `action_list` when
`screen == VERBS`, but it keeps stepping while pickers (`Put in…`, `Give…`, dial, …) are
open. If it completes off-screen, `remember_primary_menu()` caches the final list while
`action_list`/`action_count` keep the early progressive list; returning via
`return_to(argument_origin)` or `dial_pressed` never reloads it because
`menu_filter_running` is already false.

Reproduced: carried leaflet → primary menu → `Put in…` → let filter finish in
`SECOND_OBJECT` → B. The final list had 8 entries; the returned menu showed the stale
5-entry early list until the object menu was reopened.

**Fix:** when the filter completes with `screen != VERBS`, mark the primary menu dirty;
on return to `VERBS`, load the cached primary menu (or rebuild and clamp `selected`).
Do not refresh while a GROUP menu owns `action_list`.

### I-6 · `PROFILE=1` / `PROFILE_TRACE=1` silently reuse non-profile objects

`Makefile:44-49,130-134` add preprocessor flags to `CFLAGS`, but no object records the
configuration. After a normal build:

```text
$ make -n PROFILE=1 zork-trilogy.gba
make: `zork-trilogy.gba' is up to date.
```

Same for `PROFILE_TRACE`. A developer can run a ROM without the profiling overlay and
never know. There is no `clean` target.

**Fix:** configuration stamp/header that all objects depend on, or separate build
directories; add `clean`.

### I-7 · `build/transcript-replay-test` misses the interpreter source dependency

`Makefile:79-91` omits `vendor/mojozork/mojozork.c` (included by `src/zmachine.c:110`),
while `build/story-test` and `build/button-replay-test` list it. After an interpreter
edit, `make test` can run a stale transcript binary:

```text
$ make -n -W vendor/mojozork/mojozork.c build/transcript-replay-test
make: `build/transcript-replay-test' is up to date.
$ make -n -W vendor/mojozork/mojozork.c build/story-test
cc -O2 ... -o build/story-test
```

**Fix:** add the prerequisite.

### I-8 · Committed action-profile fixture has drifted from the code

`tests/fixtures/action-profiles.tsv` no longer matches a fresh dump:

```text
$ build/transcript-replay-test --dump-action-profiles /tmp/ap.tsv
$ wc -l tests/fixtures/action-profiles.tsv /tmp/ap.tsv
    3240 tests/fixtures/action-profiles.tsv
    3232 /tmp/ap.tsv
```

14 lines differ. Stale Pentagram rows remain; `Read plaque` is missing; two
`2 98 222` rows are no longer emitted. Because `build/action_profiles.inc` is generated
from this file, the ROM's compiled candidate masks differ from the audited snapshot
(e.g. `{2, 222, 0x9000700d}` committed vs `{2, 222, 0x9000500d}` fresh). `make test`
passes either way, so the drift is invisible.

**Fix:** regenerate the fixture after `interaction.c`/`chapter.c` changes and add a CI
check that diffs a fresh dump against the committed file.

### I-9 · `test-button-screens` doesn't build the ROM it reads

`Makefile:66-69` depends only on `build/button-replay-test`, but
`qa/mgba-room-gallery/build_plan.py:336-337` runs `nm` on `build/trilogy.elf`. On a
fresh checkout the target fails; after source changes that move globals it can read
stale addresses. The script also only generates `build/story-dump/*` when absent, so
story edits leave stale room names.

**Fix:** add `build/trilogy.elf` as a prerequisite and make the room dumps real targets
depending on `stories/*.z3` and `tools/dump_rooms.py`.

### I-10 · Docker image can't run the documented `make test`

`Dockerfile` installs `python3-pil` only; CI installs `gcc libc6-dev` first. The README
documents `docker run ... zork-gba-builder` for building, but `make test` needs a host
compiler. Verified from package lists; Docker unavailable here.

**Fix:** install `gcc`/`libc6-dev`, or document the image as build-only.

---

## Minor

### Behavior / game state

- **M-1 · Two parser-rejection predicates disagree.** `chapter.c:564-570` treats
  `You used the word "X" in a way that I don't understand.` as a rejection;
  `interaction.c:83-88` does not. Current menus filter through the former, but any path
  bypassing it can bind a noun the parser rejects. Share one predicate.
- **M-2 · `append_vertical_route_actions` writes past the caller's cap.**
  `interaction.c:592-609` writes up to two rows without a capacity check; safe only
  because callers pass `count` 0 or 1. Assert `count + 2 <= MAX_ACTIONS - 1`.
- **M-3 · `climb_action` NULL name can reach the renderer.**
  `interaction.c:744-746` stores `{NULL,…}` when the noun doesn't resolve, unlike the
  MOVE fallback at line 641. `story_targets` filters it today (0 of 2,303 states), but
  `paragraph()` would dereference NULL. Mirror the MOVE fallback.
- **M-4 · Royal Puzzle wall menus still offer no-effect verbs.**
  `interaction.c:180-202` accepts Climb/Pull/Move/Press on walls 257-260; replies are
  refusals ("The exit is too far above your head.", "The wall doesn't budge.") not in
  `no_effect_patterns`, so menus have 9 entries with only Examine/Push meaningful.
  Extend the patterns and regenerate the fixture.
- **M-5 · `tools/action_profiles.py` skips rows without VROUTE** when intersecting, so a
  key with mixed rows claims directions never verified in every occurrence (25 keys).
  Treat missing VROUTE as unverified and drop the mask.

### Probe / interpreter edge cases

- `z_probe_menu_complete` can return `valid = true` with no inputs if called without a
  preceding hash (`zmachine.c:821-834`); `z_probe_menu_hash` returns `FAILED` without
  restoring the session (`802-819`). Unreachable from the current call order, but a
  public API should fail safely.
- `probe_last_line` keeps a pointer to a caller stack buffer (`zmachine.c:769`,
  `interaction.c:1360`). Only used by the test fatal handler today.
- The custom probe `setjmp` saves GP callee-saved registers but not FP registers
  (`zmachine.c:139-199`). No FP code on ARM7 or across these calls today; latent.
- Saved Z-machine stack bytes are host-endian while the rest of the save is explicit
  little-endian (`save.c:242,307`). Correct for GBA and little-endian hosts only.
- The transcript payload has no codec/vocabulary version tag (`save.c:112-120`); a
  future token-table change would silently decode old logs to garbage.

### Build / tools

- Art rules don't depend on the Makefile, so changing a flip/source rule doesn't rebuild
  the `.rgb555` (`Makefile:161-174`). Add the Makefile prerequisite.
- `src/gba.ld:6-8` declares IWRAM to `0x03008000` while the startup SP is `0x03007F00`;
  the linker isn't stopped from placing data over the stack. Reduce LENGTH to `0x7F00`
  or add an `ASSERT`.
- `tools/action_profiles.py:34-39` accepts negative fields and emits values that wrap to
  65535/255. Reject negatives.
- `tools/item_import.py:41-61` replaces all poses when `frames.json` has cells but the
  sheet is missing; should error instead.
- Zork III backgrounds aren't discovered by `$(wildcard assets/z3_*.png)`; an imported
  `z3_*.png` is silently not built (`Makefile:17`).
- `train_transcript_tokens.py --tokens` accepts values >128 and prints an uncompilable
  table (`_Static_assert(TOKEN_COUNT == 128)`).

### UI layout code

- `draw_controls` (`trilogy.c:1280-1298`) draws 14 rows from y=24 with 10px pitch; the
  footer starts at y=145, so the last two lines are hidden or clipped. Derive the row
  count from `FOOT_Y - y`.
- D-pad auto-repeat stops forever if the screen changes while the key is held
  (`trilogy.c:2212-2232`): `screen != origin` resets `countdown` every frame because
  `origin` is only set on a new direction. Set `origin = screen` and restart the delay.
- Jewel-room cage bars never repaint (`room_visuals.c:1838-1848`): the code tests bit 15
  on raw scene art, which is always clear (0 of 24,480 pixels in
  `build/jewel_room.rgb555`). Copy the pixel unconditionally or use a real foreground
  mask.
- Hint footer overlap (`trilogy.c:1480-1482`): "Text" ends at x≈128 and the `<` hint
  starts at x=127 when `hint_step > 1`. Lay out from measured widths or move the hint.

---

## Test / coverage gaps

- No test drives the story `restart` command and checks port-side state (I-1), or
  pushes the pine panel and leaves (I-2).
- `check_visual_save` covers 3 of 8 quarters descriptions (I-3).
- No test asserts `story_actions` has no NULL names, and capacity checks only look at
  count; no large-container stress for the trophy case/boat (I-4).
- `tap_button` settles the primary filter before the next press, hiding I-5; `repeat_dpad`
  is never called by the host harness.
- The fixture drift (I-8) is undetected because full off-route action profiling only
  runs with `--dump-action-profiles`; `qa_action_profile_conflicts` is printed but not
  asserted.
- Zork III packed visual state and the packed Royal Puzzle diagram have no round-trip
  test; trail eviction and save truncation are untested.
- No test covers boot (`start.S`), the White House demo, `rom.py` header errors, or the
  Python tools' malformed-input paths.
- `tests/scene_stubs.c:30` Z2 backgrounds are 1-pixel arrays despite the comment; a
  future sampler would read out of bounds.

---

## Checked and found correct

- Dual-bank save selection, wraparound sequence comparison, signature-last writes,
  XOR+RLE bounds, trail/transcript reservation arithmetic, and resume validation.
  Worst measured payload across all six route fixtures: 1380 of 5104 bytes.
- Z-machine object enumeration (250/251/228 real objects), input buffer limits,
  resume bounds, stream depth checks, and probe snapshot/restore consistency; ASan/UBSan
  runs of all suites were clean.
- Action-list bounds apart from M-2 (peaks 8/8/7 of 18), filter bookkeeping, trail
  update/eviction, puzzle-map decoding, room-map direction table, visual-state packing.
- `wrap_line`/`paragraph` progress, header width arithmetic, sprite clipping helpers,
  scene dimensions (all 299 assets 240×102), cursor/pagination arrays, transcript
  paging, keyboard arrays, and save/restore UI state.
- Build determinism (`make -B all` byte-identical), both GBA headers/checksums, 281
  scenes wired, `.header` layout, and `rom.py` checksum formula.
- `make test` and `make test-button-screens` pass; parallel `make -B -j8 test` passes.

---

## Suggested order

1. I-1 restart hook (state corruption that persists into saves).
2. I-2 / I-3 visual-state matching (wrong art and a lost Zork I behavior gate).
3. I-4 content clipping (the only out-of-bounds write found).
4. I-5 filter refresh (reproducible lost actions).
5. I-6..I-10 build correctness, then regenerate I-8's fixture.
6. Minor items opportunistically, with the coverage gaps above.
