CROSS ?= arm-none-eabi-
PYTHON ?= python3
HOST_CC ?= cc
CC = $(CROSS)gcc
OBJCOPY = $(CROSS)objcopy

SCENES = west north south rear kitchen living living_moved cellar
EXTRA_SCENES = barrow stairway cavern water hall forest troll_room riddle_room riddle_room_open mirror_room_v2 \
               canyon dam egyptian carousel tea lake_shore jewel_room \
               treasure_room atlantis great_cavern workroom cliff_ledge_upper_shelf flathead_ocean \
               cyclops_room aragain_falls end_of_rainbow pentagram_room menhir_room flathead_ship \
               dragon_room robot_machine land_of_shadow dungeon_entrance aquarium aquarium_broken \
               bank_vault bank_small_room bank_depository cerberus_room crypt_anteroom crypt_anteroom_open \
               hades hades_inside engravings cliff_top cliff_base junction technology_museum \
               museum_entrance museum_entrance_open
ART = $(SCENES:%=build/%.rgb555)
EXTRA_SCENES += $(patsubst assets/%.png,%,$(wildcard assets/z1_*.png assets/z2_*.png assets/z3_*.png))
Z3_SCENES = z3_aqueduct z3_aqueduct_view z3_barren_area z3_beam_room z3_button_room \
            z3_creepy_crawl z3_crystal_grotto z3_damp_passage z3_dead_end z3_east_corridor \
            z3_endless_stair z3_foggy_room z3_great_door z3_guardian_hallway_v3 \
            z3_hairpin_loop z3_high_arch z3_jewel_unfinished z3_key_room z3_ladder_bottom \
            z3_ladder_top z3_lake_surface z3_marble_hall z3_marble_hall_prison_open \
            z3_mine_dead_end z3_mirror_hall_closed z3_mirror_hall_open z3_narrow_corridor z3_narrow_mirror \
            z3_narrow_mirror_guardians z3_narrow_mirror_guardians_north z3_parapet \
            z3_prison_cell_bronze z3_prison_cell_closed z3_prison_cell_open z3_puzzle_room \
            z3_royal_hall z3_royal_puzzle_entrance z3_scenic_vista z3_shadow_cliff z3_land_of_shadow_69 \
            z3_land_of_shadow_30 z3_land_of_shadow_63 z3_land_of_shadow_123 z3_museum_cleft z3_museum_cleft_open z3_great_door_cleft \
            z3_side_room z3_south_corridor z3_south_shore z3_technology_unfinished \
            z3_tight_squeeze z3_timber_room z3_treasury z3_underwater z3_water_slide z3_west_shore
EXTRA_SCENES += $(Z3_SCENES)
MIRROR_SCENES = z3_narrow_mirror_west z3_narrow_mirror_guardians_west z3_narrow_mirror_guardians_north_west z3_west_corridor
EXTRA_SCENES += $(MIRROR_SCENES)
EXTRA_ART = $(EXTRA_SCENES:%=build/%.rgb555)
ENCOUNTER_ART = assets/encounter-options/imagegen-sprites
ITEM_ART = assets/items
TRILOGY = build/start.o build/trilogy.o build/chapter.o build/text.o build/interaction.o build/save.o build/zmachine.o \
          build/video.o build/room_visuals.o build/puzzle_map.o build/world_graph.o build/world_map.o \
          build/trilogy-scenes.o build/stories.o build/visual_state.o build/transcript_codec.o \
          build/audio.o build/audio_samples.o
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
.PHONY: all test memory-audit test-tools test-transcripts test-buttons test-golden golden-update test-button-screens test-action-profiles regen-action-profiles test-roms rom-budget FORCE clean distclean
all: zork-trilogy.gba

test: test-tools test-golden build/world-graph-test build/world-map-test build/story-test build/transcript-replay-test build/button-replay-test
	build/story-test
	build/transcript-replay-test
	build/button-replay-test
	build/world-graph-test
	build/world-map-test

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

golden-update: build/button-replay-test
	@mkdir -p $(dir $(GOLDEN_TRACE))
	build/button-replay-test --golden-trace $(GOLDEN_TRACE)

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

