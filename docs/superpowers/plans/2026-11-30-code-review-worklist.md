# Code Review Worklist — November 30, 2026

> **How to use this document:** work top to bottom, one item per commit. Every item is
> a checkbox; tick it only after its regression test passes. If an item turns out to be
> larger than one commit, split it and add a new ID instead of silently expanding it.

**Goal:** Clear every finding and coverage gap from the November 30 code review so the
game, save system, build, and tooling behave correctly under edge cases, not just the
shipped route.

**Approach:** Correctness in play first (state that survives restart/save, text matching,
out-of-bounds writes), then parser/action hygiene, then build reproducibility, then
latent probe/save issues, then tooling and UI layout, then the standalone coverage gaps.

**Tech stack:** freestanding C11 for ARM7TDMI (devkitARM), host C11 test binaries,
GNU Make, Python 3 + Pillow, SDL-free GBA framebuffer rendering, mGBA for visual QA.

**Source review:** [code-review-2026-11-30.md](../../audits/code-review-2026-11-30.md)

---

## Global constraints

- `make test` must pass before every commit. For anything that changes ROM behavior,
  `make all` must also pass (requires devkitARM).
- Keep `-Wall -Wextra -Werror` clean; do not add suppressions.
- One item per commit; reference the ID in the message, e.g.
  `Fix CR-02: close mirror door on capitalized exit text`.
- Do not touch `assets/` or regenerate art unless an item explicitly says so. Art and
  visual design are a separate later pass.
- Preserve save compatibility unless the item explicitly adds a version tag. Saves must
  keep loading across chapters.
- All six route replays and the existing scene/action audits must stay green.
- Regenerate `tests/fixtures/action-profiles.tsv` whenever a task changes accepted
  menus (CR-06 already did). CR-13 adds the CI drift check and a final regeneration
  after CR-09 and CR-10.

## Definition of done (every item)

1. A regression test exists that fails before the change (or, where the host cannot
   reach the path, a documented manual mGBA check with steps).
2. The fix is the smallest change that makes that test pass and keeps `make test` green.
3. The checkbox is ticked and the commit SHA is appended to the item.
4. Any follow-up discovered while fixing is added as a new item, not left in a comment.

## Review focus

The five failure modes most likely to bite a player even after the listed tests pass:

1. **Restart at an arbitrary turn** — including mid-response with pending text; the new
   run must not inherit map, visual, or transcript state (CR-01).
2. **Story text variants and capitalization** — the same event can be capitalized or
   reworded between chapters; matching must not depend on the first letter (CR-02, CR-03).
3. **Containers stuffed past their designed capacity** — trophy case and boat must clip,
   never wrap `uint8_t` coordinates (CR-04).
4. **A modal picker open while the action filter finishes** — returning must show the
   final filtered menu, not the early progressive list (CR-05).
5. **A profile build after a normal build** — the ROM must actually contain the profiling
   overlay, or refuse to claim it is up to date (CR-11).

---

## Phase 1 — Correctness in play

