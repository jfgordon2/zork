.DEFAULT_GOAL := all

CLEAN_GOALS := $(filter clean distclean,$(MAKECMDGOALS))
BUILD_GOALS := $(filter-out clean distclean,$(MAKECMDGOALS))
ifneq ($(and $(CLEAN_GOALS),$(BUILD_GOALS)),)
# Finish cleanup before Make reads or generates any build dependencies.
.PHONY: $(MAKECMDGOALS) rebuild-after-clean
$(MAKECMDGOALS): rebuild-after-clean
rebuild-after-clean:
	$(MAKE) $(CLEAN_GOALS)
	$(MAKE) $(BUILD_GOALS)
else
CROSS ?= arm-none-eabi-
PYTHON ?= python3
HOST_CC ?= cc
CC = $(CROSS)gcc
OBJCOPY = $(CROSS)objcopy

# Every background is a row of data/scenes.tsv. tools/scenes.py turns the rows
# into SCENE_RGB and each scene's conversion rule (build/scenes.mk), the scene
# list the C and assembly include (build/scenes.def), and the host test assembly.
# Each rule also depends on a stamp in build/scene-inputs that holds the scene's
# source and mirror flag, so other manifest edits convert no images.
SCENE_MANIFEST = data/scenes.tsv
SCENE_LIST = build/scenes.def
# Every embedded sound is a row of assets/audio/manifest.tsv with a rom_order;
# tools/audio_samples.py writes AUDIO_PCM (build/audio.mk) and the sample list
# that audio_samples.S and audio.c include (build/audio_samples.def).
AUDIO_MANIFEST = assets/audio/manifest.tsv
ifeq ($(CLEAN_GOALS),)
include build/scenes.mk build/audio.mk
endif
ENCOUNTER_ART = assets/encounter-options/imagegen-sprites
ITEM_ART = assets/items
TRILOGY = build/start.o build/trilogy.o build/achievements.o build/hints.o build/ui/widgets.o build/ui/pickers.o build/ui/map_view.o build/ui/settings.o build/ui/pause_menu.o build/ui/achievements_view.o build/ui/hints_view.o build/ui/route_warnings.o build/ui/paths.o build/ui/room_view.o build/ui/control_tips.o build/transcript.o build/story_pages.o build/route_guidance.o build/travel_rules.o build/chapter.o build/text.o build/interaction.o build/menu_filter.o build/save.o build/zmachine.o \
          build/video.o build/font.o build/timers.o build/profile.o build/room_visuals.o build/object_icons.o build/puzzle_map.o build/world_graph.o build/world_map.o \
          build/trilogy-scenes.o build/stories.o build/visual_state.o build/transcript_codec.o \
          build/audio.o build/audio_samples.o $(STORY_RULES:src/%.c=build/%.o)
CFLAGS = -mcpu=arm7tdmi -marm -O2 -std=c11 -Wall -Wextra -Werror \
         -ffreestanding -fno-builtin -ffunction-sections -fdata-sections -MMD -MP
# Profiling ROM: make PROFILE=1 zork-trilogy.gba. Adds the primary-menu
# timing/probe overlay only; normal and VISUAL_QA builds are unchanged.
# The generated stamp makes a configuration switch rebuild every object.
PROFILE_FLAGS := $(if $(PROFILE), -DPROFILE)$(if $(PROFILE_TRACE), -DPROFILE_TRACE)
CFLAGS += $(PROFILE_FLAGS)
CONFIG_STAMP := build/.config
STORY_DUMP_STAMP := build/story-dump/.stamp

.DELETE_ON_ERROR:
.PHONY: all test check-cartridge memory-audit test-tools test-transcripts test-buttons test-golden golden-update test-typed-only typed-only-update menu-routes test-button-screens test-action-profiles regen-action-profiles test-roms rom-budget FORCE clean distclean
all: zork-trilogy.gba

test: test-tools test-golden build/world-graph-test build/world-map-test build/visual-state-test build/transcript-codec-test build/story-test build/transcript-replay-test build/button-replay-test build/route-saves check-cartridge
	build/story-test
	build/transcript-replay-test
	build/button-replay-test
	build/world-graph-test
	build/world-map-test
	build/visual-state-test
	build/transcript-codec-test

test-tools:
	$(PYTHON) tests/action_profiles_test.py
	$(PYTHON) tests/item_import_test.py
	$(PYTHON) tests/tool_errors_test.py
	$(PYTHON) tests/train_tokens_test.py
	$(PYTHON) tests/rom_budget_test.py