TEST_SOURCES = tests/story_test.c src/zmachine.c src/save.c src/chapter.c src/text.c src/interaction.c src/puzzle_map.c src/world_graph.c src/world_map.c src/video.c src/visual_state.c src/transcript_codec.c
TEST_SOURCES += tests/scene_stubs.c tests/z3_scene_stubs.c
STORY_IDS = src/story/attributes.h src/story/zork1/ids.h src/story/zork2/ids.h src/story/zork3/ids.h
TEST_HEADERS = $(STORY_IDS) src/zmachine.h src/save.h src/chapter.h src/text.h src/interaction.h src/action_probe_verbs.def src/puzzle_map.h src/video.h src/world_graph.h src/world_map.h src/visual_state.h src/transcript_codec.h
TEST_HEADERS += src/ui/theme.h src/zork1_scenes.h src/zork1_scenes.def src/zork2_scenes.h src/zork2_scenes.def src/difficulty.h

build/world-graph-test: tests/world_graph_test.c src/world_graph.c src/world_graph.h | build
	$(HOST_CC) -O2 -std=c11 -Wall -Wextra -Werror -Isrc tests/world_graph_test.c src/world_graph.c -o $@

build/world-map-test: tests/world_map_test.c src/world_map.c src/world_map.h src/world_graph.c src/world_graph.h src/video.c src/video.h | build
	$(HOST_CC) -O2 -std=c11 -Wall -Wextra -Werror -Isrc tests/world_map_test.c src/world_map.c src/world_graph.c src/video.c -o $@

build/story-test: $(TEST_SOURCES) $(TEST_HEADERS) build/action_profiles.inc vendor/mojozork/mojozork.c | build
	$(HOST_CC) -O2 -std=c11 -Wall -Wextra -Werror -fno-builtin -Isrc -Ibuild $(TEST_SOURCES) -o $@

build/transcript-replay-test: tests/transcript_replay_test.c tests/fixtures/zork1-winning-route.tsv \
	                             tests/fixtures/zork2-winning-route.tsv tests/fixtures/zork3-winning-route.tsv \
	                             build/action_profiles.inc \
	                             src/zmachine.c src/zmachine.h src/chapter.c src/chapter.h src/text.c src/text.h $(STORY_IDS) src/interaction.c src/interaction.h src/action_probe_verbs.def \
	                             src/save.c src/difficulty.h src/puzzle_map.c src/world_graph.c src/world_map.c build/trilogy-qa.o \
	                             src/room_visuals.c src/room_visuals.h src/visual_state.c src/visual_state.h \
	                             src/video.c src/video.h src/transcript_codec.c src/transcript_codec.h \
	                             tests/story_stubs.c src/audio.c src/audio.h build/trilogy-scenes-host.o build/encounter_art.h build/item_art.h \
	                             vendor/mojozork/mojozork.c \
	                             stories/zork1.z3 stories/zork2.z3 stories/zork3.z3 | build
	$(HOST_CC) -O2 -std=c11 -Wall -Wextra -Werror -fno-builtin -DVISUAL_QA -Isrc -Ibuild \
		tests/transcript_replay_test.c src/zmachine.c src/chapter.c src/text.c src/interaction.c src/room_visuals.c src/visual_state.c \
		src/save.c src/puzzle_map.c src/world_graph.c src/world_map.c src/video.c src/transcript_codec.c \
		tests/story_stubs.c src/audio.c build/trilogy-scenes-host.o build/trilogy-qa.o -o $@

build/trilogy-qa.o: src/trilogy.c src/text.h src/ui/theme.h src/audio.h src/room_visuals.h src/chapter.h $(STORY_IDS) src/interaction.h src/video.h \
	                  src/save.h src/world_graph.h src/world_map.h src/puzzle_map.h src/visual_state.h \
	                  src/transcript_codec.h | build
	$(HOST_CC) -O2 -std=c11 -Wall -Wextra -Werror -fno-builtin -DVISUAL_QA \
		-Dmain=trilogy_qa_main -Isrc -Ibuild -c $< -o $@

build/trilogy.o: CFLAGS += -Ibuild
build/trilogy.o build/trilogy-qa.o build/button-replay-test: build/invisiclues.inc src/achievements.inc src/achievement_catalog.def

INVISICLUES_GUIDES = stories/hints/zork1.json stories/hints/zork2.json stories/hints/zork3.json
build/invisiclues.inc: tools/invisiclues.py stories/hints/context.tsv $(INVISICLUES_GUIDES) | build
	$(PYTHON) tools/invisiclues.py $@ stories/hints/context.tsv $(INVISICLUES_GUIDES)

BUTTON_TEST_SOURCES = tests/button_replay_test.c tests/story_stubs.c src/audio.c src/zmachine.c src/chapter.c src/text.c \
                      src/interaction.c src/room_visuals.c src/visual_state.c src/save.c src/puzzle_map.c \
                      src/world_graph.c src/world_map.c src/video.c src/transcript_codec.c