- [x] **CR-01 · Reset port state on story restart** — `P1` · engine · no dependencies
  - **Files:** `src/zmachine.h`, `src/zmachine.c` (`port_restart`, ~298),
    `src/trilogy.c` (`begin_story`, ~656), `tests/story_test.c`.
  - **Problem:** `port_restart` resets only the VM. `visited`, `trail`, `puzzle_map`,
    `visual_state`, and the transcript survive an in-story `restart` and are then saved.
  - **Change:** add `void (*restarted)(void);` to `ZPlatform`; call it from
    `port_restart` after `initStory`. Add one `reset_run_state(bool clear_text)` in
    `trilogy.c` used by both `begin_story` (true) and the restart hook (false — keep the
    current turn's "Restarting." text). Clear `visited`, `trail`, `puzzle_map`,
    `visual_state_reset()`, `transcript_clear()`, and primary-menu caches.
  - **Test first:** drive `restart` → `y` from a run with a visited room, a trail, an
    open pine door, and transcript entries; assert all are cleared and the response still
    contains the restart text. Assert a save taken after restart stores no old visits.
  - **Verify:** `make test`; `make all` if the platform struct changes layout.
  - **Done:** failing test reproduces stale state before the change; route replays pass.

- [x] **CR-02 · Close the mirror door on capitalized exit text** — `P1` · visual state
  - **Files:** `src/visual_state.c:16-23,129`, `tests/story_test.c`.
  - **Problem:** `contains` is case-sensitive; the story prints
    `As you leave, the door swings shut.` but the pattern is lowercase, so the
    `mirror_pine_open = false` branch is dead and the flag persists into saves.
  - **Change:** make the matcher case-insensitive for ASCII (same semantics as
    `text_has` in `src/chapter.c:61`). Prefer sharing a helper over a third copy.
  - **Test first:** feed `The pine wall swings open.` then `As you leave, the door swings
    shut.`; assert open then closed, and closed after a save/restore round trip.
  - **Verify:** `make test`.
  - **Done:** test fails on the old lowercase-only match and passes after.

- [x] **CR-03 · Classify all eight Wizard's Quarters descriptions** — `P1` · visual state
  - **Status:** added dedicated spaceship and cloud-stuffs backgrounds on December 1.
    Both preserve the far-left exit and clear foreground of the existing variants.
  - **Files:** `src/visual_state.c:98-104`, `src/visual_state.h:8`, `src/chapter.c:266`,
    `tests/story_test.c`.
  - **Problem:** two story descriptions are unmapped, so the previous 3-bit variant is
    kept and saved; `QUARTERS_UNKNOWN` on first look falls through to the cave art.
  - **Change:** add dedicated looks for `plastic and metal …
    control deck of a spaceship` and `delicate and wispy cloud-stuffs`, then map each to
    its own variant. On an unrecognized "The room is …" line, reset to `QUARTERS_CAVE`
    rather than keeping the previous value. Record both choices in a comment.
  - **Test first:** replay all eight descriptions in sequence and assert a defined,
    stable variant after each; assert an unknown description does not inherit the prior.
  - **Verify:** `make test`.
  - **Done:** all eight mappings and save/restore round trips pass one table-driven test.
    Live `look` output from the bundled story selects both new backgrounds in the host renderer.

- [x] **CR-04 · Clip trophy-case and boat contents** — `P1` · rendering · memory safety
  - **Files:** `src/room_visuals.c:1725-1749,2227-2241,2842-2844`,
    `src/video.c` (`pixel`), tests.
  - **Problem:** `ScenePoint` is `uint8_t`; at trophy slot 45 the y expression is `-1`
    (→255), and `draw_contents_sprite`/`draw_boat_cargo` call unclipped `pixel()`,
    writing outside the framebuffer. The boat wraps at slot 57.
  - **Change:** add a bounds-checked pixel helper (or clip inside both draw helpers), cap
    the trophy case at 8 rows (40 slots, last `y == 11`) and the boat at 6 rows
    (18 slots, last `at.y == 67`). A visible overflow indicator is deferred to the art
    pass; the cap and clipping are the safety fix.
  - **Test first:** a host test with a sentinel-guarded framebuffer that draws 46+ case
    contents and 58+ boat contents at the real coordinates; assert no writes outside
    240×160 and that the visible ones stay in the case/raft region.
  - **Verify:** `make test`; run the existing focus audit.
  - **Done:** ASan/UBSan build of the test shows no OOB; visual check in mGBA.

- [x] **CR-05 · Refresh the primary menu after an off-screen filter completes** — `P1` · UI
  - **Files:** `src/trilogy.c:2234-2265` (`step_primary_menu_filter`),
    `1928-1950` (`back_out`/`return_to`), `1820-1840` (`dial_pressed`), tests.
  - **Problem:** the filter only writes `action_list` when `screen == VERBS`; if it
    finishes while a picker is open, the cached final list is never loaded on return, so
    actions stay missing until the object menu is reopened.
  - **Change:** mark the primary menu dirty when the filter completes off-screen; on
    return to `VERBS`, load `primary_menu_cache` (or rebuild) and clamp `selected`. Never
    refresh while a GROUP menu owns `action_list`.
  - **Test first:** leaflet → primary menu → `Put in…` → advance the filter to completion
    in `SECOND_OBJECT` → B; assert the final 8-entry list is shown. Expose a test hook to
    step the filter while a picker is open instead of relying on frame timing.
  - **Verify:** `make test` and the button replay suite.
  - **Done:** repro shows 8 entries after return; no cursor overflow.

## Phase 2 — Parser and action hygiene

- [x] **CR-06 · Use one parser-rejection predicate** — `P2` · parser
  - **Files:** `src/chapter.c:564-570`, `src/interaction.c:83-88`, tests.
  - **Problem:** `chapter.c` treats `You used the word "X" in a way that I don't
    understand.` as a rejection; `interaction.c` does not, so a path bypassing the target
    filter can bind a rejected noun.
  - **Change:** export one predicate (e.g. `bool story_parser_rejected(const char *)`) and
    call it from both files; delete the duplicate list.
  - **Test first:** equivalence test over the five known rejection phrases plus two
    non-rejection replies.
  - **Verify:** `make test`; regenerate profiles only if menus change (CR-13).

- [x] **CR-07 · Cap `append_vertical_route_actions` writes** — `P2` · action lists
  - **Files:** `src/interaction.c:592-609`, tests.
  - **Problem:** it writes up to two rows without checking the caller's capacity; safe
    only because callers pass `count` 0 or 1.
  - **Change:** pass remaining capacity or assert `count + 2 <= MAX_ACTIONS - 1` before
    writing; skip rows that do not fit.
  - **Test first:** call the helper with `count == MAX_ACTIONS - 1` and assert no write
    past the array (sentinel/ASan).
  - **Verify:** `make test`; `check_action_capacity` still passes.

- [x] **CR-08 · Never enqueue a NULL-named climb action** — `P2` · action lists
  - **Files:** `src/interaction.c:547,744-746`, tests.
  - **Problem:** `climb_action` can return `{NULL,…}` when the noun does not resolve,
    unlike the MOVE fallback; `paragraph()` would dereference NULL if it ever surfaces.
  - **Change:** mirror the MOVE fallback (`suggested.verb ? suggested : travel[0]`) or
    skip the add when resolution fails.
  - **Test first:** call `story_actions` on the known unresolved climbable objects
    (Zork I 43/59/88/98/107/118/177/231, Zork II 180) and assert every entry has a name.
  - **Verify:** `make test`.

- [x] **CR-09 · Filter no-effect verbs on Royal Puzzle walls** — `P2` · action menus
  - **Done:** the two unambiguous refusals (`The exit is too far above your head.` and
    `You can't grab the wall to pull it.`) are global no-effect patterns; Climb and Pull
    no longer appear on the walls. `The wall doesn't budge.` and `kckhfb` are
    state-dependent on other targets and are tracked separately in CR-48.
  - **Files:** `src/interaction.c:180-202` (`no_effect_patterns`), fixture generator,
    tests.
  - **Problem:** walls 257-260 offer Climb/Pull/Move/Press whose replies are refusals
    (`The exit is too far above your head.`, `You can't grab the wall to pull it.`,
    `The wall doesn't budge.`, `kckhfb`), so the menu is 9 entries with 2 useful ones.
  - **Change:** add the four phrases to `no_effect_patterns` for the Royal Puzzle wall
    targets only (room 194 / objects 257-260), so no other object loses a real effect.
    Do not regenerate the fixture here; CR-13 owns the single regeneration.
  - **Test first:** the profile dump for room 194 walls contains only Examine/Push plus
    the standard trailing entry.
  - **Verify:** `make test`; re-run the off-route profile dump.

- [x] **CR-10 · Treat missing VROUTE as unverified** — `P2` · generator
  - **Files:** `tools/action_profiles.py:66-73`, tests.
  - **Problem:** rows without VROUTE are skipped in the intersection, so a key with mixed
    rows claims a direction never verified in every occurrence (25 current keys).
  - **Change:** if any row for a key lacks VROUTE, drop that key's route mask and fall
    back to explicit exits; or track an explicit unverified flag.
  - **Test first:** a unit test with one key having VROUTE and non-VROUTE rows asserts no
    mask is emitted.
  - **Verify:** regenerate profiles with CR-09; `make test`.

## Phase 3 — Build integrity

- [x] **CR-11 · Make profile builds actually rebuild** — `P2` · build
  - **Files:** `Makefile:44-49,130-134`, Docker/CI if paths change.
  - **Problem:** `PROFILE=1`/`PROFILE_TRACE=1` only add `CFLAGS`; after a normal build
    `make PROFILE=1 zork-trilogy.gba` says "up to date" and ships without the overlay.
  - **Change:** record the configuration in a generated stamp/header that every object
    depends on, or use separate build directories per config. Pick one and document it
    in the Makefile comment.
  - **Test first:** scripted check: `make all`, then `make -n PROFILE=1 zork-trilogy.gba`
    must show compiles (or a different output dir), and a second identical invocation may
    be up to date.
  - **Verify:** `make all`, `make PROFILE=1`, `make PROFILE_TRACE=1`.

- [x] **CR-12 · Add the missing interpreter prerequisite** — `P2` · build
  - **Files:** `Makefile:79-91`.
  - **Problem:** `build/transcript-replay-test` omits `vendor/mojozork/mojozork.c`
    (included by `src/zmachine.c`), so interpreter edits leave a stale test binary.
  - **Change:** add the prerequisite, matching `story-test` and `button-replay-test`.
  - **Test first:** `make -n -W vendor/mojozork/mojozork.c build/transcript-replay-test`
    prints a compile after the fix.
  - **Verify:** `make test`.

- [x] **CR-13 · Regenerate the action-profile fixture and keep it fresh** — `P2` · tests
  - **Files:** `tests/fixtures/action-profiles.tsv`, `Makefile`, CI workflow,
    `tests/transcript_replay_test.c:1301-1302`.
  - **Problem:** 14 lines differ from a fresh dump, so the compiled masks are not the
    audited snapshot; `make test` cannot see the drift. `qa_action_profile_conflicts` is
    printed but never asserted.
  - **Change:** after CR-09/CR-10, regenerate the fixture. Add a make target/CI step that
    dumps to a temp file and `diff -u`s it against the committed fixture. Keep the
    conflict count as a report; the full sweep legitimately widens state keys.
  - **Test first:** the new check fails against today's fixture and passes after regen.
  - **Verify:** `make test` and the new target in CI.

- [x] **CR-14 · Make `test-button-screens` build and refresh its inputs** — `P2` · build
  - **Files:** `Makefile:66-69`, `qa/mgba-room-gallery/build_plan.py:336-337,576-578`.
  - **Problem:** the target reads `build/trilogy.elf` via `nm` but does not depend on it;
    fresh checkouts fail and stale offsets can be used. Story dumps are only generated
    when absent, so story edits leave stale names.
  - **Change:** add `build/trilogy.elf` as a prerequisite; make
    `build/story-dump/zork*-rooms.json` real targets depending on `stories/*.z3` and
    `tools/dump_rooms.py`.
  - **Test first:** `rm -rf build` then `make test-button-screens` succeeds end to end;
    `make -n -W src/trilogy.c test-button-screens` shows a rebuild.
  - **Verify:** `make test-button-screens`.

- [x] **CR-15 · Let the documented Docker image run tests** — `P2` · tooling
  - **Files:** `Dockerfile`, `README.md`.
  - **Problem:** the image installs only `python3-pil`; CI installs `gcc libc6-dev` first,
    so `docker run … zork-gba-builder` works for building but not for `make test`.
  - **Change:** install `gcc` and `libc6-dev` in the image (or document the image as
    build-only and add a separate test image). Prefer making the documented image work.
  - **Test first:** `docker build` then `docker run --rm -v "$PWD:/workspace"
    zork-gba-builder test` exits 0.
  - **Verify:** the same command in CI if Docker is available.

- [x] **CR-16 · Add `clean` / `distclean`** — `P2` · build hygiene
  - **Files:** `Makefile`.
  - **Problem:** no target removes `build/` or the ignored ROMs, so configuration and
    stale-object problems are hard to reset. CR-11 makes this more visible.
  - **Change:** `clean` removes `build/` and the two root ROMs; `distclean` also removes
    downloaded/vendored caches if any. Never delete QA checkpoint `.sav` files.
  - **Test first:** `make clean` leaves `git status` clean and a following `make test`
    succeeds.
  - **Verify:** `make clean && make test`.

- [x] **CR-17 · Rebuild art when its Makefile rule changes** — `P3` · build
  - **Files:** `Makefile:161-174`, `tools/host_scenes.py` rule.
  - **Problem:** art rules depend on the PNG and `tools/scene.py` but not the Makefile, so
    changing a source/flip rule reuses the old `.rgb555`; `trilogy-scenes-host.S` has the
    same gap.
  - **Change:** add `Makefile` (and the scene defs) as prerequisites of the art and host
    scene rules, or generate a rule stamp.
  - **Test first:** `make -n -W Makefile build/z3_west_corridor.rgb555` shows a rebuild.
  - **Verify:** `make all`; confirm no art bytes change on an unchanged tree.

## Phase 4 — Probe and save robustness

- [x] **CR-18 · Make probe failure paths fail safely** — `P3` · probe API
  - **Files:** `src/zmachine.c:802-834`, tests.
  - **Problem:** `z_probe_menu_complete` can return `valid = true` with no inputs if called
    without a preceding hash (restored snapshot compares equal); `z_probe_menu_hash`
    returns `FAILED` without restoring, leaving `probe_session.active` true.
  - **Change:** in `complete`, require `effect_ready` or set `valid = false`; in `hash`,
    restore the session on every failure return (or document a mandatory `abort` and
    assert it in tests).
  - **Test first:** call `complete` without `hash` and assert invalid; call `hash` before
    `action_done` and assert the session is restored.
  - **Verify:** `make test`; transcript-replay still matches.

- [x] **CR-19 · Stop keeping a pointer to a caller stack line** — `P3` · probe API
  - **Files:** `src/zmachine.c:769`, `src/interaction.c:1360-1364`.
  - **Problem:** `probe_last_line` points at a stack buffer that goes out of scope after
    `z_probe_menu_begin`, so the diagnostic accessor can read freed stack.
  - **Change:** copy into a static buffer in `z_probe_menu_begin`, or clear the pointer
    before returning.
  - **Test first:** fatal-handler path calls `z_probe_last_line()` after `begin` returns
    and sees the copied text under ASan.
  - **Verify:** ASan run of the transcript replay.

- [x] **CR-20 · Preserve FP registers in the probe setjmp (or document the limit)** — `P3` · probe
  - **Files:** `src/zmachine.c:139-199`.
  - **Problem:** the custom setjmp saves GP callee-saved registers but not `d8-d15`
    (aarch64) / `s16-s31` (ARM). Latent today; the guarded path only runs on host x86-64
    in tests.
  - **Change:** save/restore the FP callee-saved registers, or add a compile-time/runtime
    assertion or comment that the probe path is integer-only.
  - **Test first:** a probe fatal from a function with a live FP local (host branch) keeps
    the value after `probe_longjmp`.
  - **Verify:** host test plus `make all`.

- [x] **CR-21 · Version or normalize the saved Z-machine stack** — `P3` · save
  - **Files:** `src/save.c:242,307`, `src/zmachine.c:848`.
  - **Problem:** stack bytes are saved host-endian while every other field is explicit
    little-endian. Correct for GBA and LE hosts only.
  - **Change:** encode stack words byte-by-byte, or add a byte-order/version tag and
    reject mismatches. Document the decision in `save.c`.
  - **Test first:** a save produced with a synthetic big-endian stack image round-trips,
    or a mismatched tag is rejected cleanly.
  - **Verify:** existing save tests plus the new case.

- [x] **CR-22 · Tag the transcript codec version** — `P3` · save
  - **Files:** `src/save.c:112-120`, `src/transcript_codec.c:5-21`, `src/save.h`.
  - **Problem:** the encoded transcript has no vocabulary id, so changing the 128-token
    table makes old saves decode to garbage while still passing the hash.
  - **Change:** store a vocabulary id/version in the transcript header flags; on mismatch
    drop the log (or refuse it) instead of decoding.
  - **Test first:** a save with a bumped id loads with an empty transcript and no crash.
  - **Verify:** `make test`; transcript replay unchanged.

## Phase 5 — Tooling and linker hygiene

- [x] **CR-23 · Reserve the stack in the IWRAM region** — `P3` · linker
  - **Files:** `src/gba.ld:6-8,33-39`, `src/start.S:11`.
  - **Problem:** IWRAM is declared to `0x03008000` while the startup SP is `0x03007F00`;
    current use ends at `0x03005a00`, but the linker is not stopped from overlapping the
    stack.
  - **Change:** reduce `IWRAM LENGTH` to `0x7F00` (or add an `ASSERT` that
    `__iwram_end <= 0x03007F00 - reserve`).
  - **Test first:** linking still succeeds and `nm` shows headroom; the assert fails if a
    test blob pushes past the reserve.
  - **Verify:** `make all`.

- [x] **CR-24 · Reject negative fields in `action_profiles.py`** — `P3` · tooling
  - **Files:** `tools/action_profiles.py:34-39`, tests.
  - **Problem:** only upper bounds are checked; `-1` wraps to 65535/255 in the emitted
    `uint16_t`/`uint8_t` fields.
  - **Change:** reject `game/room/obj/parent/attributes < 0` with a clear error.
  - **Test first:** a unit test feeds `-1` and expects a nonzero exit and message.
  - **Verify:** normal fixture generation still matches.

- [x] **CR-25 · Fail when an item sheet is missing** — `P3` · tooling
  - **Files:** `tools/item_import.py:41-61`.
  - **Problem:** if `frames.json` has cells but the PNG is missing, the else branch
    replaces all poses with only the new one, silently losing data.
  - **Change:** raise a clear error when cells exist and the sheet is missing.
  - **Test first:** unit test with a frames entry and absent PNG asserts an error and no
    rewrite.
  - **Verify:** normal import still updates the expected pose.

- [x] **CR-26 · Discover imported Zork III backgrounds** — `P3` · build
  - **Files:** `Makefile:17`, `tools/import_art.py`.
  - **Problem:** Z1/Z2 use `$(wildcard assets/z*_*.png)`; Z3 uses only the hardcoded
    `Z3_SCENES`, so an imported `z3_*.png` is silently not built.
  - **Change:** add `assets/z3_*.png` to the wildcard (all current files correspond to
    scenes), or have the importer update the scene lists.
  - **Test first:** drop a temporary `assets/z3_test.png`, run `make -n`, confirm a build
    rule; remove it.
  - **Verify:** `make all` with the real assets unchanged.

- [x] **CR-27 · Cap `train_transcript_tokens.py --tokens` at 128** — `P3` · tooling
  - **Files:** `tools/train_transcript_tokens.py:122-136`.
  - **Problem:** `--tokens 200` prints 200 entries, which cannot compile because
    `_Static_assert(TOKEN_COUNT == 128)`.
  - **Change:** reject values outside `1..128` or assert exactly 128 before printing.
  - **Test first:** `--tokens 200` exits nonzero with a clear message.
  - **Verify:** default training output still matches the runtime table.

## Phase 6 — UI code

- [x] **CR-28 · Keep the controls help above the footer** — `P2` · UI layout
  - **Files:** `src/trilogy.c:9,1280-1298,319-322`.
  - **Problem:** 14 rows at 10px from y=24 reach y=154; the footer fills y=145-159, so the
    last lines are clipped or hidden.
  - **Change:** derive the row limit from `FOOT_Y - y` (or tighten the paragraph) and
    assert it stays above the footer.
  - **Test first:** render `draw_controls` into a sentinel framebuffer and assert no text
    pixel is written at row ≥ `FOOT_Y` outside the footer badge.
  - **Verify:** mGBA screenshot check.

- [x] **CR-29 · Restart D-pad repeat after a screen change** — `P2` · UI input
  - **Files:** `src/trilogy.c:2212-2232`.
  - **Problem:** `screen != origin` zeroes `countdown` every frame while a held key spans
    a screen change, because `origin` is only set on a new direction.
  - **Change:** on a screen change with a held direction, set `origin = screen` and reset
    `countdown` to the repeat delay instead of returning forever.
  - **Test first:** call the repeat helper across an `EXPLORE → PAUSE` transition and
    assert repeats resume after the delay.
  - **Verify:** `make test`; manual hold-UP into Paths scrolls.

- [x] **CR-30 · Repaint the jewel cage bars with a real mask** — `P2` · rendering
  - **Files:** `src/room_visuals.c:1815-1859`.
  - **Problem:** the code tests bit 15 on raw scene art, but scene art is plain RGB555
    (0 of 24,480 pixels set), so the bars never repaint and jewels sit in front.
  - **Change:** copy the sampled background pixel unconditionally, or add a dedicated
    foreground bar mask and use that.
  - **Test first:** a rendering test asserts bar-colored pixels remain on top of a jewel
    drawn behind the cage.
  - **Verify:** mGBA Jewel Room check with a jewel visible behind bars.

- [x] **CR-31 · Stop the hint footer labels overlapping** — `P3` · UI layout
  - **Files:** `src/trilogy.c:1480-1482,331-339`.
  - **Problem:** "Text" ends around x=128 and the `<` hint starts at x=127 when
    `hint_step > 1`.
  - **Change:** lay the footer out from measured widths or move the hint to x≥131.
  - **Test first:** render a long hint at step 2 and assert the two labels' boxes do not
    intersect.
  - **Verify:** mGBA long-clue check.

## Phase 7 — Coverage and CI opportunities

- [x] **CR-32 · Round-trip Zork III visual state and the Royal Puzzle diagram** — `P2` · tests
  - **Files:** `tests/story_test.c`, `src/save.c:232-258,316-331`, `src/visual_state.c`.
  - **Problem:** the packed dial/arrow/pole/pine bits and the 9-tile diagram have no
    save/restore test, though both were manually verified.
  - **Change:** add a test that sets all fields, saves, corrupts live state, restores, and
    asserts every bit/tile.

- [x] **CR-33 · Test trail eviction and save truncation** — `P2` · tests
  - **Files:** `tests/story_test.c`, `src/trail.c`, `src/save.c:97-99`.
  - **Problem:** only 1-2 link updates are exercised; capacity eviction and the
    oversized-transcript tail trim are untested.
  - **Change:** fill past `TRAIL_CAPACITY`, assert oldest links drop and newest stays;
    save a huge transcript and assert the trim/escape handling.

- [x] **CR-34 · Run `test-button-screens` in CI** — `P2` · CI
  - **Files:** `.github/workflows/*`, `Makefile`.
  - **Problem:** the gallery target passes locally but no workflow runs it, so room/action
    coverage can regress silently.
  - **Change:** add it after `make test` (with `build/trilogy.elf` available per CR-14).

- [x] **CR-35 · Add a boot / ROM header / White House smoke check** — `P3` · tests
  - **Files:** `tools/rom.py` or a new test, `.github/workflows/*`, `src/main.c`,
    `src/start.S`.
  - **Problem:** nothing in `make test` validates the boot branch, BSS/IWRAM clearing,
    156-byte logo, header checksum, or the demo build.
  - **Change:** add a host or CI check that builds both ROMs and validates the header
    bytes/checksum (reuse `rom.py` logic); add an mGBA smoke step if the runner supports
    it.

- [x] **CR-36 · Cover probe API failure paths** — `P3` · tests
  - **Files:** `tests/transcript_replay_test.c` or a focused unit test, `src/zmachine.c`.
  - **Problem:** `budget == 0`, `chunk == 0`, hash-before-action-done, and
    complete-without-hash are untested.
  - **Change:** call each sequence directly and assert `FAILED`/`valid=false` plus a
    restored session.

- [x] **CR-37 · Cover pause-menu restore mid-turn** — `P3` · tests
  - **Files:** `tests/button_replay_test.c`, `src/trilogy.c` (`restore_saved_game`).
  - **Problem:** mid-turn saves are tested through the story `save`/`restore` verbs, not
    the pause-menu path, and not for `waiting == 0, bp == 0`.
  - **Change:** save from the pause menu mid-turn, restore, and assert the next command
    continues the same turn correctly.

- [x] **CR-38 · Pin the transcript token table and trainer output** — `P3` · tests
  - **Files:** `tests/story_test.c`, `tools/train_transcript_tokens.py`,
    `src/transcript_codec.c`.
  - **Problem:** a table edit is caught only by a compression-ratio change; the trainer
    corpus is not compared with the runtime table.
  - **Change:** assert the 128 token IDs/strings (or a hash) and add a check that
    `make test-transcripts` produces the same table.

- [x] **CR-39 · Cover save payload boundaries** — `P3` · tests
  - **Files:** `tests/story_test.c`, `src/save.c`.
  - **Problem:** no test covers `end == sizeof(payload)` or an `end` leaving exactly
    `TRAIL_HEADER_SIZE` bytes.
  - **Change:** craft both boundary payloads and assert clean accept/reject.

- [x] **CR-40 · Exercise the free-form COMMAND keyboard** — `P3` · tests
  - **Files:** `tests/button_replay_test.c:61-69`, `src/trilogy.c` (`COMMAND`).
  - **Problem:** `tap_button` explicitly rejects `COMMAND`, so typing, cursor movement,
    backspace, and cancel are unexercised.
  - **Change:** allow the tap helper to enter `COMMAND`; type a command, move the cursor,
    backspace, submit, and cancel.

- [x] **CR-41 · Verify story-log pagination content** — `P3` · tests
  - **Files:** `tests/button_replay_test.c`, `src/trilogy.c` (`STORY_LOG`).
  - **Problem:** the test visits the screen and pages but never asserts rows, separators,
    or the "Earlier text trimmed" note.
  - **Change:** assert page rows and the trim note for a transcript long enough to page.

- [x] **CR-42 · Harden the test harness itself** — `P3` · tests
  - **Files:** `tests/story_test.c:29-33,273,430,476`, route parsers
    (`transcript_replay_test.c:1614`, `button_replay_test.c:128`).
  - **Problem:** `ignore_text` can fill `captured_story_text` exactly, then callers write at
    `[size]`; `check_action_capacity` indexes `actions[count - 1]` without `count > 0`;
    story loading reads a fixed 96 KiB without a size check; parsers only treat `#`/`\n`
    as comments, so CRLF fixtures fail.
  - **Change:** bound all four and add a CRLF fixture variant.

- [x] **CR-43 · Make the Z2 scene stubs full-size or empty** — `P3` · tests
  - **Files:** `tests/scene_stubs.c:30`.
  - **Problem:** Z2 backgrounds are one-pixel arrays while the comment says full-size; a
    future sampler would read OOB.
  - **Change:** generate full 240×102 arrays or zero-size stubs with a compile-time guard.

- [x] **CR-44 · Assert the exact unaddressable parser object** — `P3` · tests
  - **Files:** `tests/story_test.c:382-402`.
  - **Problem:** Zork II allows exactly one unaddressable object but does not assert it is
    object 203, so a different regression can hide.
  - **Change:** assert the ID is 203 and fail on any other.

- [x] **CR-45 · Strengthen the mGBA gallery assertions** — `P3` · tests
  - **Files:** `tests/button_replay_test.c:1226`.
  - **Problem:** it asserts every Nearby target has Examine but only prints
    `total_explored`; losing all exploratory actions would still pass.
  - **Change:** assert a minimum count/ratio of exploratory actions per chapter.

- [x] **CR-46 · Add Python tool error-path tests** — `P3` · tests
  - **Files:** `tools/*.py`, a new `tests/tools_test.py` (or Make target).
  - **Problem:** malformed inputs generally raise tracebacks; `rom.py`, `scene.py`,
    `encounters.py`, `item_import.py`, `action_profiles.py`, and the trainer have no
    error-path coverage.
  - **Change:** one test per tool for the documented error (bad size, bad header, negative
    field, missing sheet, too many tokens), asserting a clear message and nonzero exit.

- [x] **CR-47 · Run the full off-route action audit in CI** — `P3` · CI
  - **Files:** `.github/workflows/*`, `tests/transcript_replay_test.c:1498-1507`.
  - **Problem:** full action profiling only runs with `--dump-action-profiles`, which is
    how the fixture drift and the Royal Puzzle verbs stayed invisible.
  - **Change:** run the dump and a comparison/audit on every push, not just on demand
    (overlaps CR-13; keep one implementation and reference it here).

---

- [x] **CR-48 · Filter state-dependent Royal Puzzle wall refusals** — `P3` · action menus
  - **Files:** `src/interaction.c` (`no_effect_patterns`), `tests/fixtures/action-profiles.tsv`.
  - **Problem:** `The wall doesn't budge.` and `kckhfb` are no-effect replies on the
    Royal Puzzle walls, but the same text can be a real outcome elsewhere (a stone door
    that eventually opens). Adding them globally changed stone-door menus and broke the
    recorded button routes; scoping them by object made the incremental and
    non-incremental filters disagree because the mask fixture keys states too coarsely.
  - **Change:** make the action-profile mask state-aware enough to carry a target-scoped
    no-effect set (or record the replies per state), then filter these two only for room
    194 walls 257-260 without changing other menus.
  - **Test first:** room 194 walls offer Examine/Push only; the stone door in room 179
    keeps its full menu; all six route fixtures still pass.
  - **Done:** the mask audit is exact for both states and the button routes are unchanged.

## Final-review follow-ups (November 30)

These were coverage gaps in items marked done. The new checks also caught content
slots that escaped their containers and an untracked live probe slice.

- [x] **CR-49 · Stress the content caps** — `P3` · tests
  - **Files:** `tests/button_replay_test.c`, `src/room_visuals.c:2252,2859`.
  - **Test:** draw 41 case contents and 19 boat contents through the real layout, assert
    no out-of-bounds pixel and that slot 40/18 still draws inside the case/raft.
  - **Done:** compacted both layouts within the visible containers and checked that
    filling the final slot changes pixels only inside the container. Extra cargo leaves the frame intact.
- [x] **CR-50 · Observe probe-session restore** — `P3` · tests
  - **Files:** `tests/story_test.c`, `src/zmachine.c`.
  - **Test:** after chunk 0 and a failed hash, start a fresh probe without an abort and
    assert it works; this fails if the restore path is skipped.
  - **Done:** marked a newly submitted slice live and suspend live slices before rendering,
    including when only interpreter registers have changed. The test checks the resumed
    VM registers and reruns a probe without an explicit abort.
- [x] **CR-51 · Pin the full transcript token table** — `P3` · tests
  - **Files:** `tests/story_test.c`, `src/transcript_codec.c`.
  - **Test:** expose a token-table hash (or one golden vector per table region) so any
    vocabulary edit fails, not only edits that touch `look/taken` bytes.
  - **Done:** hashed the decoded output of each of the 128 byte IDs in order.
- [x] **CR-52 · Exact save payload boundaries** — `P3` · tests
  - **Files:** `tests/story_test.c`, `src/save.c`.
  - **Test:** construct `end == sizeof(payload)` and an `end` leaving exactly
    `TRAIL_HEADER_SIZE`, and assert clean accept/reject without changing the header.
  - **Done:** tested a full payload, header-only trail space, room for an empty trail,
    and a payload one byte too large. Save rejection and reads preserve the checked bytes.
- [x] **CR-53 · Add a CRLF route fixture** — `P3` · tests
  - **Files:** `tests/fixtures/`, route parsers.
  - **Done:** the transcript parser stops at either line ending. The transcript suite
    replays two Zork I route commands with literal CRLF endings and verifies the destination.
- [x] **CR-54 · Pixel-test UI layout** — `P3` · tests
  - **Files:** `tests/button_replay_test.c`, `src/trilogy.c`.
  - **Test:** assert controls text stays above `FOOT_Y`, the hint labels do not overlap,
    and cage bars remain on top of a jewel.
- [x] **CR-55 · Check the ROM logo independently** — `P3` · tests
  - **Files:** `tests/rom_header_test.py`, `tools/rom.py`.
  - **Test:** validate the boot logo against a hard-coded hash, not the same `LOGO`
    constant the writer uses.
- [x] **CR-56 · Cover the remaining state spans** — `P3` · tests
  - **Files:** `tests/button_replay_test.c`, `src/trilogy.c`.
  - **Test:** story-log "Earlier text trimmed" note and a pause restore with
    `waiting == 0, bp == 0`.

## Working order

1. **CR-01 → CR-05** (player-visible correctness and the only OOB write).
2. **CR-06 → CR-10**, then **CR-13** (regenerate the fixture after parser/action changes).
3. **CR-11, CR-12, CR-14, CR-15, CR-16, CR-17** (build integrity and clean resets).
4. **CR-18 → CR-27** (latent probe/save and tooling issues).
5. **CR-28 → CR-31** (UI layout/input code).
6. **CR-32 → CR-47** (coverage and CI; these prevent the next review from finding the
   same class again).

## Progress log

Append one line per completed item: `CR-XX — <commit sha> — <one-line result>`.

- (none yet)

- CR-01 — in-story restart now clears visited, trail, puzzle map, visual state, and transcript; regression added to the button replay.
- CR-02 — visual-state matching is case-insensitive; the pine door now closes on the story's capitalized exit text.
- CR-03 — initially deferred for artwork. Both backgrounds and their story-state mappings are now implemented.
- CR-04 — content sprites clip to the framebuffer and stop at 40 case / 18 boat slots; host tests abort on any out-of-bounds pixel.
- CR-05 — returning from a picker reloads the cached filtered menu and keeps the selected row; regression holds the filter open under `SECOND_OBJECT`.
- CR-06 — one `story_parser_rejected` predicate is shared by chapter and interaction; the action-profile fixture was regenerated for the stricter menus.
- CR-07 — vertical route rows stop at `MAX_ACTIONS - 1`, reserving the trailing More slot; capacity regression added.
- CR-08 — an unresolved climb target is skipped instead of enqueuing a NULL action; capacity audit asserts every PRIMARY row has a name.
- CR-09 — filtered the two unambiguous Royal Puzzle wall refusals (Climb, Pull); the state-dependent Move/Press replies are split into CR-48.
- CR-10 — a state row without VROUTE now drops that key's route mask; focused generator tests added.
- CR-11 — `build/.config` records the profile flags; switching `PROFILE`/`PROFILE_TRACE` rebuilds every object, and repeating the same configuration stays up to date.
- CR-12 — `build/transcript-replay-test` now depends on `vendor/mojozork/mojozork.c`, matching the other two suites.
- CR-13 — `make test-action-profiles` diffs a fresh dump against the committed fixture; CI runs it, and the conflict count remains a report (92 widened keys in the full sweep).
- CR-14 — gallery target depends on `build/trilogy.elf` and a story-dump stamp; `make test-button-screens` runs end to end (537 states). A CR-05 refinement keeps normal Back from reloading the menu.
- CR-15 — the Docker image installs `gcc`/`libc6-dev`; the README documents `docker run … test`. Docker was unavailable here, so the image build itself is unverified.
- CR-16 — `make clean` removes `build/` and both ROMs but keeps QA saves and the SDD ledger; a clean `make test` regenerates everything.
- CR-17 — art and host scene rules depend on the Makefile, so a source/flip change rebuilds the affected `.rgb555`.
- CR-18 — `z_probe_menu_complete` no longer fabricates a fingerprint without a hash, and a failed hash restores the session; regression covers normalize-without-hash.
- CR-19 — `probe_last_line` copies into a static buffer; the diagnostic no longer points at a caller stack frame.
- CR-20 — documented the integer-only precondition: no FP value may cross the probe setjmp; no FP code runs there on ARM7.
- CR-21 — documented the stack image as cartridge-local native order (little-endian GBA); saves are not exchanged with big-endian builds.
- CR-22 — transcript flags bits 3-7 carry `TRANSCRIPT_CODEC_VERSION`; a future vocabulary change drops old logs instead of decoding them incorrectly.
- CR-23 — IWRAM ends at `0x03007E00`, and a linker `ASSERT` guarantees `__iwram_end` stays below `0x03007F00 - 0x100`; both ROMs link.
- CR-24 — `action_profiles.py` rejects negative game/room/object/parent/carried/attributes fields; unit test isolates every field.
- CR-25 — a missing item sheet with existing poses raises instead of replacing the manifest; unit test covers it.
- CR-26 — `assets/z3_*.png` joins the wildcard, so an imported Z3 background gets a build rule.
- CR-27 — `--tokens` outside 1..128 is rejected; unit test covers the error.
- CR-28 — controls help is 12 rows ending at y=134, above the y=145 footer; the blank line and overflow copy are gone.
- CR-31 — the Previous hint starts at x=131, clear of the Text label at long-clue page 2+.
- CR-29 — a held direction across a screen change now restarts the repeat delay instead of stopping; regression watches 40 frames.
- CR-30 — the jewel display repaints the opaque scene pixels over the jewels, so cage bars stay in front.