test-transcripts: build/transcript-replay-test
	$<

test-buttons: build/button-replay-test
	$<

# The golden trace pins every frame, story reply, transcript, music track, and
# save image along the six controller routes. A change that alters any of them
# fails here; if the change is intended, run `make golden-update` and commit the
# new trace with it, so the diff shows exactly which turns changed.
GOLDEN_TRACE = tests/golden/route-trace.tsv
test-golden: build/button-replay-test
	build/button-replay-test --golden-trace build/route-trace.tsv
	diff -u $(GOLDEN_TRACE) build/route-trace.tsv

# Menu-only winning routes, written from the button routes with every
# Enter command step sent from Paths or a menu instead.
menu-routes: build/button-replay-test
	build/button-replay-test --menu-route 0 7 tests/fixtures/zork1-alternate-button-route.tsv tests/fixtures/zork1-menu-route.tsv
	build/button-replay-test --menu-route 1 4372 tests/fixtures/zork2-button-route.tsv tests/fixtures/zork2-menu-route.tsv
	build/button-replay-test --menu-route 2 15 tests/fixtures/zork3-button-route.tsv tests/fixtures/zork3-menu-route.tsv

golden-update: build/button-replay-test
	@mkdir -p $(dir $(GOLDEN_TRACE))
	build/button-replay-test --golden-trace $(GOLDEN_TRACE)

# Every answer the stories give only to a typed command, against the reviewed
# list: a clue or an outcome with no button fails here. Give it a menu action, or
# run `make typed-only-update` and review the list's diff.
TYPED_ONLY = tests/golden/typed-only.tsv
test-typed-only: build/typed-only-sweep
	$(PYTHON) tools/typed_only.py $< $(TYPED_ONLY) build

typed-only-update: build/typed-only-sweep
	$(PYTHON) tools/typed_only.py $< $(TYPED_ONLY) build --update

test-action-profiles: build/transcript-replay-test
	build/transcript-replay-test --dump-action-profiles build/action-profiles-check.tsv \
		> build/action-profiles-check.log
	diff -u data/action-profiles.tsv build/action-profiles-check.tsv

# The ROM's primary-action menus are built from data/action-profiles.tsv. After a
# change to accepted actions, rewrite it from the stories and review the diff.
regen-action-profiles: build/transcript-replay-test
	build/transcript-replay-test --dump-action-profiles data/action-profiles.tsv \
		> build/action-profiles-regen.log

test-roms: zork-trilogy.gba
	$(PYTHON) tests/rom_header_test.py zork-trilogy.gba

# Section sizes, RAM headroom, and the symbols gba.ld places in IWRAM. CI compares
# a pull request's summary with its base's: `tools/rom_budget.py compare base.json
# build/rom-budget.json`.
rom-budget: build/rom-budget.json
build/rom-budget.json: build/trilogy.elf tools/rom_budget.py
	CROSS=$(CROSS) $(PYTHON) tools/rom_budget.py report $< $@

# Never remove QA checkpoint saves; those are tracked fixtures under qa/.
clean:
	rm -rf build
	rm -f zork-trilogy.gba

distclean: clean
	@find . -name __pycache__ -type d -prune -exec rm -rf {} +

test-button-screens: build/button-replay-test build/trilogy.elf $(STORY_DUMP_STAMP)
	$(PYTHON) qa/mgba-room-gallery/build_plan.py --button-plan > build/button-screen-plan.tsv
	$< build/button-screen-plan.tsv build/button-examine-results.tsv \
		build/button-object-action-results.tsv > build/button-screen-results.tsv

TEST_SOURCES = tests/story_test.c tests/reference_filter.c src/zmachine.c src/save.c src/chapter.c src/text.c src/interaction.c src/menu_filter.c src/puzzle_map.c src/world_graph.c src/world_map.c src/video.c src/font.c src/timers.c src/visual_state.c src/transcript_codec.c
TEST_SOURCES += tests/scene_stubs.c src/story/zork3/clocks.c $(STORY_CORE)
# Each story's room backgrounds, the story state they read, and its action menu
# additions. chapter.c, interaction.c and menu_filter.c call them, so the story
# test links them without the rest of the rules.
STORY_CORE = src/story/core.c $(foreach n,1 2 3,src/story/zork$(n)/scene.c src/story/zork$(n)/actions.c src/story/zork$(n)/sights.c)
# Each story's own rules, reached through chapter_rules (src/story/chapter_rules.h).
STORY_RULES = src/story/chapter_rules.c $(foreach n,1 2 3,src/story/zork$(n)/next_steps.c src/story/zork$(n)/awards.c \
              src/story/zork$(n)/music.c src/story/zork$(n)/travel.c \
              src/story/zork$(n)/room_art.c src/story/zork$(n)/sounds.c src/story/zork$(n)/screens.c \
              src/story/zork$(n)/clocks.c) \
              $(foreach n,1 2 3,src/story/zork$(n)/turns.c) src/story/zork3/puzzle_art.c src/story/zork3/royal_puzzle.c $(STORY_CORE)