build/button-replay-test: $(BUTTON_TEST_SOURCES) $(TEST_HEADERS) src/trilogy.c src/room_visuals.h src/audio.h \
                          build/action_profiles.inc build/trilogy-scenes-host.o build/encounter_art.h \
                          build/item_art.h vendor/mojozork/mojozork.c | build
	$(HOST_CC) -O2 -std=c11 -Wall -Wextra -Werror -fno-builtin -DVISUAL_QA -Isrc -Ibuild \
		$(BUTTON_TEST_SOURCES) build/trilogy-scenes-host.o -o $@

# Counts how the interpreter reads story memory over the six winning routes.
memory-audit: build/memory-audit
	build/memory-audit --memory-audit

build/memory-audit: $(BUTTON_TEST_SOURCES) $(TEST_HEADERS) src/trilogy.c src/room_visuals.h src/audio.h \
                    build/action_profiles.inc build/trilogy-scenes-host.o build/encounter_art.h \
                    build/item_art.h build/invisiclues.inc src/achievements.inc src/achievement_catalog.def \
                    vendor/mojozork/mojozork.c | build
	$(HOST_CC) -O2 -std=c11 -Wall -Wextra -Werror -fno-builtin -DVISUAL_QA -DZ_MEMORY_AUDIT -Isrc -Ibuild \
		$(BUTTON_TEST_SOURCES) build/trilogy-scenes-host.o -o $@

zork-trilogy.gba: build/trilogy.elf tools/rom.py
	$(OBJCOPY) -O binary $< $@
	$(PYTHON) tools/rom.py $@

build/trilogy.elf: $(TRILOGY) src/gba.ld
	$(CC) -mcpu=arm7tdmi -marm -nostdlib -T src/gba.ld -Wl,--gc-sections $(TRILOGY) -o $@

build/zmachine.o: vendor/mojozork/mojozork.c

build/audio_samples.o: assets/audio/title.pcm assets/audio/cave.pcm assets/audio/forest.pcm \
    assets/audio/ominous.pcm assets/audio/mirror.pcm assets/audio/click.pcm assets/audio/tick.pcm \
    assets/audio/roar.pcm assets/audio/echo.pcm assets/audio/pickup.pcm assets/audio/latch.pcm \
    assets/audio/mat.pcm assets/audio/wall.pcm assets/audio/ignition.pcm assets/audio/victory.pcm \
    assets/audio/book.pcm assets/audio/cyclops_sleep.pcm assets/audio/cyclops_flee.pcm \
    assets/audio/bat.pcm assets/audio/glass.pcm assets/audio/troll_hit.pcm \
    assets/audio/troll_defeat.pcm assets/audio/dragon_finale.pcm assets/audio/death.pcm assets/audio/revival.pcm \
    assets/audio/dam.pcm assets/audio/leak.pcm assets/audio/spell.pcm assets/audio/blast.pcm assets/audio/well.pcm \
    assets/audio/beam.pcm assets/audio/mirror_rotate.pcm assets/audio/demon.pcm \
    assets/audio/tether.pcm assets/audio/collar.pcm assets/audio/fusion.pcm assets/audio/banish.pcm \
    assets/audio/lake.pcm assets/audio/slide.pcm assets/audio/hood_hit.pcm assets/audio/hood_reveal.pcm \
    assets/audio/cage.pcm assets/audio/candles.pcm assets/audio/gnome.pcm \
    assets/audio/drop.pcm assets/audio/gem.pcm assets/audio/stand.pcm \
    assets/audio/lock.pcm assets/audio/match.pcm assets/audio/fuse.pcm assets/audio/lamp.pcm \
    assets/audio/coins.pcm assets/audio/egg.pcm assets/audio/jewel.pcm assets/audio/menhir.pcm \
    assets/audio/quake.pcm assets/audio/chest.pcm assets/audio/time_travel.pcm assets/audio/knock.pcm \
    assets/audio/page.pcm assets/audio/hint.pcm assets/audio/saved.pcm assets/audio/error.pcm \
    assets/audio/manual.pcm assets/audio/colored_book.pcm assets/audio/ancient_book.pcm \
    assets/audio/troll_arrival.pcm assets/audio/thief_injury.pcm assets/audio/dragon_pursuit.pcm \
    assets/audio/riddle.pcm assets/audio/trap_door.pcm assets/audio/mailbox.pcm \
    assets/audio/robot_machine.pcm assets/audio/rope.pcm assets/audio/secret.pcm \
    assets/audio/thief_hit.pcm assets/audio/violin.pcm assets/audio/tool.pcm \
    assets/audio/container.pcm assets/audio/vial.pcm assets/audio/cloth.pcm \
    assets/audio/cyclops_arrival.pcm assets/audio/cerberus_arrival.pcm \
    assets/audio/fill.pcm assets/audio/drink.pcm assets/audio/panel.pcm assets/audio/send.pcm \
    assets/audio/wreck.pcm assets/audio/thief_arrival.pcm assets/audio/rockfall.pcm assets/audio/back.pcm \
    assets/audio/water.pcm assets/audio/pool_hiss.pcm assets/audio/hades_bell.pcm \
    assets/audio/house.pcm assets/audio/balloon.pcm assets/audio/volcano.pcm \
    assets/audio/museum.pcm assets/audio/still_water.pcm \
    assets/audio/balloon_lift.pcm assets/audio/balloon_land.pcm assets/audio/carousel.pcm \
    assets/audio/cell_door.pcm assets/audio/thief_defeat.pcm \
    assets/audio/mine_ambience.pcm assets/audio/bank_theme.pcm assets/audio/wizard_theme.pcm \
    assets/audio/aragain_falls.pcm assets/audio/mine_basket.pcm assets/audio/repellent.pcm \
    assets/audio/puzzle_ladder.pcm assets/audio/underwater.pcm assets/audio/ocean.pcm \
    assets/audio/machinery.pcm assets/audio/puzzle_ambience.pcm assets/audio/maze_ambience.pcm \
    assets/audio/angled_theme.pcm assets/audio/dive.pcm assets/audio/surface.pcm \
    assets/audio/diamond_machine.pcm assets/audio/trophy_deposit.pcm \
    assets/audio/ice_caverns.pcm assets/audio/royal_theme.pcm assets/audio/endless_stair.pcm \
    assets/audio/rainbow.pcm assets/audio/sword_glow.pcm \
    assets/audio/pit_fire.pcm assets/audio/canyon_wind.pcm \
    assets/audio/parapet_dial.pcm assets/audio/parapet_button.pcm assets/audio/encounter.pcm

build/%.o: src/%.c $(CONFIG_STAMP) | build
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

build/interaction.o: CFLAGS += -Ibuild
build/interaction.o: build/action_profiles.inc

build/action_profiles.inc: data/action-profiles.tsv tools/action_profiles.py src/action_probe_verbs.def | build
	$(PYTHON) tools/action_profiles.py data/action-profiles.tsv $@ src/action_probe_verbs.def

build/room_visuals.o: CFLAGS += -Ibuild
build/room_visuals.o: build/encounter_art.h build/item_art.h

build/encounter_art.h: $(ENCOUNTER_ART)/frames.json $(wildcard $(ENCOUNTER_ART)/*.png) tools/encounters.py | build
	$(PYTHON) tools/encounters.py $< $@

build/item_art.h: $(ITEM_ART)/frames.json $(wildcard $(ITEM_ART)/*.png) tools/encounters.py | build
	$(PYTHON) tools/encounters.py $< $@

build/trilogy-scenes.o: src/scenes.S Makefile src/zork1_scenes.def src/zork2_scenes.def $(ART) $(EXTRA_ART) | build
	$(CC) -mcpu=arm7tdmi -marm -c $< -o $@
build/trilogy-scenes-host.S: tools/host_scenes.py src/scenes.S src/zork1_scenes.def src/zork2_scenes.def $(ART) $(EXTRA_ART) Makefile | build
	$(PYTHON) tools/host_scenes.py $@
build/trilogy-scenes-host.o: build/trilogy-scenes-host.S
	$(HOST_CC) -c $< -o $@

build/stories.o: stories/zork1.z3 stories/zork2.z3 stories/zork3.z3

build/%.rgb555: assets/%.png tools/scene.py Makefile | build
	$(PYTHON) tools/scene.py $< $@

build/z3_narrow_mirror_west.rgb555: assets/z3_narrow_mirror.png tools/scene.py Makefile | build
	$(PYTHON) tools/scene.py --flip-horizontal $< $@

build/z3_narrow_mirror_guardians_west.rgb555: assets/z3_narrow_mirror_guardians.png tools/scene.py Makefile | build
	$(PYTHON) tools/scene.py --flip-horizontal $< $@

build/z3_narrow_mirror_guardians_north_west.rgb555: assets/z3_narrow_mirror_guardians_north.png tools/scene.py Makefile | build
	$(PYTHON) tools/scene.py --flip-horizontal $< $@

build/z3_west_corridor.rgb555: assets/z3_east_corridor.png tools/scene.py Makefile | build
	$(PYTHON) tools/scene.py --flip-horizontal $< $@

build:
	mkdir -p $@

-include $(TRILOGY:.o=.d)