# Each host build also writes build/<name>.deps, the headers and other files its C
# sources include, so a change to any of them rebuilds it with no list kept here.
# Only files a build generates are named below, so they exist before it compiles.
# Omit only the C files passed to the compiler. Each rule already lists those
# files, which lets a source be renamed or removed. Included C files such as
# vendor/mojozork/mojozork.c still need to be tracked.
# $(call host_deps,flags,sources)
host_deps = $(HOST_CC) $(1) -MM -MP -MT $@ $(filter %.c,$(2)) | \
	awk -v sources="$(filter %.c,$(2))" '\
	BEGIN { n = split(sources, names); for (i = 1; i <= n; i++) input[names[i]] = 1 } \
	{ out = ""; for (i = 1; i <= NF; i++) if (!($$i in input)) out = out (out == "" ? "" : " ") $$i; print out }' > $@.deps
HOST_DEPS = build/world-graph-test build/world-map-test build/visual-state-test \
            build/transcript-codec-test build/route-saves build/story-test \
            build/transcript-replay-test build/trilogy-qa.o build/button-replay-test build/typed-only-sweep \
            build/memory-audit
-include $(HOST_DEPS:=.deps)
# A build with no list yet is rebuilt once, so its list exists from then on.
$(foreach target,$(HOST_DEPS),$(if $(wildcard $(target).deps),,$(eval $(target): FORCE)))

# Everything the cartridge links except trilogy.c (built on its own as
# build/trilogy-qa.o) and the assembly, for the host tests that run the whole app.
HOST_APP_SOURCES = tests/story_stubs.c src/audio.c src/zmachine.c src/chapter.c src/text.c \
                   src/achievements.c src/hints.c $(STORY_RULES) src/ui/widgets.c src/ui/pickers.c src/ui/map_view.c \
                   src/ui/settings.c src/ui/pause_menu.c src/ui/achievements_view.c src/ui/hints_view.c \
                   src/ui/route_warnings.c src/ui/paths.c src/ui/room_view.c src/ui/control_tips.c \
                   src/transcript.c src/story_pages.c src/route_guidance.c src/travel_rules.c src/interaction.c src/menu_filter.c src/room_visuals.c src/object_icons.c \
                   src/visual_state.c src/save.c src/puzzle_map.c src/world_graph.c src/world_map.c src/video.c \
                   src/font.c src/timers.c src/transcript_codec.c
# What those host tests link or include that a build generates.
HOST_APP_INPUTS = build/trilogy-qa.o build/trilogy-scenes-host.o build/action_profiles.inc build/invisiclues.inc \
                  build/royal_puzzle.inc build/encounter_art.h build/item_art.h $(SCENE_LIST)
HOST_APP_FLAGS = -O2 -std=c11 -Wall -Wextra -Werror -fno-builtin -DVISUAL_QA -Isrc -Ibuild

WORLD_GRAPH_TEST_SOURCES = tests/world_graph_test.c src/world_graph.c
build/world-graph-test: $(WORLD_GRAPH_TEST_SOURCES) | build
	$(HOST_CC) -O2 -std=c11 -Wall -Wextra -Werror -Isrc $(WORLD_GRAPH_TEST_SOURCES) -o $@
	$(call host_deps,-Isrc,$(WORLD_GRAPH_TEST_SOURCES))

WORLD_MAP_TEST_SOURCES = tests/world_map_test.c src/world_map.c src/world_graph.c src/video.c src/font.c src/timers.c
build/world-map-test: $(WORLD_MAP_TEST_SOURCES) | build
	$(HOST_CC) -O2 -std=c11 -Wall -Wextra -Werror -Isrc $(WORLD_MAP_TEST_SOURCES) -o $@
	$(call host_deps,-Isrc,$(WORLD_MAP_TEST_SOURCES))

VISUAL_STATE_TEST_SOURCES = tests/visual_state_test.c tests/route_text.c src/visual_state.c src/zmachine.c src/text.c \
                            $(foreach n,1 2 3,src/story/zork$(n)/sights.c)
build/visual-state-test: $(VISUAL_STATE_TEST_SOURCES) | build
	$(HOST_CC) -O2 -std=c11 -Wall -Wextra -Werror -Isrc $(VISUAL_STATE_TEST_SOURCES) -o $@
	$(call host_deps,-Isrc,$(VISUAL_STATE_TEST_SOURCES))

TRANSCRIPT_CODEC_TEST_SOURCES = tests/transcript_codec_test.c tests/route_text.c src/transcript_codec.c src/zmachine.c
build/transcript-codec-test: $(TRANSCRIPT_CODEC_TEST_SOURCES) | build
	$(HOST_CC) -O2 -std=c11 -Wall -Wextra -Werror -Isrc $(TRANSCRIPT_CODEC_TEST_SOURCES) -o $@
	$(call host_deps,-Isrc,$(TRANSCRIPT_CODEC_TEST_SOURCES))

# Builds the gallery's checkpoint saves (qa/mgba-room-gallery/checkpoints). make test
# only builds it, so a save change that breaks it shows up here.
ROUTE_SAVES_SOURCES = qa/mgba-room-gallery/route_saves.c src/zmachine.c src/save.c src/world_graph.c \
                      src/visual_state.c src/text.c $(foreach n,1 2 3,src/story/zork$(n)/sights.c)
build/route-saves: $(ROUTE_SAVES_SOURCES) | build
	$(HOST_CC) -O2 -std=c11 -Wall -Wextra -Werror -Isrc $(ROUTE_SAVES_SOURCES) -o $@
	$(call host_deps,-Isrc,$(ROUTE_SAVES_SOURCES))

build/story-test: $(TEST_SOURCES) build/action_profiles.inc $(SCENE_LIST) | build
	$(HOST_CC) -O2 -std=c11 -Wall -Wextra -Werror -fno-builtin -Isrc -Ibuild $(TEST_SOURCES) -o $@
	$(call host_deps,-Isrc -Ibuild,$(TEST_SOURCES))

TRANSCRIPT_SUITES = $(wildcard tests/transcript_replay/*.c) tests/reference_filter.c
build/transcript-replay-test: $(TRANSCRIPT_SUITES) tests/fixtures/zork1-winning-route.tsv \
	                             tests/fixtures/zork2-winning-route.tsv tests/fixtures/zork3-winning-route.tsv \
	                             $(HOST_APP_SOURCES) $(HOST_APP_INPUTS) stories/zork1.z3 stories/zork2.z3 stories/zork3.z3 | build
	$(HOST_CC) $(HOST_APP_FLAGS) $(TRANSCRIPT_SUITES) $(HOST_APP_SOURCES) \
		build/trilogy-scenes-host.o build/trilogy-qa.o -o $@
	$(call host_deps,-DVISUAL_QA -Isrc -Ibuild,$(TRANSCRIPT_SUITES) $(HOST_APP_SOURCES))

TYPED_ONLY_SOURCES = tests/typed_only_sweep.c tests/transcript_replay/harness.c
build/typed-only-sweep: $(TYPED_ONLY_SOURCES) $(HOST_APP_SOURCES) $(HOST_APP_INPUTS) | build
	$(HOST_CC) $(HOST_APP_FLAGS) $(TYPED_ONLY_SOURCES) $(HOST_APP_SOURCES) \
		build/trilogy-scenes-host.o build/trilogy-qa.o -o $@
	$(call host_deps,-DVISUAL_QA -Isrc -Ibuild,$(TYPED_ONLY_SOURCES) $(HOST_APP_SOURCES))

build/trilogy-qa.o: src/trilogy.c | build
	$(HOST_CC) $(HOST_APP_FLAGS) -Dmain=trilogy_qa_main -c $< -o $@
	$(call host_deps,-DVISUAL_QA -Isrc -Ibuild,$<)

build/trilogy.o: CFLAGS += -Ibuild
build/hints.o: CFLAGS += -Ibuild
build/hints.o: build/invisiclues.inc

INVISICLUES_GUIDES = stories/hints/zork1.json stories/hints/zork2.json stories/hints/zork3.json
build/invisiclues.inc: tools/invisiclues.py src/font.c stories/hints/context.tsv stories/hints/cartridge.json $(INVISICLUES_GUIDES) | build
	$(PYTHON) tools/invisiclues.py $@ stories/hints/context.tsv stories/hints/cartridge.json $(INVISICLUES_GUIDES)

BUTTON_SUITES = $(wildcard tests/button_replay/*.c)
BUTTON_TEST_SOURCES = $(BUTTON_SUITES) $(HOST_APP_SOURCES)

build/button-replay-test: $(BUTTON_TEST_SOURCES) $(HOST_APP_INPUTS) | build
	$(HOST_CC) $(HOST_APP_FLAGS) $(BUTTON_TEST_SOURCES) build/trilogy-scenes-host.o build/trilogy-qa.o -o $@
	$(call host_deps,-DVISUAL_QA -Isrc -Ibuild,$(BUTTON_TEST_SOURCES))

# Counts how the interpreter reads story memory over the six winning routes.
memory-audit: build/memory-audit
	build/memory-audit --memory-audit

build/memory-audit: $(BUTTON_TEST_SOURCES) $(HOST_APP_INPUTS) | build
	$(HOST_CC) $(HOST_APP_FLAGS) -DZ_MEMORY_AUDIT $(BUTTON_TEST_SOURCES) build/trilogy-scenes-host.o build/trilogy-qa.o -o $@
	$(call host_deps,-DVISUAL_QA -DZ_MEMORY_AUDIT -Isrc -Ibuild,$(BUTTON_TEST_SOURCES))

# Refresh existing dependency lists when the build rules change.
$(HOST_DEPS): Makefile

zork-trilogy.gba: build/trilogy.elf tools/rom.py
	$(OBJCOPY) -O binary $< $@
	$(PYTHON) tools/rom.py $@

build/trilogy.elf: $(TRILOGY) src/gba.ld
	$(CC) -mcpu=arm7tdmi -marm -nostdlib -T src/gba.ld -Wl,--gc-sections $(TRILOGY) -o $@

build/zmachine.o: vendor/mojozork/mojozork.c

build/audio.o: CFLAGS += -Ibuild
build/audio.o: build/audio_samples.def
build/audio_samples.o: src/audio_samples.S build/audio_samples.def $(AUDIO_PCM) $(CONFIG_STAMP) | build
	$(CC) -mcpu=arm7tdmi -marm -Ibuild -c $< -o $@

# The make that ships with macOS (3.81) uses the first rule that matches, not the
# most specific, so the general rule below can build build/ui and build/story
# objects too; it creates their folder for that reason.
build/ui/%.o: src/ui/%.c $(CONFIG_STAMP) | build/ui
	$(CC) $(CFLAGS) -c $< -o $@

build/story/%.o: src/story/%.c $(CONFIG_STAMP) | build
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -c $< -o $@

build/%.o: src/%.c $(CONFIG_STAMP) | build
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -c $< -o $@

build/%.o: src/%.S $(CONFIG_STAMP) | build
	$(CC) -mcpu=arm7tdmi -marm -c $< -o $@

$(CONFIG_STAMP): FORCE | build
	@printf '%s\n' '$(PROFILE_FLAGS)' > $@.tmp
	@if cmp -s $@.tmp $@; then rm -f $@.tmp; else mv $@.tmp $@; fi

$(STORY_DUMP_STAMP): stories/zork1.z3 stories/zork2.z3 stories/zork3.z3 tools/dump_rooms.py | build
	$(PYTHON) tools/dump_rooms.py
	@touch $@

FORCE:

# The cartridge's C sources, compiled with the host compiler as the cartridge
# build compiles them (freestanding, no QA hooks), plain and in both profiling
# settings. Without devkitARM this catches what only the cartridge build would,
# such as a helper that is static there and used before its definition. Each
# source leaves a stamp and a header list, so only changed files compile again.
CARTRIDGE_SOURCES = $(wildcard $(patsubst build/%.o,src/%.c,$(TRILOGY)))
CARTRIDGE_GENERATED = build/action_profiles.inc build/encounter_art.h build/item_art.h \
                      build/audio_samples.def build/invisiclues.inc build/royal_puzzle.inc $(SCENE_LIST)
CARTRIDGE_CHECK_FLAGS = -std=c11 -O2 -Wall -Wextra -Werror -ffreestanding -fno-builtin -Ibuild
CARTRIDGE_CHECKS = $(foreach setting,plain profile trace,$(CARTRIDGE_SOURCES:src/%.c=build/cartridge-check/$(setting)/%.ok))
check-cartridge: $(CARTRIDGE_CHECKS)
	@echo "cartridge sources compile: $(words $(CARTRIDGE_SOURCES)) files, plain and profiling."
build/cartridge-check/plain/%.ok: src/%.c $(CARTRIDGE_GENERATED)
	@mkdir -p $(@D)
	$(HOST_CC) $(CARTRIDGE_CHECK_FLAGS) -MMD -MP -MT $@ -MF $(@:.ok=.d) -c $< -o /dev/null
	@touch $@
build/cartridge-check/profile/%.ok: src/%.c $(CARTRIDGE_GENERATED)
	@mkdir -p $(@D)
	$(HOST_CC) $(CARTRIDGE_CHECK_FLAGS) -DPROFILE -MMD -MP -MT $@ -MF $(@:.ok=.d) -c $< -o /dev/null
	@touch $@
build/cartridge-check/trace/%.ok: src/%.c $(CARTRIDGE_GENERATED)
	@mkdir -p $(@D)
	$(HOST_CC) $(CARTRIDGE_CHECK_FLAGS) -DPROFILE -DPROFILE_TRACE -MMD -MP -MT $@ -MF $(@:.ok=.d) -c $< -o /dev/null
	@touch $@
-include $(CARTRIDGE_CHECKS:.ok=.d)

build/menu_filter.o: CFLAGS += -Ibuild
build/menu_filter.o: build/action_profiles.inc

build/action_profiles.inc: data/action-profiles.tsv tools/action_profiles.py src/action_probe_verbs.def | build
	$(PYTHON) tools/action_profiles.py data/action-profiles.tsv $@ src/action_probe_verbs.def

build/room_visuals.o: CFLAGS += -Ibuild
build/room_visuals.o: build/encounter_art.h build/item_art.h $(SCENE_LIST)
build/story/zork%/room_art.o build/story/zork%/scene.o: CFLAGS += -Ibuild
build/story/zork%/scene.o: $(SCENE_LIST)
build/story/zork%/room_art.o: build/encounter_art.h build/item_art.h $(SCENE_LIST)
build/story/zork3/puzzle_art.o: CFLAGS += -Ibuild
build/story/zork3/puzzle_art.o: build/encounter_art.h build/item_art.h
build/story/zork3/royal_puzzle.o: CFLAGS += -Ibuild
build/story/zork3/royal_puzzle.o: build/royal_puzzle.inc
build/chapter.o: CFLAGS += -Ibuild
build/chapter.o: $(SCENE_LIST)

# The Royal Puzzle positions that can still be won, found by searching them all.
build/royal-puzzle: tools/royal_puzzle.c src/story/zork3/royal_puzzle.h | build
	$(HOST_CC) -O2 -std=c11 -Wall -Wextra -Werror $< -o $@
build/royal_puzzle.inc: build/royal-puzzle
	$< $@

build/encounter_art.h: $(ENCOUNTER_ART)/frames.json $(wildcard $(ENCOUNTER_ART)/*.png) tools/encounters.py | build
	$(PYTHON) tools/encounters.py $< $@

build/item_art.h: $(ITEM_ART)/frames.json $(wildcard $(ITEM_ART)/*.png) tools/encounters.py | build
	$(PYTHON) tools/encounters.py $< $@

build/scenes.mk: tools/scenes.py $(SCENE_MANIFEST) | build
	$(PYTHON) tools/scenes.py make $@
build/scenes.def: tools/scenes.py $(SCENE_MANIFEST) data/item-floors.tsv | build
	$(PYTHON) tools/scenes.py def $@
build/audio.mk: tools/audio_samples.py $(AUDIO_MANIFEST) | build
	$(PYTHON) tools/audio_samples.py make $@
build/audio_samples.def: tools/audio_samples.py $(AUDIO_MANIFEST) | build
	$(PYTHON) tools/audio_samples.py def $@

build/trilogy-scenes.o: src/scenes.S $(SCENE_LIST) $(SCENE_RGB) | build
	$(CC) -mcpu=arm7tdmi -marm -Ibuild -c $< -o $@
build/trilogy-scenes-host.S: tools/scenes.py $(SCENE_MANIFEST) $(SCENE_RGB) | build
	$(PYTHON) tools/scenes.py host $@
build/trilogy-scenes-host.o: build/trilogy-scenes-host.S
	$(HOST_CC) -c $< -o $@

build/stories.o: stories/zork1.z3 stories/zork2.z3 stories/zork3.z3

build/%.rgb555: assets/%.png tools/scene.py Makefile | build
	$(PYTHON) tools/scene.py $< $@

build:
	mkdir -p $@

build/ui: | build
	mkdir -p $@

-include $(TRILOGY:.o=.d)

endif
