// The six winning button routes, the golden trace, and the route guidance each passage gives.

#include "button_replay.h"
#include "scenes.h"
#include "story/zork1/ids.h"
#include "story/zork2/ids.h"
#include "story/zork3/ids.h"

// The bytes Start -> Save game would write now, into an otherwise empty SRAM.
static uint32_t golden_save(void) {
    static uint8_t image[SRAM_SIZE];
    memset(image, 0, sizeof image);
    RunState run = current_run();
    if (!save_write(image, here.chapter, &run)) return 0;
    return fnv1a(FNV_OFFSET, image, sizeof image);
}

static void golden_row(const char *route, unsigned line, const char *command) {
    if (!golden) return;
    const char *name = strrchr(route, '/');
    uint32_t frame = golden_frame();
    fprintf(golden, "%s\t%u\t%s\t%u\t%u\t%u\t%u\t%08x\t%08x\t%08x\t%08x\t%08x\n",
            name ? name + 1 : route, line, command, z_global(0), z_global(1), (unsigned)nav.screen,
            (unsigned)current_audio_track(), (unsigned)fnv1a(FNV_OFFSET, response, response_size),
            (unsigned)fnv1a(FNV_OFFSET, transcript, transcript_used), (unsigned)golden_taps,
            (unsigned)frame, (unsigned)golden_save());
    golden_taps = FNV_OFFSET;
}


// By the end of a winning route the player has met nearly every objective
// (a route can skip one, like the grating or the volcano's ledge) and has
// finished each one met, except for optional ones a route may pass up: the
// sailor's gift in Zork III and the Zork I mirror shortcut.
static void check_route_objectives(unsigned game) {
    const StoryObjectives *goals = story_objectives(here.chapter);
    unsigned missed = 0;
    for (unsigned i = 0; i < goals->count; i++) {
        const Objective *goal = &goals->items[i];
        uint32_t bit = 1u << i;
        if (goal->passing) continue;
        if (!(world.objectives_found & bit)) {
            missed++;
            continue;
        }
        if ((world.objectives_done & bit) || !strcmp(goal->title, "Ahoy there!") ||
            !strcmp(goal->title, "Mirror, mirror")) continue;
        fprintf(stderr, "Zork %u route ended with the objective \"%s\" still open\n", game + 1, goal->title);
        exit(EXIT_FAILURE);
    }
    require(missed <= 1, "a winning route never met several of its chapter's objectives");
}

void run_route(unsigned game, const char *route, unsigned seed,
                      unsigned final_room, unsigned final_score,
                      const char *alternate_command, FILE *summary) {
    fixture = route;
    fixture_line = 0;
    // The menu routes never open Enter command, so they also earn Controller in Hand.
    bool menu_only = strstr(route, "menu-route") != NULL;
    memset(award_ledger, 0, sizeof award_ledger);
    start_story(game, seed);
    golden_taps = FNV_OFFSET;
    golden_row(route, 0, "(start)");

    FILE *file = fopen(route, "r");
    require(file != NULL, "could not open button fixture");
    unsigned turns = 0, suggested_turns = 0;
    bool read_plaque = false;
    bool used_alternate = false;
    bool checked_hints = false;
    bool checked_thief_hit = false, checked_thief_defeat = false;
    char line[512];
    while (fgets(line, sizeof(line), file)) {
        fixture_line++;
        if (line[0] == '#' || line[0] == '\n' || line[0] == '\r') continue;
        unsigned expected_room, expected_score;
        char keys[256], expected_command[COMMAND_SIZE];
        require(sscanf(line, "%u\t%u\t%255s\t%127[^\r\n]",
                       &expected_room, &expected_score, keys, expected_command) == 4,
                "invalid button fixture row");
        const ReplayHintCheckpoint *hint = &replay_hint_checkpoints[game];
        bool inspect_hints = !checked_hints && here.room_object == hint->room &&
                             expected_room == hint->room && !strcmp(expected_command, hint->command);
        if (inspect_hints) check_replay_hint(hint, true);
        for (const char *key = keys; *key; key++) tap_button(*key);
        require(status.busy, "buttons did not submit a command");
        require(!menu_only || !(award_attempt & ATTEMPT_TYPED_COMMAND), "menu route used Enter command");
        if (strcmp(pending_command, expected_command)) {
            fprintf(stderr, "%s:%u: expected command '%s', got '%s'\n",
                    fixture, fixture_line, expected_command, pending_command);
            exit(EXIT_FAILURE);
        }
        unsigned origin = here.room_object;
        bool check_secret_reveal = game == 2 && here.room_object == ZORK3_ENGRAVINGS_ROOM &&
                                   !strcmp(expected_command, "give piece of waybread to old man");
        bool check_secret_open = game == 2 && here.room_object == ZORK3_ENGRAVINGS_ROOM &&
                                 !strcmp(expected_command, "open secret door");
        bool check_thief = game == 0 && here.room_object == 82 &&
                           !strcmp(expected_command, "attack thief with nasty knife");
        bool check_violin = game == 1 && !strcmp(expected_command, "take fancy violin");
        bool check_teapot = game == 1 && !strcmp(expected_command, "take teapot");
        bool check_vial = game == 2 && !strcmp(expected_command, "take vial");
        bool check_cloak = game == 2 && !strcmp(expected_command, "take cloak");
        bool check_fill = game == 1 && expected_room == 53 && !strcmp(expected_command, "fill teapot");
        bool check_ladder_exit = game == 2 && here.room_object == ZORK3_ROYAL_PUZZLE_ROOM &&
                                 expected_room == 143 && !strcmp(expected_command, "up");
        bool check_cyclops_arrival = game == 0 && expected_room == 78 && here.room_object != 78 && !room_seen(78);
        bool check_cerberus_arrival = game == 1 && expected_room == 162 && here.room_object != 162 && !room_seen(162);
        bool check_tool = game == 0 && (!strcmp(expected_command, "take wrench") ||
                                         !strcmp(expected_command, "take screwdriver"));
        if (check_secret_reveal || check_secret_open || check_thief || check_violin || check_tool ||
            check_teapot || check_vial || check_cloak || check_fill || check_ladder_exit ||
            check_cyclops_arrival || check_cerberus_arrival)
            audio_take_story_cue();
        finish_turn();
        if (bank_portal(here.chapter, origin, expected_room) || museum_time_jump(here.chapter, origin, expected_room))
            require(has_recorded_transfer(origin, expected_room),
                    "a portal or time jump was not recorded as a transfer");
        if (check_secret_reveal)
            require(audio_take_story_cue() == AUDIO_CUE_SECRET, "revealing the secret door did not cue discovery");
        if (check_secret_open)
            require(audio_take_story_cue() == AUDIO_CUE_NONE, "the noiseless secret door played an opening cue");
        if (check_violin)
            require(audio_take_story_cue() == AUDIO_CUE_VIOLIN, "violin pickup did not cue wood");
        if (check_tool)
            require(audio_take_story_cue() == AUDIO_CUE_TOOL, "tool pickup did not play its cue");
        if (check_teapot)
            require(audio_take_story_cue() == AUDIO_CUE_CONTAINER, "teapot pickup did not play its cue");
        if (check_vial)
            require(audio_take_story_cue() == AUDIO_CUE_VIAL, "vial pickup did not play its cue");
        if (check_cloak)
            require(audio_take_story_cue() == AUDIO_CUE_CLOTH, "cloak pickup did not play its cue");
        if (check_fill)
            require(audio_take_story_cue() == AUDIO_CUE_FILL, "filling the teapot did not play its cue");
        if (check_ladder_exit) {
            require(audio_take_story_cue() == AUDIO_CUE_PUZZLE_LADDER, "the ladder exit did not play its cue");
            require(world_graph_destination(&graph, ZORK3_ROYAL_PUZZLE_ROOM, 8) == expected_room,
                    "the actual ladder exit did not update the world map");
        }
        if (check_cyclops_arrival)
            require(audio_take_story_cue() == AUDIO_CUE_CYCLOPS_ARRIVAL, "first Cyclops encounter stayed quiet");
        if (check_cerberus_arrival)
            require(audio_take_story_cue() == AUDIO_CUE_CERBERUS_ARRIVAL, "first Cerberus encounter stayed quiet");
        if (check_thief) {
            AudioCue cue = audio_take_story_cue();
            if (text_has(response, "the thief breathes his last breath")) {
                require(cue == AUDIO_CUE_THIEF_DEFEAT, "defeating the thief did not play its cue");
                require(!zork1_treasure_room_thief_attack(), "defeating the thief left his entry attack enabled");
                checked_thief_defeat = true;
            } else if (text_has(response, "The thief is staggered") ||
                       text_has(response, "The thief is struck on the arm") ||
                       text_has(response, "knocks out the thief")) {
                require(cue == AUDIO_CUE_THIEF_HIT, "hitting the thief did not play its cue");
                checked_thief_hit = true;
            } else {
                require(cue != AUDIO_CUE_THIEF_HIT && cue != AUDIO_CUE_THIEF_DEFEAT,
                        "an unsuccessful thief attack played a success cue");
            }
        }
        if (z_global(0) != expected_room || z_global(1) != expected_score) {
            fprintf(stderr, "%s:%u: after '%s', expected room %u and score %u, got %u and %u\n",
                    fixture, fixture_line, expected_command, expected_room, expected_score,
                    z_global(0), z_global(1));
            exit(EXIT_FAILURE);
        }
        golden_row(route, fixture_line, expected_command);
        if (!strcmp(expected_command, "read bronze plaque")) {
            require(text_has(response, "The plaque explains"), "plaque inscription did not appear");
            read_plaque = true;
        }
        if (alternate_command && !strcmp(expected_command, alternate_command)) used_alternate = true;
        if (inspect_hints) {
            check_replay_hint(hint, false);
            checked_hints = true;
        }
        if (check_next_step_candidates()) suggested_turns++;
        turns++;
    }
    require(!ferror(file), "could not read complete button fixture");
    fclose(file);
    require(z_global(0) == final_room && z_global(1) == final_score, "ending was not reached");
    require(award_earned(Z1_CONTROLLER_IN_HAND + game * AWARDS_PER_CHAPTER) == menu_only,
            menu_only ? "menu-only ending did not award Controller in Hand"
                      : "a route through Enter command awarded Controller in Hand");
    require(!alternate_command || used_alternate, "replay did not use the required alternate action");
    require(menu_only || checked_hints, "winning replay did not reach its before-and-after hint check");
    check_route_objectives(game);
    NextStep leftover[NEXT_STEP_LIMIT];
    require(!story_next_steps(leftover), "a Next steps suggestion outlasted the puzzle it describes");
    require(suggested_turns * 3 >= turns, "Next steps had suggestions on too few turns of the route");
    if (game == 0) require(checked_thief_hit && checked_thief_defeat, "replay did not verify thief combat cues");
    require(status.successful_ending, "the ending was not a win");
    if (game == 2) {
        require(read_plaque, "Zork III route did not read the plaque");
    }
    fprintf(summary, "Zork %u %sbutton replay passed (%u commands, score %u).\n",
            game + 1, menu_only ? "menu-only " : alternate_command ? "alternate " : "", turns, final_score);
}

void check_white_cliffs_footpaths(void) {
    static const struct {
        const char *save;
        unsigned beach, other, direction, back;
    } cases[] = {
        {"qa/mgba-room-gallery/route-data/zork-i-mine-audit/route-45-lit.sav",
         ZORK1_WHITE_CLIFFS_BEACH, ZORK1_WHITE_CLIFFS_SHORE, 2, 0},
        {"qa/mgba-room-gallery/checkpoints/zork-1-room-166.sav",
         ZORK1_WHITE_CLIFFS_SHORE, ZORK1_WHITE_CLIFFS_BEACH, 0, 2},
    };
    fixture = "White Cliffs Beach footpaths";
    fixture_line = 0;
    for (unsigned i = 0; i < sizeof cases / sizeof *cases; i++) {
        unsigned beach = cases[i].beach, other = cases[i].other, direction = cases[i].direction;
        restore_checkpoint(0, cases[i].save);
        if (here.room_object != beach) walk_to(3, beach);
        require(boat_occupied_at(beach) && !available_travel_destination(beach, direction),
                "guidance advertised the cliff path from an occupied boat");
        if (beach == ZORK1_WHITE_CLIFFS_BEACH)
            require(!available_travel_destination(beach, 3), "guidance advertised Damp Cave from the boat");
        send_command("get out of boat"); finish_turn();
        if (beach == ZORK1_WHITE_CLIFFS_BEACH) {
            walk_to(3, ZORK1_DAMP_CAVE);
            walk_to(1, beach);
            collect_paths();
            require(direction_to_previous_room() == 3, "West did not show the way back to Damp Cave");
        }
        walk_to(direction, other);
        walk_to(cases[i].back, beach);
        collect_paths();
        route_destination = other;
        refresh_route_guidance();
        require(world_route_len == 1 && world_route_direction == direction &&
                direction_to_previous_room() == direction, "the footpath lacked its route or return cue");
        send_command("enter boat"); finish_turn();
        require(boat_occupied_at(beach) && !world_route_len &&
                direction_to_previous_room() == GRAPH_DIR_OTHER, "boarding kept the route or return cue");
        if (beach == ZORK1_WHITE_CLIFFS_BEACH)
            require(!available_travel_destination(beach, 3), "reboarding left West available");
        send_command("get out of boat"); finish_turn();
        require(world_route_len == 1, "disembarking did not restore route guidance");
        send_command("take boat"); finish_turn();
        require(z_parent(ZORK1_MAGIC_BOAT) == chapters[0].player && !world_route_len &&
                direction_to_previous_room() == GRAPH_DIR_OTHER,
                "carrying the inflated boat kept the route or return cue");
        if (beach == ZORK1_WHITE_CLIFFS_BEACH)
            require(!available_travel_destination(beach, 3), "carrying the boat left West available");
        tap_button('u');
        expect_screen(PATHS);
        unsigned row = 0;
        while (row < path_count && path_options[row] != direction) row++;
        require(row < path_count, "Paths removed the blocked story command");
        select_row(row);
        render();
        char destination[Z_NAME_MAX];
        world_label(other, destination);
        require(frame_has_label(165, TEXT_Y + 15 + (row - view_start(path_count)) * 10,
                                "Too bulky", UI_WARNING) &&
                !frame_has_label(48, TEXT_Y + 3, destination, UI_PAPER),
                "Paths did not replace the advertised destination with the boat restriction");
        tap_button('b');
        walk_to(direction, beach);
        require(text_has(response, "The path is too narrow"), "the story accepted the carried boat on the footpath");
        send_command("drop boat"); finish_turn();
        require(world_route_len == 1, "dropping the boat did not restore the route after a failed move");
        walk_to(direction, other);
    }
}

void check_bat_routes(void) {
    fixture = "Zork I vampire bat";
    fixture_line = 0;
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/bat-safe.sav");
    require(here.room_object == 235, "expected the Bat Room with garlic");
    audio_take_story_cue();
    walk_to(2, 171);
    walk_to(0, 235);
    require(text_has(response, "holding his nose"), "garlic did not deter the bat");
    require(audio_take_story_cue() == AUDIO_CUE_NONE, "the deterred bat played a carryaway sound");
    walk_to(2, 171);
    route_destination = ZORK1_BAT_ROOM;
    refresh_route_guidance();
    require(world_route_len == 1 && world_route_direction == 0, "garlic did not enable the Bat Room route");
    open_bag_item("clove of garlic");
    choose_verb("drop");
    finish_command("drop clove of garlic");
    require(route_destination == ZORK1_BAT_ROOM && !world_route_len, "the unsafe Bat Room route stayed active");
    send_command("take clove of garlic"); finish_turn();
    require(world_route_len == 1 && world_route_direction == 0, "regaining garlic did not restore guidance");
    send_command("drop clove of garlic"); finish_turn();
    walk_to(0, 72);
    require(text_has(response, "swoops down") && text_has(response, "Ladder Bottom"),
            "entering without garlic did not trigger the bat carryaway");
    require(audio_take_story_cue() == AUDIO_CUE_BAT, "the bat carryaway did not play its sound");
    require(world_graph_destination(&graph, 171, 0) != 72 &&
            world_graph_destination(&graph, 171, GRAPH_DIR_OTHER) == 72,
            "the bat carryaway was recorded as a compass exit");
    puts("Zork I button replay passed the Bat Room with and without garlic.");
}

void check_grating_route(void) {
    fixture = "Zork I locked grating";
    fixture_line = 0;
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/grating-locked-below.sav");
    require(here.room_object == 216, "expected the locked Grating Room");
    walk_to(8, 216);
    require(text_has(response, "grating is closed"), "locked grating did not block the way up");

    open_target(29);
    choose_verb("unlock");
    choose_argument("skeleton key");
    require(status.busy && !strcmp(pending_command, "unlock grating with skeleton key"),
            "Unlock sent the wrong command");
    audio_take_story_cue();
    finish_turn();
    require(text_has(response, "grate is unlocked"), "skeleton key did not unlock the grating");
    require(audio_take_story_cue() == AUDIO_CUE_LATCH, "unlocking did not play the latch cue");
    send_command("lock grating with skeleton key"); finish_turn();
    require(audio_take_story_cue() == AUDIO_CUE_LOCK, "locking did not play the lock cue");
    send_command("lock grating with skeleton key"); finish_turn();
    require(audio_take_story_cue() == AUDIO_CUE_NONE, "locking an already locked grate played a cue");
    send_command("unlock grating with skeleton key"); finish_turn();
    require(audio_take_story_cue() == AUDIO_CUE_LATCH, "unlocking again did not play the latch cue");
    open_target(29);
    choose_verb("open");
    require(status.busy && !strcmp(pending_command, "open grating"), "Open sent the wrong command");
    finish_turn();
    require(z_attr(29, ATTR_OPEN), "grating did not open");
    walk_to(8, 160);
    walk_to(9, 216);
    route_destination = 160;
    refresh_route_guidance();
    require(world_route_len == 1 && displayed_route_direction() == 8,
            "guidance omitted the open grating from below");
    send_command("close grating"); finish_turn();
    require(route_destination == 160 && !world_route_len, "closing the grating left a route active");
    send_command("open grating"); finish_turn();
    require(world_route_len == 1 && displayed_route_direction() == 8,
            "opening the grating did not restore the marked route");
    walk_to(8, 160);
    route_destination = 216;
    refresh_route_guidance();
    require(world_route_len == 1 && displayed_route_direction() == 9,
            "guidance omitted the exposed grating from above");
    walk_to(9, 216);
    puts("Zork I button replay passed the locked grating and both crossings.");
}

void check_light_aware_guidance(void) {
    fixture = "turn on usable light for a marked route";
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/cellar.sav");
    walk_to(2, 247);
    walk_to(0, 33);
    route_destination = 247;
    send_command("turn off lamp"); finish_turn();
    const char *hint = route_light_hint();
    require(here.dark && z_lantern_has_fuel() && hint && !strcmp(hint, "Turn on lantern") &&
            displayed_route_direction() == GRAPH_DIR_OTHER,
            "the dark route did not ask for the usable lantern");
    send_command("turn on lamp"); finish_turn();
    require(!here.dark && !route_light_hint() && displayed_route_direction() == 2,
            "lighting the lantern did not restore the marked route");

    // Advance each dimming warning on the next turn, avoiding unrelated
    // encounters during a long wait in the underground.
    uint8_t dynamic[Z_DYNAMIC_MAX], stack[Z_STACK_WORDS * 2];
    for (unsigned stage = 0; stage < 8 && z_lantern_has_fuel(); stage++) {
        ZResume state = z_resume();
        memcpy(dynamic, z_dynamic(), z_dynamic_size());
        memcpy(stack, z_stack_bytes(), state.sp * 2);
        dynamic[0x2446] = 0;
        dynamic[0x2447] = 1;
        z_load(&state, dynamic, stack);
        send_command("wait"); finish_turn();
    }
    hint = route_light_hint();
    require(here.room_object == 33 && here.dark && !z_lantern_has_fuel() && hint &&
            !strcmp(hint, "No usable light") && route_destination == 247 &&
            displayed_route_direction() == GRAPH_DIR_OTHER,
            "an exhausted lantern was treated as eligible");
}

void check_fluoresce_route_guidance(void) {
    fixture = "Zork II route guidance with Fluoresce";
    fixture_line = 0;
    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-finish/re-audit/route-141-lit.sav");
    send_command("drop matchbook"); finish_turn();
    route_destination = 80;
    refresh_route_guidance();
    require(here.room_object == 141 && world_route_len == 2 &&
            !z_attr(248, ATTR_LIT) && !z_attr(80, ATTR_LIT),
            "the checkpoint did not have a two-room dark route");

    // Shorten the lamp's countdowns so the story burns it out in place.
    enum { LANTERN_TICKS = 0x250d };
    uint8_t dynamic[Z_DYNAMIC_MAX], stack[Z_STACK_WORDS * 2];
    for (unsigned i = 0; i < 4 && z_lantern_has_fuel(); i++) {
        ZResume state = z_resume();
        memcpy(dynamic, z_dynamic(), z_dynamic_size());
        memcpy(stack, z_stack_bytes(), state.sp * 2);
        dynamic[LANTERN_TICKS] = 0;
        dynamic[LANTERN_TICKS + 1] = 1;
        z_load(&state, dynamic, stack);
        send_command("wait"); finish_turn();
    }
    const char *hint = route_light_hint();
    require(here.dark && !z_lantern_has_fuel() && hint && !strcmp(hint, "No usable light") &&
            displayed_route_direction() == GRAPH_DIR_OTHER,
            "guidance did not warn before the Wizard cast Fluoresce");

    send_command("wait"); finish_turn();
    render();
    require(text_has(response, "Fluoresce"), "the Wizard did not cast Fluoresce");
    continue_past_dead_end(); // the glow hides the way out of the Crypt
    require(!here.dark && !route_light_hint() &&
            displayed_route_direction() == 1,
            "guidance still required portable light after Fluoresce");
    walk_to(1, 248);
    require(!here.dark && !route_light_hint() && world_route_len == 1,
            "guidance lost the light from Fluoresce after entering the next room");
    walk_to(2, 80);
    require(!here.dark && !route_destination, "guidance did not reach the marked room using Fluoresce");
    puts("Zork II Fluoresce route guidance passed.");
}

void check_dark_stretch_before_entry(void) {
    fixture = "Zork III guidance warns before consecutive dark rooms";
    enum { JUNCTION = 217, CREEPY_CRAWL = 55 };
    start_story(2, 15);
    send_command("take lamp"); finish_turn();
    send_command("turn on lamp"); finish_turn();
    walk_to(2, JUNCTION);
    walk_to(2, CREEPY_CRAWL);
    walk_to(0, JUNCTION);
    walk_to(0, ZORK3_ENDLESS_STAIR);
    route_destination = CREEPY_CRAWL;
    refresh_route_guidance();
    render();
    require(!here.dark && world_route_len == 2 && !route_light_hint() &&
            displayed_route_direction() == 2, "a lit carried lantern did not enable the route");

    send_command("turn off lamp"); finish_turn();
    const char *hint = route_light_hint();
    require(!here.dark && hint && !strcmp(hint, "Turn on lantern") &&
            displayed_route_direction() == GRAPH_DIR_OTHER,
            "the route did not ask to light the lantern before entering darkness");
    send_command("drop lamp"); finish_turn();
    hint = route_light_hint();
    require(!here.dark && hint && !strcmp(hint, "No usable light") &&
            route_destination == CREEPY_CRAWL && displayed_route_direction() == GRAPH_DIR_OTHER,
            "dropping the lantern left a route into consecutive dark rooms active");
    route_destination = JUNCTION;
    refresh_route_guidance();
    require(world_route_len == 1 && !route_light_hint(),
            "a single step from light into a dark destination was blocked");
}

static bool room_warning_visible(const char *warning) {
    int right = 232;
    if (page_count > 1) {
        char counter[16];
        counter_text(counter, page + 1, page_count);
        right -= 32 + label_width(counter);
    }
    return frame_has_label(right - label_width(warning), TEXT_Y + 3, warning, UI_WARNING);
}

void check_hades_route_guidance(void) {
    fixture = "Hades gate guidance before and after the ritual";
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/hades-warded.sav");
    require(!known_travel_destination(here.chapter, ZORK1_HADES_GATE, 2), "guidance offered the warded gate");
    walk_to(2, ZORK1_HADES_GATE);
    require(text_has(response, "invisible force"), "the warded gate allowed passage");

    const char *ritual[] = {"ring bell", "take candles", "light match", "light candles with match", "read book"};
    for (unsigned i = 0; i < sizeof(ritual) / sizeof(*ritual); i++) {
        send_command(ritual[i]);
        finish_turn();
    }
    send_command("in"); finish_turn();
    require(here.room_object == ZORK1_LAND_OF_THE_DEAD &&
            world_graph_destination(&graph, ZORK1_HADES_GATE, 2) == ZORK1_LAND_OF_THE_DEAD,
            "In did not cross the cleared gate as canonical South");
    walk_to(0, ZORK1_HADES_GATE);
    route_destination = ZORK1_LAND_OF_THE_DEAD;
    refresh_route_guidance();
    require(world_route_len == 1 && displayed_route_direction() == 2,
            "guidance omitted the cleared gate");
    tap_button('u');
    expect_screen(PATHS);
    require(path_alias[10] == 2, "Paths did not combine In and South at the gate");
    tap_button('b');
    walk_to(2, ZORK1_LAND_OF_THE_DEAD);
    require(!route_destination, "the Hades mark did not clear on arrival");
}

void check_reservoir_route_guidance(void) {
    fixture = "draining and refilling the reservoir";
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/dam-sluice-open.sav");
    enum { DAM = 178 };
    walk_to(3, ZORK1_RESERVOIR_SOUTH);
    walk_to(0, ZORK1_RESERVOIR_SOUTH);
    require(text_has(response, "would drown"), "the still-full reservoir allowed a crossing on foot");
    for (unsigned i = 0; i < 5; i++) {
        send_command("wait"); finish_turn();
    }
    walk_to(0, ZORK1_RESERVOIR);
    walk_to(0, ZORK1_RESERVOIR_NORTH);
    walk_to(2, ZORK1_RESERVOIR);
    walk_to(2, ZORK1_RESERVOIR_SOUTH);
    route_destination = ZORK1_RESERVOIR_NORTH;
    refresh_route_guidance();
    require(world_route_len == 2 && displayed_route_direction() == 0 &&
            world_route_rooms[0] == ZORK1_RESERVOIR,
            "guidance omitted a leg of the drained crossing");

    walk_to(1, DAM);
    send_command("turn bolt with wrench"); finish_turn();
    for (unsigned i = 0; i < 9; i++) {
        send_command("wait"); finish_turn();
    }
    walk_to(3, ZORK1_RESERVOIR_SOUTH);
    require(route_destination == ZORK1_RESERVOIR_NORTH && !world_route_len &&
            !known_travel_destination(here.chapter, ZORK1_RESERVOIR_NORTH, 2),
            "guidance kept an on-foot crossing after the reservoir refilled");
    walk_to(0, ZORK1_RESERVOIR_SOUTH);
    require(text_has(response, "would drown"), "the refilled reservoir allowed a crossing on foot");

    walk_to(1, DAM);
    send_command("turn bolt with wrench"); finish_turn();
    for (unsigned i = 0; i < 5; i++) {
        send_command("wait"); finish_turn();
    }
    walk_to(3, ZORK1_RESERVOIR_SOUTH);
    require(world_route_len == 2 && displayed_route_direction() == 0,
            "draining the reservoir again did not restore the marked route");
    walk_to(0, ZORK1_RESERVOIR);
    walk_to(0, ZORK1_RESERVOIR_NORTH);
    require(!route_destination, "the north shore mark did not clear on arrival");
}

void check_maintenance_flood_guidance(void) {
    fixture = "Maintenance Room flood guidance";
    const char *save = "qa/mgba-room-gallery/route-data/zork-i-mine-audit/maintenance-flooding.sav";
    restore_checkpoint(0, save);
    z_set_difficulty(0);
    require(!room_hazard_warning(NULL), "the flood warned before reaching chest height");
    for (unsigned i = 0; i < 8; i++) {
        send_command("wait"); finish_turn();
    }
    render();
    require(room_warning_visible(flood_warning) && urgent_route_direction() == 2,
            "the flood warning or escape cue was missing at default difficulty");
    send_command("wait"); finish_turn();
    send_command("wait"); finish_turn();
    require(text_has(response, "up to your neck"), "expected the last safe turn in the flood");
    tap_button('u');
    expect_screen(PATHS);
    require(path_count == 1 && path_options[nav.selected] == 2 && displayed_route_direction() == 2,
            "Paths did not focus the canonical South escape");
    render();
    require(frame_has_label(48, TEXT_Y + 3, flood_warning, UI_WARNING),
            "Paths did not show the flood warning");
    tap_button('a'); finish_turn();
    require(here.room_object == 120 && !room_hazard_warning(NULL),
            "South did not escape the flood to the Dam Lobby");
}

void check_underwater_route_guidance(void) {
    fixture = "low air guidance and forced surfacing";
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-184-lit.sav");
    walk_to(9, ZORK3_UNDERWATER);
    require(zork3_lake_air_turns_remaining() == 2 && urgent_route_direction() == GRAPH_DIR_OTHER,
            "the initial dive showed a premature low-air warning");
    render();
    require(!room_warning_visible(low_air_warning), "the room warned before air was low");
    send_command("wait"); finish_turn();
    require(urgent_route_direction() == 8, "the last turn of air did not prioritize surfacing");
    z_set_difficulty(0);
    render();
    require(room_warning_visible(low_air_warning), "the room hid low air at default difficulty");
    tap_button('u');
    expect_screen(PATHS);
    require(path_options[nav.selected] == 8 && displayed_route_direction() == 8,
            "Paths did not focus the Surface action");
    tap_button('a'); finish_turn();
    require(here.room_object == ZORK3_LAKE &&
            world_graph_destination(&graph, ZORK3_UNDERWATER, 8) == ZORK3_LAKE,
            "deliberate surfacing did not record a normal Up link");
    render();
    require(!room_warning_visible(low_air_warning), "the room warning stayed after surfacing");

    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-184-lit.sav");
    walk_to(9, ZORK3_UNDERWATER);
    send_command("wait"); finish_turn();
    world_graph_reset(&graph);
    require(zork3_lake_air_turns_remaining() == 1, "expected the last turn of air");
    send_command("wait"); finish_turn();
    require(here.room_object == ZORK3_LAKE && !world_graph_destination(&graph, ZORK3_UNDERWATER, 8) &&
            world_graph_destination(&graph, ZORK3_UNDERWATER, GRAPH_DIR_OTHER) == ZORK3_LAKE,
            "running out of air was recorded as a deliberate Up move");
}

void check_route_hazard_restrictions(void) {
    fixture = "vehicle restrictions in the drained reservoir";
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/route-95-lit.sav");
    require(z_global(ZORK1_RESERVOIR_DRAINED) && !boat_occupied_at(ZORK1_RESERVOIR),
            "expected the drained reservoir on foot");
    require(!known_travel_destination(here.chapter, ZORK1_RESERVOIR, 3) &&
            !known_travel_destination(here.chapter, ZORK1_RESERVOIR, 8), "guidance offered the Stream without a boat");
    walk_to(3, ZORK1_RESERVOIR);
    require(text_has(response, "without a vehicle"), "the story allowed walking from the Reservoir to the Stream");
    restore_checkpoint(0, "qa/mgba-room-gallery/checkpoints/zork-1-room-86.sav");
    walk_to(1, ZORK1_RESERVOIR);
    require(boat_occupied_at(ZORK1_RESERVOIR) &&
            available_travel_destination(ZORK1_RESERVOIR, 3) == ZORK1_STREAM &&
            !available_travel_destination(ZORK1_RESERVOIR, 8),
            "guidance did not distinguish West from Up aboard the boat");
    walk_to(8, ZORK1_RESERVOIR);
    require(text_has(response, "boat's instructions"), "Up unexpectedly crossed to the Stream");
    walk_to(3, ZORK1_STREAM);

    fixture = "dragon interception at Stone Bridge";
    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-finish/re-audit/route-80-lit.sav");
    route_destination = ZORK2_DRAGON_ROOM;
    refresh_route_guidance();
    require(room_seen(ZORK2_DRAGON_ROOM) && !world_route_len &&
            !known_travel_destination(here.chapter, ZORK2_STONE_BRIDGE, 0),
            "guidance kept the dragon's interception route");
    walk_to(0, 224);
    require(text_has(response, "The dragon doubles back"), "the dragon interception was not reproduced");
    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/dead-dragon-ford.sav");
    require(known_travel_destination(here.chapter, ZORK2_STONE_BRIDGE, 0) == ZORK2_DRAGON_ROOM,
            "the path stayed blocked after the dragon was gone");

    fixture = "dangerous aquarium entry";
    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/aquarium-broken.sav");
    require(!known_travel_destination(here.chapter, ZORK2_AQUARIUM_ROOM, 10), "guidance entered the broken aquarium");
    tap_button('u');
    expect_screen(PATHS);
    unsigned row = 0;
    while (row < path_count && path_options[row] != 10) row++;
    require(row < path_count, "Paths removed the aquarium command");
    select_row(row);
    render();
    require(frame_has_label(165, TEXT_Y + 15 + (row - view_start(path_count)) * 10,
                            "Dangerous", UI_WARNING), "Paths omitted the aquarium danger label");

    fixture = "Guardian side approaches without protection";
    restore_checkpoint(2, "qa/mgba-room-gallery/checkpoints/zork-iii-narrow-161.sav");
    require(!known_travel_destination(here.chapter, 161, 0), "guidance recommended the unprotected side approach");
    walk_to(0, ZORK3_ENDLESS_STAIR);
    require(text_has(response, "pulverize you"), "the side approach did not trigger the Guardians");

    fixture = "Hooded figure blocks the actual story direction";
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/hood-wounded.sav");
    require(!known_travel_destination(here.chapter, 30, 2), "guidance tried to pass the wounded figure");
    walk_to(2, 30);
    require(text_has(response, "blocked by the hooded figure"), "the wounded figure did not block South");
    send_command("take hood"); finish_turn();
    require(available_travel_destination(30, 2) == 23,
            "the earlier refusal still blocked guidance after the figure vanished");

    fixture = "roc blocks surfacing until its attack passes";
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/underwater.sav");
    route_destination = ZORK3_LAKE;
    refresh_route_guidance();
    render();
    require(story_scene(2, here.room_name) == art_z3_underwater_roc, "the submerged roc shadow is missing");
    require(zork3_lake_roc_pending() && room_warning_visible("Roc above") && !world_route_len,
            "the roc did not suppress the surfacing route and warn the player");
    send_command("look"); finish_turn();
    render();
    require(story_scene(2, here.room_name) == art_z3_underwater, "the roc shadow lingered after the attack");
    require(!zork3_lake_roc_pending() && room_warning_visible(low_air_warning) &&
            world_route_len == 1 && urgent_route_direction() == 8,
            "safe surfacing did not return after the roc passed");
    walk_to(8, ZORK3_LAKE);
}

// The scene drawn now, and again after a save and restore.
static void require_scene(const Color *art, const Color *restored, const char *message) {
    require(story_scene(here.chapter, here.room_name) == art, message);
    require(write_progress(), "could not save the scene");
    visual_state_reset();
    restore_saved_game(); finish_turn();
    require(story_scene(here.chapter, here.room_name) == restored, message);
}

// Watches the room for whole turns of every loop, and requires it to show this
// many different pictures and to redraw this often. A still room never redraws.
static void require_motion(unsigned pictures, unsigned redraws, const char *message) {
    enum { FRAMES = 192, PICTURE_LIMIT = 32 };
    uint32_t seen[PICTURE_LIMIT];
    unsigned count = 0, drawn = 0;
    // The first pass only notices that the room is new.
    for (unsigned i = 0; i < FRAMES; i++) room_visuals_animate(here.chapter, here.room_object, scene_animation_stage());
    rendered_box_object = 0;
    render();
    unsigned box_object = rendered_box_object, box_at = rendered_box_position;
    unsigned box_width = rendered_box_width, box_height = rendered_box_height;
    for (unsigned i = 0; i < FRAMES; i++) {
        if (!room_visuals_animate(here.chapter, here.room_object, scene_animation_stage())) continue;
        drawn++;
        render();
        require(rendered_box_object == box_object && rendered_box_position == box_at &&
                rendered_box_width == box_width && rendered_box_height == box_height,
                "a focus box moved with the art");
        uint32_t picture = FNV_OFFSET;
        for (int y = 15; y < 91; y++) for (int x = 0; x < SCREEN_W; x++) {
            Color color = visual_qa_pixel(x, y);
            picture = fnv1a(picture, &color, sizeof(color));
        }
        unsigned known = 0;
        while (known < count && seen[known] != picture) known++;
        if (known == count && count < PICTURE_LIMIT) seen[count++] = picture;
    }
    require(count == pictures && drawn == redraws, message);
}

// Whether the Machine Room's left or right tube glows, by the red in its glass.
static bool machine_tube_lit(bool left) {
    render();
    unsigned red = 0;
    for (int y = 18; y < 29; y++)
        for (int x = left ? 176 : 187; x < (left ? 182 : 193); x++) red += visual_qa_pixel(x, y) & 31;
    return red > 66 * 14; // 66 pixels: about 6 each when dark, over 20 when lit
}

static void focus_object(unsigned object) {
    for (unsigned i = 0; i <= here.nearby.count; i++) {
        if (focus < here.nearby.count && here.nearby.id[focus] == object) return;
        tap_button('r');
    }
    require(false, "could not focus the object");
}

void check_moving_art(void) {
    enum { WATER = 192 / 4, FLAME = 192 / 8, CRACK = 192 / 16, GLINTS = 5 };
    fixture = "sluices and falls";
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/dam-sluice-open.sav");
    require(story_scene(0, here.room_name) == art_z1_dam_open, "the sluices were not running");
    require_motion(8, WATER, "the open sluices do not run");
    stage_global(ZORK1_SLUICES_OPEN, 0);
    require_motion(0, 0, "the closed sluices still run");
    stage_global(ZORK1_SLUICES_OPEN, 1);
    stage_global(ZORK1_RESERVOIR_DRAINED, 1);
    require_motion(0, 0, "the drained reservoir still runs through the sluices");
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/route-111-lit.sav");
    for (unsigned drained = 0; drained < 2; drained++) {
        for (unsigned open = 0; open < 2; open++) {
            stage_global(ZORK1_RESERVOIR_DRAINED, (uint16_t)drained);
            stage_global(ZORK1_SLUICES_OPEN, (uint16_t)open);
            bool dry = drained && !open; // refilling behind closed gates
            require(story_scene(0, here.room_name) == (dry ? art_z1_dam_base_dry : art_z1_dam_base),
                    "the Dam Base does not match the water at the dam");
            require_motion(dry ? 0 : 8, dry ? 0 : WATER, "the water at the Dam Base does not match the dam");
        }
    }
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/route-47-lit.sav");
    for (unsigned solid = 0; solid < 2; solid++) {
        stage_global(ZORK1_RAINBOW_SOLID, solid);
        require_motion(8, WATER, "Aragain Falls does not run");
    }
#define ROUTE "qa/mgba-room-gallery/route-data/zork-i-mine-audit/route-"
    static const char *const views[] = {ROUTE "202-lit.sav", ROUTE "22-lit.sav", ROUTE "21-lit.sav"};
#undef ROUTE
    for (unsigned i = 0; i < 3; i++) {
        restore_checkpoint(0, views[i]);
        require_motion(8, WATER, "the falls are still from the rainbow or the canyon");
    }

    fixture = "torch and candle flames";
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/route-18-lit.sav");
    focus_object(ZORK1_TORCH);
    require_motion(4, FLAME, "the torch's flame is still");
    send_command("take torch"); finish_turn();
    require(z_parent(ZORK1_TORCH) == chapters[0].player, "could not take the torch");
    require_motion(0, 0, "the Torch Room moved without the torch");
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/ritual-altar.sav");
    focus_object(ZORK1_CANDLES);
    require_motion(4, FLAME, "the candles' flames are still");
    send_command("blow out candles"); finish_turn();
    require(!z_attr(ZORK1_CANDLES, ATTR_LIT), "could not put out the candles");
    require_motion(0, 0, "the unlit candles moved");
    replay_route_commands(2, "tests/fixtures/zork3-button-route.tsv", 124, "take torch", 1);
    require_motion(4, FLAME, "the Scenic Vista's torch is still");

    fixture = "balloon burner";
#define BALLOON "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/balloon-"
    restore_checkpoint(1, BALLOON "air.sav");
    require_motion(4, FLAME, "the burner is still from the basket");
    restore_checkpoint(1, BALLOON "inflated-outside.sav");
    require_motion(4, FLAME, "the burner is still from outside");
    restore_checkpoint(1, BALLOON "unlit.sav");
    require_motion(0, 0, "the unlit burner moved");
#undef BALLOON

    fixture = "light, leaks and fire";
#define AUDIT "qa/mgba-room-gallery/route-data/"
    restore_checkpoint(1, AUDIT "zork-ii-finish/re-audit/route-200-lit.sav");
    require_motion(8, FLAME, "the depository's curtain is still");
    restore_checkpoint(1, AUDIT "zork-ii-art/re-audit/pool-full.sav");
    require(story_scene(1, here.room_name) == art_z2_pool, "the pool was already empty");
    require_motion(8, WATER, "the leak over the pool is still");
    restore_checkpoint(1, AUDIT "zork-ii-art/re-audit/pool-evaporated.sav");
    require(story_scene(1, here.room_name) == art_z2_pool_dry, "the pool was not empty");
    require_motion(8, WATER, "the leak over the empty pool is still");
    restore_checkpoint(1, AUDIT "zork-ii-finish/re-audit/route-59-lit.sav");
    for (unsigned open = 0; open < 2; open++) {
        stage_attribute(ZORK2_OAK_DOOR, ATTR_OPEN, open);
        require_motion(5, CRACK, "the Dreary Room's crack is still");
    }
    restore_checkpoint(2, AUDIT "zork-iii-audit/route-36-lit.sav");
    require_motion(8, FLAME, "the fire is still from the Parapet");
    restore_checkpoint(2, AUDIT "zork-iii-audit/route-19-lit.sav");
    for (unsigned open = 0; open < 2; open++) {
        stage_attribute(ZORK3_CELL_DOOR, ATTR_OPEN, open);
        require_motion(8, FLAME, "the fire is still through the arch");
    }
    restore_checkpoint(2, AUDIT "zork-iii-audit/route-81-lit.sav");
    // Each glint has four strengths. Between them only the moss changes, and it
    // is at one of four strengths each time.
    require_motion(GLINTS * 4 + 4, WATER, "the grotto does not sparkle one crystal at a time");
#undef AUDIT

    fixture = "leaking pipe";
    enum { PIPE_LEVELS = 11, FLOOD_LEVELS = 14 };
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/maintenance-flooding.sav");
    for (unsigned level = 0; level <= FLOOD_LEVELS; level++) {
        // It neither runs before it breaks nor once the water covers it.
        bool runs = level && level <= PIPE_LEVELS;
        stage_global(ZORK1_MAINTENANCE_WATER_LEVEL, (uint16_t)level);
        require_motion(runs ? 8 : 0, runs ? WATER : 0, "the pipe's leak does not match the flood");
    }

    fixture = "smoke, steam and fog";
#define DRAGON "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/dragon-"
    static const char *const dragons[] = {DRAGON "resting.sav", DRAGON "provoked.sav", DRAGON "following.sav"};
#undef DRAGON
    for (unsigned i = 0; i < 3; i++) {
        restore_checkpoint(1, dragons[i]);
        focus_object(ZORK2_DRAGON);
        // The Cool Room's mist, half as fast, moves behind the dragon.
        bool misty = here.room_object == ZORK2_COOL_ROOM;
        require_motion(misty ? 16 : 4, FLAME, "the dragon's smoke is still");
        stage_object(ZORK2_DRAGON, 0);
        require_motion(misty ? 8 : 0, misty ? CRACK : 0, "the room without the dragon is wrong");
    }
    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/ice-melted.sav");
    require_motion(8, CRACK, "the Ice Room's steam is still");
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-64-lit.sav");
    require_motion(8, CRACK, "the Foggy Room's fog is still");

    fixture = "moss, mist, torchlight and menhir";
#define ART2 "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/"
#define ROOM2 "qa/mgba-room-gallery/route-data/zork-ii-finish/re-audit/route-"
#define ROOM3 "qa/mgba-room-gallery/route-data/zork-iii-audit/route-"
    enum { MOSS_LEVELS = 7, TORCH_LEVELS = 13, MENHIR_LEVELS = 3 };
    static const char *const mossy[] = {
        ROOM2 "183-lit.sav", ROOM2 "168-lit.sav", ROOM2 "157-lit.sav", ROOM2 "234-lit.sav", ROOM2 "218-lit.sav",
    };
    for (unsigned i = 0; i < sizeof(mossy) / sizeof(mossy[0]); i++) {
        restore_checkpoint(1, mossy[i]);
        require_motion(MOSS_LEVELS, FLAME, "the glowing moss is still");
    }
    // The Topiary's picture changes as its hedges close in.
    stage_global(ZORK2_TOPIARY_MOVED, 1);
    require(story_scene(1, here.room_name) == art_z2_topiary_moved, "the hedges had not moved");
    require_motion(MOSS_LEVELS, FLAME, "the moss is still over the moved hedges");
    stage_global(ZORK2_TOPIARY_CLOSING, 1);
    require(story_scene(1, here.room_name) == art_z2_topiary_closing, "the hedges were not closing");
    require_motion(MOSS_LEVELS, FLAME, "the moss is still over the closing hedges");
    static const char *const ruined_wall[] = {ROOM3 "112-lit.sav", ROOM3 "109-lit.sav"};
    for (unsigned i = 0; i < 2; i++) {
        restore_checkpoint(2, ruined_wall[i]);
        require_motion(8, CRACK, "the mist through the ruined wall is still");
    }
    restore_checkpoint(2, ROOM3 "172-lit.sav");
    tap_button('r'); // clears "Game restored.", which covers the door
    stage_attribute(ZORK3_ENGRAVINGS_SECRET_DOOR, ATTR_OPEN, false);
    require_motion(0, 0, "torchlight showed through the closed secret door");
    stage_attribute(ZORK3_ENGRAVINGS_SECRET_DOOR, ATTR_OPEN, true);
    require_motion(TORCH_LEVELS, WATER, "the torchlight beyond the secret door is still");
    restore_checkpoint(1, ART2 "menhir-before-float.sav");
    require_motion(0, 0, "the menhir moved before it floated");
    restore_checkpoint(1, ART2 "menhir-floated.sav");
    focus_object(ZORK2_MENHIR_84);
    require_motion(MENHIR_LEVELS, CRACK, "the floating menhir is still");
#undef ART2
#undef ROOM2
#undef ROOM3

    fixture = "spin field";
#define ART2 "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/"
    enum { FIELD_STEPS = 8, SLOW_TURN = 192 / 8, FAST_TURN = 192 / 2, FLICKERS = 4, SLOW_FLICKER = 192 / 16 };
    restore_checkpoint(1, ART2 "machine-before.sav");
    require_motion(FLICKERS, SLOW_FLICKER, "the Machine Room's tube does not flicker");
    require(machine_tube_lit(true) && !machine_tube_lit(false), "the left tube is not the lit one");
    send_command("robot, push square button"); finish_turn();
    require_motion(FLICKERS, WATER, "the tube does not flicker with the fast flywheel");
    send_command("robot, push triangular button"); finish_turn();
    require(!machine_tube_lit(true) && machine_tube_lit(false), "the right tube did not light for the Low Room");
    restore_checkpoint(1, ART2 "machine-before.sav");
    send_command("west"); finish_turn();
    require(here.room_object == ZORK2_LOW_ROOM, "could not reach the Low Room");
    require_motion(FIELD_STEPS, SLOW_TURN, "the Low Room's gear does not turn with the Carousel Room");
    stage_global(ZORK2_MACHINE_SPEED, 1);
    require_motion(FIELD_STEPS, FAST_TURN, "the Low Room's gear does not turn faster after the square button");
    restore_checkpoint(1, ART2 "machine-before.sav");
    send_command("robot, push triangular button"); finish_turn();
    send_command("west"); finish_turn();
    require(here.room_object == ZORK2_LOW_ROOM, "could not reach the Low Room");
    require_motion(FIELD_STEPS, SLOW_TURN, "the Low Room's floor does not turn with the field");
    restore_checkpoint(1, ART2 "riddle-closed.sav");
    send_command("down"); finish_turn();
    require(here.room_object == ZORK2_CAROUSEL, "could not reach the Carousel Room");
    require_motion(FIELD_STEPS, SLOW_TURN, "the field does not turn in the Carousel Room");
    stage_global(ZORK2_MACHINE_SPEED, 1);
    require_motion(FIELD_STEPS, FAST_TURN, "the field does not turn faster after the square button");
    stage_global(ZORK2_CAROUSEL_STOPPED, 1);
    require_motion(0, 0, "the Carousel Room turned without the field");
#undef ART2

    fixture = "still scenes";
    restore_checkpoint(1, "qa/mgba-room-gallery/checkpoints/zork-2-room-185.sav");
    for (unsigned glow = 0; glow < 5; glow++) {
        // Its brightness is the puzzle's clue, so nothing may vary it.
        stage_global(ZORK2_DIAMOND_GLOW, (uint16_t)glow);
        require_motion(0, 0, "the diamond window's light varied");
    }
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-181-lit.sav");
    require_motion(0, 0, "the Flathead Ocean moved");
}

void check_scene_transitions(void) {
    fixture = "Solid rainbow from both banks";
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/rainbow-immaterial.sav");
    require_scene(art_end_of_rainbow, art_end_of_rainbow, "the beach started with a solid rainbow");
    send_command("wave sceptre"); finish_turn();
    require_scene(art_z1_rainbow_end_solid, art_z1_rainbow_end_solid, "missing beach stairs");
    send_command("east"); finish_turn();
    require_scene(art_z1_rainbow_top, art_z1_rainbow_top, "missing rainbow crossing");
    send_command("east"); finish_turn();
    require_scene(art_z1_falls_solid, art_z1_falls_solid, "missing stairs at the falls");
    send_command("wave sceptre"); finish_turn();
    require_scene(art_aragain_falls, art_aragain_falls, "stairs remained at the falls");
    send_command("wave sceptre"); finish_turn();
    send_command("cross rainbow"); finish_turn();
    require_scene(art_z1_rainbow_end_solid, art_z1_rainbow_end_solid, "wrong rainbow on return");

    fixture = "Sandy Cave excavation";
    const char *zork1_route = "tests/fixtures/zork1-button-route.tsv";
    const Color *const dug[] = {art_z1_sandy_cave, art_z1_sand_shallow, art_z1_sand_deep, art_z1_sand_pit};
    for (unsigned digs = 0; digs < 4; digs++) {
        replay_route_commands(0, zork1_route, 7, "dig sand with shovel", digs + 1);
        require_scene(dug[digs], dug[digs], "the hole did not match how deep it was dug");
    }
    send_command("dig sand with shovel"); finish_turn();
    require(text_has(response, "scarab") && story_scene(0, here.room_name) == art_z1_sand_pit,
            "finding the scarab filled in the pit");
    send_command("southwest"); finish_turn();
    send_command("northeast"); finish_turn();
    require(story_scene(0, here.room_name) == art_z1_sand_pit, "leaving the Sandy Cave filled in the pit");

    fixture = "Forest Path songbird";
    replay_route_commands(0, zork1_route, 7, "wind golden clockwork canary", 1);
    require(story_scene(0, here.room_name) == art_z1_forest_path, "the songbird came before the canary sang");
    send_command("wind canary"); finish_turn();
    require_scene(art_z1_forest_songbird, art_z1_forest_path, "the songbird did not visit for one reply");

    fixture = "rooms with their own scenes";
    restore_checkpoint(0, "qa/mgba-room-gallery/checkpoints/zork-1-room-102.sav");
    require(story_scene(0, here.room_name) == art_z1_twisting_passage, "the Twisting Passage has the wrong scene");
    restore_checkpoint(0, "qa/mgba-room-gallery/checkpoints/zork-1-room-145.sav");
    require(story_scene(0, here.room_name) == art_z1_winding_passage, "the Winding Passage has the wrong scene");
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/route-128-lit.sav");
    require(story_scene(0, here.room_name) == art_z1_clearing, "the forest clearing has the wrong scene");

    fixture = "roc over the lake";
    replay_route_commands(2, "tests/fixtures/zork3-button-route.tsv", 15, "enter lake", 1);
    send_command("enter lake"); finish_turn();
    require(zork3_lake_roc_pending(), "the roc did not come for the swimmer");
    require_scene(art_z3_lake_roc, art_z3_lake_roc, "the attacking roc is missing");

    fixture = "Topiary hedge warnings";
    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-finish/re-audit/route-218-lit.sav");
    require(story_scene(1, here.room_name) == art_z2_topiary, "hedges already moving on arrival");
    for (unsigned i = 0; i < 20 && !z_global(ZORK2_TOPIARY_MOVED); i++) {
        send_command("wait"); finish_turn();
    }
    require(text_has(response, "changed position slightly") && story_scene(1, here.room_name) == art_z2_topiary_moved,
            "first topiary warning did not move the hedges");
    require_scene(art_z2_topiary_moved, art_z2_topiary_moved, "a restore moved the hedges back");
    for (unsigned i = 0; i < 20 && !z_global(ZORK2_TOPIARY_CLOSING); i++) {
        send_command("wait"); finish_turn();
    }
    require(text_has(response, "close in on you") && story_scene(1, here.room_name) == art_z2_topiary_closing,
            "second topiary warning did not bring the animals closer");
    require_scene(art_z2_topiary_closing, art_z2_topiary_closing, "a restore moved the animals back");

    fixture = "Volcano landing after the explosion";
    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-finish/re-audit/route-177-lit.sav");
    require(story_scene(1, here.room_name) == art_z2_volcano_wide, "missing intact volcano ledge");
    stage_attribute(ZORK2_WIDE_LEDGE, ATTR_RUINED, true);
    require(story_scene(1, here.room_name) == art_z2_volcano_collapsed, "destroyed ledge still visible");

    fixture = "Aqueduct balcony shares the High Arch collapse";
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-75-lit.sav");
    stage_global(ZORK3_AQUEDUCT_LINK_OPEN, 1);
    require(story_scene(2, here.room_name) == art_z3_aqueduct_view, "missing intact aqueduct");
    stage_global(ZORK3_AQUEDUCT_LINK_OPEN, 0);
    require(story_scene(2, here.room_name) == art_z3_aqueduct_view_broken, "balcony still shows intact span");
    puts("Button replay passed the dug pit, songbird, roc, hedges and collapses, saved and restored.");
}

void check_safe_blast(void) {
    fixture = "Zork II safe blast";
    fixture_line = 0;
    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/fuse-burning.sav");
    require(here.room_object == 182, "expected the Dusty Room with the fuse burning");
    const char *warning = "Fuse lit - go N";
    z_set_difficulty(0);
    render();
    require(room_warning_visible(warning), "the burning fuse warning was missing at default difficulty");
    audio_take_story_cue();
    unsigned score = z_global(1), turns = z_global(2);
    open_room_actions();
    room_option("Wait");
    require(status.busy && !strcmp(pending_command, "wait"), "Wait sent the wrong command");
    finish_turn();
    require(here.room_object == 224 && text_has(response, "You have died"),
            "waiting by the fuse did not cause the expected death");
    require(audio_take_story_cue() == AUDIO_CUE_DEATH, "the fatal blast did not play the death cue");
    // Blown up beside it, the brick leaves the safe shut on the crown.
    read_death_reply();
    require(nav.screen == DEAD_END && !z_attr(ZORK2_BOX, ATTR_OPEN), "the blast that left the safe shut showed no alert");
    continue_past_dead_end();

    tap_button('t');
    expect_screen(PAUSE);
    select_row(3);
    tap_button('a');
    expect_screen(RESTORE_CONFIRM);
    select_row(1);
    tap_button('a');
    require(status.busy, "Restore did not load the pre-blast save");
    finish_turn();
    require(here.room_object == 182 && z_global(1) == score && z_global(2) == turns,
            "Restore did not recover the pre-blast room, score, and turn");
    tap_button('u');
    expect_screen(PATHS);
    require(path_options[nav.selected] == 0 && displayed_route_direction() == 0,
            "Paths did not prioritize the North escape");
    render();
    require(frame_has_label(48, TEXT_Y + 3, warning, UI_WARNING),
            "Paths did not show the fuse warning");
    tap_button('a');
    finish_turn();
    require(here.room_object == 143, "North did not escape to the Wide Ledge");
    render();
    require(!room_warning_visible(warning), "the fuse warning stayed after escaping");
    require(text_has(response, "explosion nearby"), "escaping did not trigger the explosion from safety");
    require(audio_take_story_cue() == AUDIO_CUE_BLAST, "the safe blast did not cue the explosion");
    walk_to(2, 182);
    require(z_global(1) == score && text_has(response, "door has been blown off"),
            "returning did not reveal the blasted safe at the original score");
    puts("Zork II button replay passed the fatal blast, Restore, and safe escape.");
}

void check_collapse_guidance_and_banker_escort(void) {
    fixture = "Zork II Dusty Room and Wide Ledge collapse";
    const char *save = "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/fuse-burning.sav";
    restore_checkpoint(1, save);
    walk_to(0, ZORK2_WIDE_LEDGE);
    route_destination = ZORK2_DUSTY_ROOM;
    refresh_route_guidance();
    render();
    require(room_warning_visible(wide_ledge_warning_text) && world_route_len == 1 &&
            displayed_route_direction() == 2, "the ledge warning hid the still-safe South route");

    send_command("wait"); finish_turn();
    send_command("look"); finish_turn();
    send_command("look"); finish_turn();
    require(zork2_dusty_room_collapse_turns_remaining() == 1 &&
            !z_attr(ZORK2_DUSTY_ROOM, ATTR_RUINED) &&
            route_destination == ZORK2_DUSTY_ROOM && !world_route_len,
            "guidance led into the Dusty Room on the fatal tick");
    send_command("look"); finish_turn();
    continue_past_dead_end(); // the crown is still in the safe
    require(z_attr(ZORK2_DUSTY_ROOM, ATTR_RUINED) &&
            zork2_wide_ledge_collapse_pending() && !world_route_len,
            "guidance retained the route once rubble blocked it");
    walk_to(2, ZORK2_WIDE_LEDGE);
    require(text_has(response, "blocked by debris"), "South was not blocked after the collapse");
    for (unsigned i = 0; i < 5 && here.room_object == ZORK2_WIDE_LEDGE; i++) {
        send_command("wait"); finish_turn();
    }
    require(here.room_object != ZORK2_WIDE_LEDGE && text_has(response, "ledge to collapse") &&
            !unsteady_ground_warning(), "the expected ledge collapse did not clear the warning");

    restore_checkpoint(1, save);
    walk_to(0, ZORK2_WIDE_LEDGE);
    send_command("enter basket"); finish_turn();
    send_command("untie wire"); finish_turn();
    send_command("close receptacle"); finish_turn();
    send_command("wait"); finish_turn();
    require(here.room_object == 177 && !unsteady_ground_warning(),
            "escaping in the balloon did not clear the ledge warning");

    fixture = "Zork II banker escort";
    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/banker-timeout.sav");
    send_command("give portrait to gnome"); finish_turn();
    require(here.room_object == ZORK2_BANK_ENTRANCE &&
            has_recorded_transfer(ZORK2_BANK_SMALL_ROOM, ZORK2_BANK_ENTRANCE),
            "the banker escort was not recorded as a transfer");
    world_selected = ZORK2_BANK_SMALL_ROOM;
    const char *hint = map_transfer_hint();
    require(hint && !strcmp(hint, "Past banker escort"), "the map omitted the escort label");
}

void check_guardian_route_guidance(void) {
    fixture = "Zork III timed Guardian guidance";
    const char *save = "qa/mgba-room-gallery/route-data/zork-iii-audit/guardians-after-potion.sav";
    restore_checkpoint(2, save);
    require(zork3_guardian_protection_turns_remaining() == 2, "expected two protected moves");
    send_command("northeast"); finish_turn();
    require(here.room_object == ZORK3_GUARDIANS_HALL &&
            world_graph_destination(&graph, ZORK3_GUARDIANS_SOUTH, 0) == ZORK3_GUARDIANS_HALL,
            "Northeast did not record a canonical North crossing");
    route_destination = ZORK3_GUARDIANS_SOUTH;
    refresh_route_guidance();
    require(zork3_guardian_protection_turns_remaining() == 1 &&
            world_route_len == 1 && displayed_route_direction() == 2,
            "guidance omitted the safe last-turn return");
    walk_to(2, ZORK3_GUARDIANS_SOUTH);
    route_destination = ZORK3_GUARDIANS_HALL;
    refresh_route_guidance();
    GraphEdge crossing = {ZORK3_GUARDIANS_SOUTH, 0, ZORK3_GUARDIANS_HALL};
    require(!zork3_guardian_protection_turns_remaining() && !world_route_len &&
            map_connection_style(&crossing) == MAP_STYLE_CONDITIONAL,
            "an expired crossing stayed active or disappeared from the map");
    walk_to(0, ZORK3_ENDLESS_STAIR);
    require(text_has(response, "pulverize you"), "the expired potion unexpectedly protected the player");

    restore_checkpoint(2, save);
    // Simulate map knowledge from an earlier visit to the two rooms.
    world.visited[ZORK3_GUARDIANS_HALL >> 3] |= 1u << (ZORK3_GUARDIANS_HALL & 7);
    world.visited[ZORK3_GUARDIANS_NORTH >> 3] |= 1u << (ZORK3_GUARDIANS_NORTH & 7);
    route_destination = ZORK3_GUARDIANS_NORTH;
    refresh_route_guidance();
    require(world_route_len == 2 && displayed_route_direction() == 0,
            "two protected turns did not allow the full known crossing");
    walk_to(0, ZORK3_GUARDIANS_HALL);
    require(world_route_len == 1 && displayed_route_direction() == 0,
            "guidance dropped the last protected northbound step");
    walk_to(0, ZORK3_GUARDIANS_NORTH);
    require(!route_destination && !available_travel_destination(ZORK3_GUARDIANS_NORTH, 2),
            "the northern approach offered an expired return");
}

void check_other_conditional_passages(void) {
    fixture = "Zork I Troll Room guidance";
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/troll-armed.sav");
    require(!known_travel_destination(here.chapter, ZORK1_TROLL_ROOM, 1) &&
            !known_travel_destination(here.chapter, ZORK1_TROLL_ROOM, 3), "guidance offered a blocked troll passage");
    walk_to(1, ZORK1_TROLL_ROOM);
    require(text_has(response, "troll fends you off"), "the armed troll did not block the east passage");
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/troll-defeated.sav");
    walk_to(1, ZORK1_EAST_WEST_PASSAGE);
    walk_to(3, ZORK1_TROLL_ROOM);
    route_destination = ZORK1_EAST_WEST_PASSAGE;
    refresh_route_guidance();
    require(world_route_len == 1 && displayed_route_direction() == 1,
            "guidance omitted the cleared Troll Room passage");
    walk_to(3, ZORK1_MAZE_ENTRANCE);

    fixture = "Zork II glacier route";
    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-finish/re-audit/route-206-lit.sav");
    walk_to(0, 184);
    walk_to(9, ZORK2_ICE_ROOM);
    require(!known_travel_destination(here.chapter, ZORK2_ICE_ROOM, 3), "guidance offered the frozen glacier route");
    walk_to(3, ZORK2_ICE_ROOM);
    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/ice-melted.sav");
    walk_to(3, ZORK2_LAVA_ROOM);
    walk_to(1, ZORK2_ICE_ROOM);
    route_destination = ZORK2_LAVA_ROOM;
    refresh_route_guidance();
    require(world_route_len == 1 && displayed_route_direction() == 3,
            "guidance omitted the melted glacier route");

    fixture = "Zork II Crypt door guidance";
    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/crypt-door-open.sav");
    send_command("in"); finish_turn();
    require(here.room_object == ZORK2_CRYPT &&
            world_graph_destination(&graph, ZORK2_CRYPT_ANTEROOM, 2) == ZORK2_CRYPT,
            "In did not record the canonical South through the Crypt door");
    walk_to(0, ZORK2_CRYPT_ANTEROOM);
    route_destination = ZORK2_CRYPT;
    refresh_route_guidance();
    require(world_route_len == 1 && displayed_route_direction() == 2,
            "guidance omitted the open Crypt door");
    send_command("close crypt door"); finish_turn();
    require(route_destination == ZORK2_CRYPT && !world_route_len,
            "guidance kept the closed Crypt door active");
    send_command("open crypt door"); finish_turn();
    require(world_route_len == 1 && displayed_route_direction() == 2,
            "opening the Crypt door did not restore the marked route");

    fixture = "Zork II Dragon's Lair named from the Dragon Room";
    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/chest-closed-lair.sav");
    require(here.room_object == ZORK2_DRAGONS_LAIR && z_global(ZORK2_GLACIER_MELTED),
            "expected the open Dragon's Lair");
    walk_to(2, ZORK2_DRAGON_ROOM);
    tap_button('u');
    expect_screen(PATHS);
    unsigned north = path_count;
    for (unsigned row = 0; row < path_count; row++) {
        require(path_options[row] != GRAPH_DIR_IN, "Paths listed In beside North to the Dragon's Lair");
        if (path_options[row] == GRAPH_DIR_NORTH) north = row;
    }
    require(north < path_count, "Paths omitted North to the Dragon's Lair");
    select_row(north);
    render();
    require(frame_has_label(48, TEXT_Y + 3, "Dragon's Lair", UI_PAPER),
            "Paths did not name the visited Dragon's Lair");
    tap_button('a');
    finish_turn();
    require(here.room_object == ZORK2_DRAGONS_LAIR, "North did not reach the Dragon's Lair");

    // Exits that open once a story flag or door allows them lead where the story says.
    fixture = "conditional exits that open later";
    start_story(1, 4372);
    require(!known_travel_destination(here.chapter, ZORK2_DRAGON_ROOM, GRAPH_DIR_NORTH) &&
            !known_travel_destination(here.chapter, ZORK2_WIDE_LEDGE, GRAPH_DIR_WEST),
            "guidance offered the dragon's lair or the gnome's door too early");
    stage_global(ZORK2_VOLCANO_ESCAPE_OPEN, 1);
    require(known_travel_destination(here.chapter, ZORK2_WIDE_LEDGE, GRAPH_DIR_WEST) == ZORK2_VOLCANO_BOTTOM,
            "the gnome's door left the Wide Ledge's West unnamed");
    start_story(0, 7);
    require(!known_travel_destination(here.chapter, ZORK1_WEST_OF_HOUSE, GRAPH_DIR_SOUTHWEST),
            "guidance offered the barrow before the trophy case was full");
    stage_global(ZORK1_ALL_TREASURES_IN_CASE, 1);
    require(known_travel_destination(here.chapter, ZORK1_WEST_OF_HOUSE, GRAPH_DIR_SOUTHWEST) ==
                ZORK1_STONE_BARROW_244 &&
            canonical_routine_path(here.chapter, ZORK1_WEST_OF_HOUSE, GRAPH_DIR_IN) == GRAPH_DIR_SOUTHWEST,
            "the barrow path was unnamed or listed twice");
    start_story(2, 15);
    require(!known_travel_destination(here.chapter, ZORK3_DUNGEON_ENTRANCE, GRAPH_DIR_NORTH) &&
            !known_travel_destination(here.chapter, ZORK3_KEY_ROOM, GRAPH_DIR_DOWN),
            "guidance offered a shut door or manhole");
    stage_attribute(ZORK3_DUNGEON_DOOR, ATTR_OPEN, true);
    stage_global(ZORK3_MANHOLE_OPEN, 1);
    require(known_travel_destination(here.chapter, ZORK3_DUNGEON_ENTRANCE, GRAPH_DIR_NORTH) == ZORK3_NARROW_CORRIDOR &&
            known_travel_destination(here.chapter, ZORK3_NARROW_CORRIDOR, GRAPH_DIR_SOUTH) == ZORK3_DUNGEON_ENTRANCE &&
            known_travel_destination(here.chapter, ZORK3_KEY_ROOM, GRAPH_DIR_DOWN) == ZORK3_AQUEDUCT,
            "an open door or manhole left its room unnamed");
}

void check_workshop_cerberus_and_marble_routes(void) {
    fixture = "Zork II Workshop cobwebbed door";
    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-finish/re-audit/guarded-open.sav");
    send_command("in"); finish_turn();
    require(here.room_object == ZORK2_WORKSHOP &&
            world_graph_destination(&graph, ZORK2_GUARDED_ROOM, 2) == ZORK2_WORKSHOP,
            "In did not record canonical South through the cobwebbed door");
    walk_to(0, ZORK2_GUARDED_ROOM);
    route_destination = ZORK2_WORKSHOP;
    refresh_route_guidance();
    require(world_route_len == 1 && displayed_route_direction() == 2,
            "guidance omitted the open Workshop door");
    send_command("close door"); finish_turn();
    require(!world_route_len && !known_travel_destination(here.chapter, ZORK2_WORKSHOP, 0),
            "closing the Workshop door left a route through it");
    walk_to(2, ZORK2_GUARDED_ROOM);
    send_command("open door"); finish_turn();
    require(world_route_len == 1 && displayed_route_direction() == 2,
            "reopening the Workshop door did not restore the marked route");

    fixture = "Zork II Cerberus passage";
    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/cerberus-guarding.sav");
    require(!known_travel_destination(here.chapter, ZORK2_CERBERUS_ROOM, 1),
            "guidance offered the passage while Cerberus was guarding it");
    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/cerberus-collared.sav");
    walk_to(1, ZORK2_CRYPT_ANTEROOM);
    walk_to(3, ZORK2_CERBERUS_ROOM);
    route_destination = ZORK2_CRYPT_ANTEROOM;
    refresh_route_guidance();
    require(world_route_len == 1 && displayed_route_direction() == 1,
            "guidance omitted the passage after Cerberus was collared");

    fixture = "Zork II Marble Hall shortcut";
    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/marble-before.sav");
    require(!known_travel_destination(here.chapter, ZORK2_MARBLE_HALL, 1) &&
            !known_travel_destination(here.chapter, ZORK2_PATH_NEAR_STREAM, 3),
            "guidance offered the unopened Marble Hall shortcut");
    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/marble-open.sav");
    walk_to(1, ZORK2_PATH_NEAR_STREAM);
    route_destination = ZORK2_MARBLE_HALL;
    refresh_route_guidance();
    require(world_route_len == 1 && displayed_route_direction() == 3,
            "guidance omitted the westbound shortcut");
    walk_to(3, ZORK2_MARBLE_HALL);
    route_destination = ZORK2_PATH_NEAR_STREAM;
    refresh_route_guidance();
    require(world_route_len == 1 && displayed_route_direction() == 1,
            "guidance took the detour despite the eastbound shortcut");
}

void check_scenic_vista_return_guidance(void) {
    fixture = "Zork III imminent Scenic Vista return";
    const char *save = "qa/mgba-room-gallery/route-data/zork-iii-audit/route-172-lit.sav";
    restore_checkpoint(2, save);
    require(scenic_vista_turns_remaining(here.chapter, here.room_object) == 1,
            "expected the final turn of a Vista visit");
    route_destination = ZORK3_DAMP_PASSAGE;
    refresh_route_guidance();
    render();
    require(room_seen(ZORK3_DAMP_PASSAGE) && room_warning_visible(vista_return_warning) &&
            !world_route_len && urgent_route_direction() == GRAPH_DIR_OTHER,
            "the room offered a route that the timer would interrupt");
    tap_button('u');
    expect_screen(PATHS);
    render();
    require(frame_has_label(48, TEXT_Y + 3, vista_return_warning, UI_WARNING),
            "Paths omitted the imminent Vista return warning");
    tap_button('b');
    walk_to(6, ZORK3_SCENIC_VISTA);
    require(has_recorded_transfer(ZORK3_ENGRAVINGS_ROOM, ZORK3_SCENIC_VISTA) &&
            world_graph_destination(&graph, ZORK3_ENGRAVINGS_ROOM, 6) != ZORK3_SCENIC_VISTA &&
            !scenic_vista_turns_remaining(here.chapter, here.room_object) && route_destination == ZORK3_DAMP_PASSAGE,
            "the timed return became a compass link or cleared the original mark");

    restore_checkpoint(2, save);
    walk_to(0, ZORK3_SCENIC_VISTA);
    require(has_recorded_transfer(ZORK3_ENGRAVINGS_ROOM, ZORK3_SCENIC_VISTA),
            "a refused move hid the timed transfer");
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-140-lit.sav");
    walk_to(2, ZORK3_SCENIC_VISTA);
    require(world_graph_destination(&graph, ZORK3_WEST_SHORE, 2) == ZORK3_SCENIC_VISTA &&
            !has_recorded_transfer(ZORK3_WEST_SHORE, ZORK3_SCENIC_VISTA),
            "walking into Scenic Vista was recorded as a timed return");
}

void check_cyclops_stair_guidance(void) {
    fixture = "Zork I Cyclops stairs and Thief warning";
    fixture_line = 0;
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/cyclops-awake.sav");
    require(zork1_scene("Cyclops Room") == art_cyclops_room,
            "awake Cyclops did not show the intact wall");
    require(!available_travel_destination(ZORK1_CYCLOPS_ROOM, 8) &&
            !path_entry_warning(ZORK1_CYCLOPS_ROOM, 8),
            "blocked stairs advertised a destination or danger warning");
    require(!available_travel_destination(ZORK1_LIVING_ROOM, 3),
            "the Living Room advertised an unopened shortcut");

    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/cyclops-sleep.sav");
    require(zork1_scene("Cyclops Room") == art_cyclops_room,
            "sleeping Cyclops showed a breach");
    require(available_travel_destination(ZORK1_CYCLOPS_ROOM, 8) == ZORK1_TREASURE_ROOM &&
            path_entry_warning(ZORK1_CYCLOPS_ROOM, 8),
            "sleeping Cyclops did not open the stairs with a warning");
    require(!available_travel_destination(ZORK1_LIVING_ROOM, 3),
            "the sleeping Cyclops opened the Living Room shortcut");
    enum { FOREST = 87 };
    walk_to(8, FOREST);
    require(text_has(response, "You have died") &&
            world_graph_destination(&graph, ZORK1_CYCLOPS_ROOM, 8) != FOREST &&
            world_graph_destination(&graph, ZORK1_CYCLOPS_ROOM, GRAPH_DIR_OTHER) == FOREST,
            "the Thief's fatal attack became a staircase to the Forest");

    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/cyclops-ran.sav");
    require(zork1_scene("Cyclops Room") == art_z1_cyclops_fled,
            "restoring after the Cyclops fled did not reveal the breach");
    require(available_travel_destination(ZORK1_CYCLOPS_ROOM, 8) == ZORK1_TREASURE_ROOM,
            "the stairs had no known destination after the Cyclops fled");
    // The map can mark a visited room even if this player has not used these stairs.
    world.visited[ZORK1_TREASURE_ROOM / 8] |= 1u << (ZORK1_TREASURE_ROOM % 8);
    require(world_graph_destination(&graph, ZORK1_CYCLOPS_ROOM, 8) == 0,
            "fixture already has a recorded Up trip");
    route_destination = ZORK1_TREASURE_ROOM;
    refresh_route_guidance();
    require(world_route_len == 1 && displayed_route_direction() == 8,
            "guidance omitted the unlocked stairs with an active Thief");

    open_map();
    render();
    const char *warning = "Danger ahead";
    int right = 233 - label_width("Story") - 6 - 5;
    require(frame_has_label(right - label_width(warning), 4, warning, UI_WARNING),
            "Map omitted the active route warning");
    nav.screen = EXPLORE;
    tap_button('u');
    expect_screen(PATHS);
    unsigned row = 0;
    while (row < path_count && path_options[row] != 8) row++;
    require(row < path_count, "Up missing from Paths");
    select_row(row);
    render();
    int y = TEXT_Y + 15 + (row - view_start(path_count)) * 10;
    require(frame_has_label(48, TEXT_Y + 3, "Treasure Room", UI_PAPER) &&
            frame_has_label(110, y, "Route", UI_BACK) && frame_has_label(165, y, warning, UI_WARNING),
            "Paths did not show the destination, guidance and warning together");
    tap_button('b');
    walk_to(8, ZORK1_TREASURE_ROOM);
    require(text_has(response, "he rushes to its defense"), "the Thief did not defend the Treasure Room");
    walk_to(9, ZORK1_CYCLOPS_ROOM);

    // Arrive from Strange Passage before attempting the West return for the first time.
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/cyclops-ran.sav");
    walk_to(1, ZORK1_STRANGE_PASSAGE);
    walk_to(1, ZORK1_LIVING_ROOM);
    require(world_graph_destination(&graph, ZORK1_LIVING_ROOM, 3) == 0 &&
            available_travel_destination(ZORK1_LIVING_ROOM, 3) == ZORK1_STRANGE_PASSAGE &&
            direction_to_previous_room() == 3,
            "West did not predict the return from the Living Room");
    route_destination = ZORK1_STRANGE_PASSAGE;
    refresh_route_guidance();
    require(world_route_len == 1 && displayed_route_direction() == 3,
            "guidance omitted the open Living Room shortcut");
    tap_button('u');
    expect_screen(PATHS);
    row = 0;
    while (row < path_count && path_options[row] != 3) row++;
    require(row < path_count, "West missing from Paths");
    select_row(row);
    render();
    require(frame_has_label(48, TEXT_Y + 3, "Strange Passage", UI_PAPER),
            "Paths omitted the West destination from the Living Room");
    tap_button('b');
    walk_to(3, ZORK1_STRANGE_PASSAGE);
    walk_to(1, ZORK1_LIVING_ROOM);
    puts("Zork I button replay passed Cyclops stair guidance, Thief danger, and the Living Room shortcut.");
}

void check_great_door_cleft_guidance(void) {
    fixture = "Zork III Great Door cleft guidance";
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-109-lit.sav");
    require(!zork3_great_door_cleft_open() &&
            !known_travel_destination(here.chapter, ZORK3_GREAT_DOOR, 1) &&
            !known_travel_destination(here.chapter, ZORK3_MUSEUM_ENTRANCE_PRESENT, 3),
            "guidance offered the cleft before the earthquake");
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-227-lit.sav");
    walk_to(3, ZORK3_GREAT_DOOR);
    route_destination = ZORK3_MUSEUM_ENTRANCE_PRESENT;
    refresh_route_guidance();
    require(world_route_len == 1 && displayed_route_direction() == 1,
            "guidance omitted the eastbound cleft");
    walk_to(1, ZORK3_MUSEUM_ENTRANCE_PRESENT);
    route_destination = ZORK3_GREAT_DOOR;
    refresh_route_guidance();
    require(world_route_len == 1 && displayed_route_direction() == 3,
            "guidance omitted the westbound cleft");
}

void check_prison_door_and_rotation_guidance(void) {
    fixture = "Zork III prison door and cell rotation";
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-19-lit.sav");
    send_command("open cell door"); finish_turn();
    walk_to(2, ZORK3_PRISON_CELL);
    route_destination = ZORK3_NORTH_CORRIDOR;
    refresh_route_guidance();
    require(world_route_len == 1 && displayed_route_direction() == 0,
            "guidance omitted the open door from inside the cell");
    walk_to(0, ZORK3_NORTH_CORRIDOR);
    route_destination = ZORK3_PRISON_CELL;
    refresh_route_guidance();
    require(world_route_len == 1 && displayed_route_direction() == 2,
            "guidance omitted the open door from the corridor");
    send_command("close cell door"); finish_turn();
    require(route_destination == ZORK3_PRISON_CELL && !world_route_len &&
            !known_travel_destination(here.chapter, ZORK3_PRISON_CELL, 0),
            "closing the cell door left a route active");
    walk_to(2, ZORK3_NORTH_CORRIDOR);
    send_command("open cell door"); finish_turn();
    require(world_route_len == 1 && displayed_route_direction() == 2,
            "reopening the cell door did not recover the marked route");
    walk_to(2, ZORK3_PRISON_CELL);
    const char *rotation[] = {
        "master, close door", "master, go north", "master, turn dial to 6", "master, push button",
    };
    for (unsigned i = 0; i < sizeof(rotation) / sizeof(*rotation); i++) {
        send_command(rotation[i]); finish_turn();
    }
    require(rotating_prison_cell(here.room_object) && here.room_object != ZORK3_PRISON_CELL &&
            has_recorded_transfer(ZORK3_PRISON_CELL, here.room_object),
            "the cell rotation was not recorded as a transfer");
    route_destination = ZORK3_PRISON_CELL;
    refresh_route_guidance();
    require(!world_route_len, "guidance treated the rotation as a walkable route");
}

void check_dome_rope_guidance(void) {
    fixture = "Dome Room rope guidance";
    const char *untied = "qa/mgba-room-gallery/route-data/zork-i-mine-audit/route-11-lit.sav";
    enum { ENGRAVINGS_CAVE = 69, TEMPLE = 2 };
    restore_checkpoint(0, untied);
    require(here.room_object == ZORK1_DOME_ROOM && reachable_in_bag(here.chapter, ZORK1_ROPE) &&
            !available_travel_destination(ZORK1_DOME_ROOM, 9),
            "the untied carried rope was treated as ready to climb");
    // These rooms can have been discovered on an earlier trip, before the rope was untied.
    world.visited[ZORK1_TORCH_ROOM / 8] |= 1u << (ZORK1_TORCH_ROOM % 8);
    world.visited[TEMPLE / 8] |= 1u << (TEMPLE % 8);
    walk_to(3, ENGRAVINGS_CAVE);
    route_destination = TEMPLE;
    refresh_route_guidance();
    require(world_route_len == 3 && displayed_route_direction() == 1 && !route_rope_hint(),
            "guidance did not lead toward the Dome Room with a usable rope");
    walk_to(1, ZORK1_DOME_ROOM);
    require(world_route_len == 2 && route_rope_hint() &&
            displayed_route_direction() == GRAPH_DIR_OTHER,
            "guidance did not pause at the Dome Room to tie the rope");
    walk_to(9, ZORK1_DOME_ROOM);
    require(text_has(response, "fracturing many bones") && route_rope_hint(),
            "a failed descent cleared the rope preparation cue");
    const char *drop = path_restriction(0, ZORK1_DOME_ROOM, 9, fixed_exit_destination(ZORK1_DOME_ROOM, 9));
    require(drop && !strcmp(drop, "Long drop"), "Paths named the rope at the untied Dome Room descent");
    open_map();
    render();
    const char *hint = "Tie rope to railing";
    int right = 233 - label_width("Story") - 6 - 5;
    require(frame_has_label(right - label_width(hint), 4, hint, UI_BACK),
            "Map omitted the rope preparation cue");
    tap_button('b'); tap_button('t');

    send_command("tie rope to railing"); finish_turn();
    require(!route_rope_hint() && world_route_len == 2 && displayed_route_direction() == 9 &&
            available_travel_destination(ZORK1_TORCH_ROOM, 8) != ZORK1_DOME_ROOM,
            "tying the rope did not enable the one-way route");
    tap_button('u');
    expect_screen(PATHS);
    unsigned row = 0;
    while (row < path_count && path_options[row] != 9) row++;
    require(row < path_count, "Down missing from the Dome Room");
    select_row(row);
    render();
    require(frame_has_label(48, TEXT_Y + 3, "Torch Room", UI_PAPER),
            "Paths did not identify the destination under the rope");
    tap_button('b');
    walk_to(9, ZORK1_TORCH_ROOM);
    walk_to(9, TEMPLE);
    require(!route_destination, "following the rope route did not reach the marked Temple");

    restore_checkpoint(0, untied);
    world.visited[ZORK1_TORCH_ROOM / 8] |= 1u << (ZORK1_TORCH_ROOM % 8);
    route_destination = ZORK1_TORCH_ROOM;
    send_command("drop rope"); finish_turn();
    require(z_parent(ZORK1_ROPE) == ZORK1_TORCH_ROOM && !world_route_len && !route_rope_hint(),
            "guidance assumed a rope could be tied after it fell into the Torch Room");
    puts("Dome Room rope guidance passed.");
}

void check_altar_descent_guidance(void) {
    fixture = "Altar descent with and without the coffin";
    fixture_line = 0;
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/coffin-carried.sav");
    walk_to(3, 2);
    walk_to(2, ZORK1_ALTAR);
    require(z_parent(ZORK1_COFFIN) == chapters[0].player, "expected to be carrying the coffin");
    world.visited[ZORK1_CAVE_BELOW_ALTAR / 8] |= 1u << (ZORK1_CAVE_BELOW_ALTAR % 8);
    route_destination = ZORK1_CAVE_BELOW_ALTAR;
    refresh_route_guidance();
    require(!available_travel_destination(ZORK1_ALTAR, 9) && !world_route_len,
            "guidance offered Down while carrying the coffin");
    walk_to(9, ZORK1_ALTAR);
    require(text_has(response, "getting the coffin down there"),
            "the story did not refuse the descent with the coffin");
    send_command("drop coffin"); finish_turn();
    require(world_route_len == 1 && displayed_route_direction() == 9 &&
            !available_travel_destination(ZORK1_CAVE_BELOW_ALTAR, 8),
            "dropping the coffin did not enable the one-way route");
    tap_button('u');
    expect_screen(PATHS);
    unsigned row = 0;
    while (row < path_count && path_options[row] != 9) row++;
    require(row < path_count, "Down missing from Altar Paths");
    select_row(row);
    render();
    require(frame_has_label(48, TEXT_Y + 3, "Cave 2", UI_PAPER) &&
            frame_has_label(165, TEXT_Y + 15 + (row - view_start(path_count)) * 10,
                            "One-way descent", UI_DIM),
            "Paths omitted Cave 2 or its one-way cue");
    tap_button('b');
    walk_to(9, ZORK1_CAVE_BELOW_ALTAR);
    require(!route_destination &&
            world_graph_destination(&graph, ZORK1_ALTAR, 9) == ZORK1_CAVE_BELOW_ALTAR,
            "Down did not reach and record Cave 2");
    puts("Altar descent guidance passed.");
}

void check_ghost_altar_guidance(void) {
    fixture = "routing from Hades to the Altar as a ghost";
    fixture_line = 0;
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/route-176-lit.sav");
    enum { MIRROR_NORTH = 52, NARROW_PASSAGE = 228, ROUND_ROOM = 15,
           ENGRAVINGS_CAVE = 69, TEMPLE = 2 };
    walk_to(0, MIRROR_NORTH);
    walk_to(0, NARROW_PASSAGE);
    walk_to(0, ROUND_ROOM);
    walk_to(5, ENGRAVINGS_CAVE);
    walk_to(1, ZORK1_DOME_ROOM);
    send_command("untie rope"); finish_turn();
    Targets before_death = carried;
    send_command("jump"); finish_turn();
    require(here.room_object == ZORK1_HADES_GATE && zork1_player_is_ghost() &&
            !here.dark && !z_child(chapters[0].player) && !z_global(ZORK1_DOME_ROPE_TIED),
            "jumping from the Dome Room did not make the player a ghost");
    // Without Forgiving deaths, the death's 10 points leave 350 out of reach.
    read_death_reply();
    continue_past_dead_end();
    for (unsigned i = 0; i < before_death.count; i++) {
        unsigned item = before_death.id[i];
        require(!world.last_seen_item_room[item] || world.last_seen_item_room[item] == here.room_object,
                "dying revealed a scattered item in a remote room");
    }

    route_destination = ZORK1_ALTAR;
    refresh_route_guidance();
    static const struct { unsigned direction, room; } route[] = {
        {8, ZORK1_CAVE_BELOW_ALTAR}, {0, MIRROR_NORTH}, {0, NARROW_PASSAGE},
        {0, ROUND_ROOM}, {5, ENGRAVINGS_CAVE}, {1, ZORK1_TORCH_ROOM},
        {2, TEMPLE}, {2, ZORK1_ALTAR},
    };
    for (unsigned i = 0; i < sizeof(route) / sizeof(*route); i++) {
        fixture_line = i + 1;
        render();
        // The Paths drawer shows the Torch Room's South descent as Down.
        unsigned shown = here.room_object == ZORK1_TORCH_ROOM ? 9 : route[i].direction;
        require(world_route_len && !route_light_hint() && !route_rope_hint() &&
                displayed_route_direction() == shown &&
                world_route_rooms[0] == route[i].room,
                "guidance did not offer the next step to the Altar");
        walk_to(route[i].direction, route[i].room);
    }
    require(!route_destination, "guidance did not clear the Altar mark");
    send_command("pray"); finish_turn();
    require(!zork1_player_is_ghost() && text_has(response, "deep in the woods"),
            "praying at the Altar did not revive the player");
    puts("Hades to Altar ghost guidance passed.");
}

void check_engraving_door_guidance(void) {
    fixture = "Zork III Engravings Room secret door";
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-172-lit.sav");
    require(!known_travel_destination(here.chapter, ZORK3_ENGRAVINGS_ROOM, 9) &&
            !known_travel_destination(here.chapter, ZORK3_BUTTON_ROOM, 8),
            "guidance offered the hidden staircase before opening the door");
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-98-lit.sav");
    send_command("south"); finish_turn();
    require(here.room_object == ZORK3_ENGRAVINGS_ROOM &&
            world_graph_destination(&graph, ZORK3_BUTTON_ROOM, 8) == ZORK3_ENGRAVINGS_ROOM,
            "South did not record canonical Up from the Button Room");
    route_destination = ZORK3_BUTTON_ROOM;
    refresh_route_guidance();
    render();
    require(world_route_len == 1 && displayed_route_direction() == 9,
            "guidance omitted Down through the open secret door");
    send_command("north"); finish_turn();
    require(here.room_object == ZORK3_BUTTON_ROOM &&
            world_graph_destination(&graph, ZORK3_ENGRAVINGS_ROOM, 9) == ZORK3_BUTTON_ROOM,
            "North did not record canonical Down from the Engravings Room");
    route_destination = ZORK3_ENGRAVINGS_ROOM;
    refresh_route_guidance();
    render();
    require(world_route_len == 1 && displayed_route_direction() == 8,
            "guidance omitted Up through the open secret door");
    walk_to(8, ZORK3_ENGRAVINGS_ROOM);
}

void check_dungeon_entrance_guidance(void) {
    fixture = "Zork III Dungeon Entrance hallway and admission";
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-105-lit.sav");
    require(!z_attr(ZORK3_DUNGEON_DOOR, ATTR_OPEN), "expected the closed wooden door");
    walk_to(2, ZORK3_GUARDIANS_NORTH);
    walk_to(0, ZORK3_DUNGEON_ENTRANCE);
    route_destination = ZORK3_GUARDIANS_NORTH;
    refresh_route_guidance();
    require(world_route_len == 1 && displayed_route_direction() == 2,
            "the closed wooden door blocked the unrelated hallway route");
    send_command("knock on door"); finish_turn();
    require(here.room_object == ZORK3_NARROW_CORRIDOR &&
            has_recorded_transfer(ZORK3_DUNGEON_ENTRANCE, ZORK3_NARROW_CORRIDOR) &&
            !world_route_len,
            "the Dungeon Master's admission became a walking route");
    world_selected = ZORK3_DUNGEON_ENTRANCE;
    const char *hint = map_transfer_hint();
    require(hint && !strcmp(hint, "Past admission"), "the map omitted the admission label");
    walk_to(2, ZORK3_NARROW_CORRIDOR);
    require(text_has(response, "wooden door is closed"), "the story allowed walking back through the door");
}

void check_museum_doors_by_era(void) {
    fixture = "Zork III museum doors by era";
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-28-lit.sav");
    require(!known_travel_destination(here.chapter, ZORK3_MUSEUM_ENTRANCE, 0),
            "guidance offered the closed wooden door in 776");
    send_command("open wooden door"); finish_turn();
    walk_to(0, ZORK3_TECHNOLOGY_PAST);
    walk_to(2, ZORK3_MUSEUM_ENTRANCE);
    route_destination = ZORK3_TECHNOLOGY_PAST;
    refresh_route_guidance();
    require(world_route_len == 1 && displayed_route_direction() == 0 &&
            !known_travel_destination(here.chapter, ZORK3_MUSEUM_ENTRANCE_ALT, 0) &&
            !known_travel_destination(here.chapter, ZORK3_MUSEUM_ENTRANCE_PRESENT, 0),
            "the 776 technology route was missing or leaked into another era");
    send_command("close wooden door"); finish_turn();
    require(route_destination == ZORK3_TECHNOLOGY_PAST && !world_route_len,
            "closing the 776 wooden door did not suspend the route");
    walk_to(1, ZORK3_JEWEL_PAST);
    walk_to(3, ZORK3_MUSEUM_ENTRANCE);
    route_destination = ZORK3_JEWEL_PAST;
    refresh_route_guidance();
    require(world_route_len == 1 && displayed_route_direction() == 1,
            "guidance omitted the 776 Jewel Room");

    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-173-lit.sav");
    walk_to(0, ZORK3_TECHNOLOGY_947);
    walk_to(2, ZORK3_MUSEUM_ENTRANCE_ALT);
    route_destination = ZORK3_TECHNOLOGY_947;
    refresh_route_guidance();
    require(world_route_len == 1 && displayed_route_direction() == 0 &&
            !known_travel_destination(here.chapter, ZORK3_MUSEUM_ENTRANCE, 0),
            "the 947 technology route was missing or shared with 776");
    require(!known_travel_destination(here.chapter, ZORK3_MUSEUM_ENTRANCE_ALT, 1),
            "guidance offered the closed 947 stone door");
}

void check_low_room_and_crypt_guidance(void) {
    fixture = "Zork II Low Room and magnetic field";
    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-finish/re-audit/route-187-lit.sav");
    tap_button('u');
    expect_screen(PATHS);
    require(path_count == 2 && path_options[0] == 1 && path_options[1] == 5 && path_alias[11] == 5,
            "the ordinary Low Room advertised exits other than East and Southeast");
    tap_button('b');
    walk_to(1, ZORK2_MACHINE_ROOM);
    walk_to(3, ZORK2_LOW_ROOM);
    route_destination = ZORK2_MACHINE_ROOM;
    refresh_route_guidance();
    require(world_route_len == 1 && displayed_route_direction() == 1,
            "guidance omitted the Machine Room");
    send_command("out"); finish_turn();
    require(here.room_object == ZORK2_TEA_ROOM &&
            world_graph_destination(&graph, ZORK2_LOW_ROOM, 5) == ZORK2_TEA_ROOM,
            "Out did not record canonical Southeast to the Tea Room");
    walk_to(7, ZORK2_LOW_ROOM);
    route_destination = ZORK2_TEA_ROOM;
    refresh_route_guidance();
    require(world_route_len == 1 && displayed_route_direction() == 5,
            "guidance omitted the Tea Room");

    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-finish/re-audit/route-87-lit.sav");
    send_command("robot, push triangular button"); finish_turn();
    walk_to(3, ZORK2_LOW_ROOM);
    route_destination = ZORK2_MACHINE_ROOM;
    refresh_route_guidance();
    require(carousel_stopped(here.chapter) && !world_route_len &&
            !known_travel_destination(here.chapter, ZORK2_LOW_ROOM, 5),
            "the disorienting field left a predictable route active");
    tap_button('u');
    expect_screen(PATHS);
    render();
    require(frame_has_label(48, TEXT_Y + 3, "Directions scrambled", UI_PAPER),
            "Paths omitted the disorientation cue");

    fixture = "Zork II Crypt final descent cue";
    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/crypt-lit.sav");
    require(!path_movement_cue(2), "Paths revealed the unopened secret descent");
    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/crypt-relit.sav");
    tap_button('u');
    expect_screen(PATHS);
    unsigned row = 0;
    while (row < path_count && path_options[row] != 2) row++;
    require(row < path_count, "the Crypt omitted South");
    select_row(row);
    render();
    require(frame_has_label(165, TEXT_Y + 15 + (row - view_start(path_count)) * 10,
                            "One-way descent", UI_DIM), "Paths omitted the final descent cue");
    tap_button('a');
    finish_turn();
    require(here.room_object == 230 && nav.screen == FINISHED, "the descent did not reach the ending");
}

void check_squeeze_bank_and_arch_routes(void) {
    fixture = "Zork I load-dependent squeeze";
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/shaft-bottom.sav");
    walk_to(1, ZORK1_TIMBER_ROOM);
    walk_to(3, ZORK1_DRAFTY_ROOM);
    route_destination = ZORK1_TIMBER_ROOM;
    refresh_route_guidance();
    require(world_route_len == 1 && displayed_route_direction() == 1,
            "guidance omitted the empty-handed squeeze");
    send_command("take screwdriver"); finish_turn();
    require(route_destination == ZORK1_TIMBER_ROOM && !world_route_len &&
            !known_travel_destination(here.chapter, ZORK1_TIMBER_ROOM, 3),
            "the squeeze stayed active while carrying a small item");
    walk_to(1, ZORK1_DRAFTY_ROOM);
    require(text_has(response, "cannot fit through"), "the story allowed squeezing with the screwdriver");
    send_command("drop screwdriver"); finish_turn();
    require(world_route_len == 1 && displayed_route_direction() == 1,
            "emptying the inventory did not restore the marked squeeze");
    walk_to(1, ZORK1_TIMBER_ROOM);
    send_command("take matchbook"); finish_turn();
    send_command("take garlic"); finish_turn();
    require(story_carried_weight(0) > 4 && zork1_drafty_squeeze_fits(),
            "the squeeze added the weights of two individually small items");
    walk_to(3, ZORK1_DRAFTY_ROOM);

    fixture = "Zork II teller directions and bank alarm";
    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-finish/re-audit/route-200-lit.sav");
    walk_to(1, ZORK2_EAST_TELLER);
    route_destination = ZORK2_DEPOSITORY;
    refresh_route_guidance();
    require(world_route_len == 1 && displayed_route_direction() == 1,
            "guidance omitted East back to the depository");
    send_command("west"); finish_turn();
    require(here.room_object == ZORK2_EAST_TELLER && world_route_len == 1 &&
            displayed_route_direction() == 1, "a failed West broke the East return");
    walk_to(1, ZORK2_DEPOSITORY);
    walk_to(3, ZORK2_WEST_TELLER);
    route_destination = ZORK2_DEPOSITORY;
    refresh_route_guidance();
    require(world_route_len == 1 && displayed_route_direction() == 3,
            "guidance omitted West back to the depository");
    walk_to(3, ZORK2_DEPOSITORY);
    route_destination = ZORK2_EAST_TELLER;
    refresh_route_guidance();
    require(world_route_len == 1 && displayed_route_direction() == 1,
            "guidance treated East as one-way after the failed compass-opposite return");
    GraphEdge east_return = {ZORK2_EAST_TELLER, 1, ZORK2_DEPOSITORY};
    GraphEdge west_return = {ZORK2_WEST_TELLER, 3, ZORK2_DEPOSITORY};
    require(map_edge_direction(&east_return) == 3 && map_edge_direction(&west_return) == 1 &&
            map_connection_style(&east_return) == MAP_STYLE_TWO_WAY,
            "the map used the command directions as physical teller positions");

    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/vault-exit-bills.sav");
    require(!known_travel_destination(here.chapter, ZORK2_DEPOSITORY, 1) &&
            !known_travel_destination(here.chapter, ZORK2_DEPOSITORY, 3), "guidance ignored the bank alarm");
    walk_to(1, ZORK2_DEPOSITORY);
    require(text_has(response, "an invisible force bars your way"), "the bank alarm was not reproduced");
    send_command("drop bills"); finish_turn();
    require(!known_travel_destination(here.chapter, ZORK2_DEPOSITORY, 1),
            "guidance ignored the alarm while the portrait was still carried");
    send_command("drop portrait"); finish_turn();
    require(available_travel_destination(ZORK2_DEPOSITORY, 1) == ZORK2_EAST_TELLER &&
            available_travel_destination(ZORK2_DEPOSITORY, 3) == ZORK2_WEST_TELLER,
            "putting down the alarm items did not restore the teller exits");
    walk_to(1, ZORK2_EAST_TELLER);

    fixture = "Zork III High Arch and Water Slide";
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-182-lit.sav");
    walk_to(0, ZORK3_WATER_SLIDE);
    route_destination = ZORK3_HIGH_ARCH;
    refresh_route_guidance();
    require(world_route_len == 1 && displayed_route_direction() == 2,
            "guidance omitted South to High Arch");
    walk_to(2, ZORK3_HIGH_ARCH);
    route_destination = ZORK3_WATER_SLIDE;
    refresh_route_guidance();
    render();
    require(world_route_len == 1 && displayed_route_direction() == 0,
            "guidance omitted North to the Water Slide");
    walk_to(0, ZORK3_WATER_SLIDE);
    walk_to(9, ZORK3_DAMP_PASSAGE);
}

void check_mirror_volcano_and_cage_routes(void) {
    fixture = "Zork I mirror crossings as transfers";
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/mirror-north.sav");
    send_command("rub mirror"); finish_turn();
    require(here.room_object == ZORK1_MIRROR_SOUTH &&
            has_recorded_transfer(ZORK1_MIRROR_NORTH, ZORK1_MIRROR_SOUTH),
            "rubbing the mirror was not recorded as a transfer");
    world_selected = ZORK1_MIRROR_NORTH;
    const char *hint = map_transfer_hint();
    require(hint && !strcmp(hint, "Past mirror crossing"), "map omitted the mirror crossing label");
    send_command("rub mirror"); finish_turn();
    require(here.room_object == ZORK1_MIRROR_NORTH &&
            has_recorded_transfer(ZORK1_MIRROR_SOUTH, ZORK1_MIRROR_NORTH),
            "returning through the mirror was not recorded as a transfer");

    fixture = "Zork II paid volcano escape";
    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/volcano-gnome-offer.sav");
    require(!known_travel_destination(here.chapter, ZORK2_NARROW_LEDGE, 3) && !path_movement_cue(3),
            "Paths offered the unpaid volcano escape");
    send_command("take zorkmid"); finish_turn();
    send_command("give zorkmid to gnome"); finish_turn();
    // The demon needs the zorkmid, so paying with it is a dead end.
    continue_past_dead_end();
    require(room_seen(ZORK2_VOLCANO_BOTTOM) && zork2_volcano_escape_open(),
            "paying did not open a route to the known Volcano Bottom");
    route_destination = ZORK2_VOLCANO_BOTTOM;
    refresh_route_guidance();
    require(world_route_len == 1 && displayed_route_direction() == 3,
            "guidance omitted the paid West exit");
    const char *cue = path_movement_cue(3);
    require(cue && !strcmp(cue, "One-way descent"), "Paths omitted the one-way descent cue");
    GraphEdge descent = {ZORK2_NARROW_LEDGE, 3 | GRAPH_ONE_WAY, ZORK2_VOLCANO_BOTTOM};
    require(map_connection_style(&descent) == MAP_STYLE_ONE_WAY,
            "the map drew the volcano escape as a reversible route");
    walk_to(3, ZORK2_VOLCANO_BOTTOM);
    require(!route_destination && !known_travel_destination(here.chapter, ZORK2_VOLCANO_BOTTOM, 8),
            "arriving failed to clear the mark or offered an upward return");

    fixture = "Zork II gas cage warning and robot rescue";
    const char *save = "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/cage-before.sav";
    restore_checkpoint(1, save);
    z_set_difficulty(0);
    send_command("take sphere"); finish_turn();
    require(here.room_object == ZORK2_GAS_CAGE &&
            has_recorded_transfer(ZORK2_DINGY_CLOSET, ZORK2_GAS_CAGE),
            "the trap was not recorded as a transfer");
    render();
    require(room_warning_visible("Poison gas") && !room_warning_visible("Gas - robot, lift cage"),
            "the cage warning gave away the robot rescue");
    open_target(ZORK2_ROBOT);
    unsigned row = 0;
    while (row < action_count && action_list[row].kind != SHOW_ORDERS) row++;
    select_row(row);
    tap_button('a');
    expect_screen(ORDERS_MENU);
    for (row = 0; row < action_count && strcmp(action_list[row].name, "Lift cage"); row++) {}
    select_row(row);
    tap_button('a');
    finish_command("robot, lift cage");
    require(here.room_object == ZORK2_DINGY_CLOSET && !room_hazard_warning(NULL) &&
            has_recorded_transfer(ZORK2_GAS_CAGE, ZORK2_DINGY_CLOSET),
            "the rescue did not clear the warning and record a transfer");
    world_selected = ZORK2_GAS_CAGE;
    hint = map_transfer_hint();
    require(hint && !strcmp(hint, "Past cage rescue"), "map omitted the latest cage rescue label");

    restore_checkpoint(1, save);
    send_command("robot, go north"); finish_turn();
    send_command("take sphere"); finish_turn();
    render();
    require(here.room_object == ZORK2_GAS_CAGE && room_warning_visible("Poison gas"),
            "the cage omitted the gas warning when the robot was absent");
}

void check_menhir_and_revealed_stairs_guidance(void) {
    fixture = "Zork II Menhir Room passage";
    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/menhir-blocking.sav");
    walk_to(6, ZORK2_MENHIR_ROOM);
    require(!known_travel_destination(here.chapter, ZORK2_MENHIR_ROOM, 6) &&
            !known_travel_destination(here.chapter, ZORK2_KENNEL, 4) &&
            !known_travel_destination(here.chapter, ZORK2_KENNEL, 11), "guidance offered the blocked Menhir passage");

    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/menhir-floated.sav");
    walk_to(6, ZORK2_KENNEL);
    route_destination = ZORK2_MENHIR_ROOM;
    refresh_route_guidance();
    require(world_route_len == 1 && displayed_route_direction() == 4,
            "guidance omitted Northeast from the Kennel");
    send_command("out"); finish_turn();
    require(here.room_object == ZORK2_MENHIR_ROOM && !route_destination &&
            world_graph_destination(&graph, ZORK2_KENNEL, 4) == ZORK2_MENHIR_ROOM,
            "Out did not record the canonical Northeast return");
    route_destination = ZORK2_KENNEL;
    refresh_route_guidance();
    require(world_route_len == 1 && displayed_route_direction() == 6,
            "guidance omitted Southwest under the floating menhir");
    walk_to(6, ZORK2_KENNEL);
    require(!route_destination, "the Kennel mark did not clear on arrival");

    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/demon-moved-menhir.sav");
    require(known_travel_destination(here.chapter, ZORK2_MENHIR_ROOM, 6) == ZORK2_KENNEL &&
            known_travel_destination(here.chapter, ZORK2_KENNEL, 4) == ZORK2_MENHIR_ROOM,
            "guidance omitted the passage cleared by the demon");

    fixture = "Zork II revealed stairs";
    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-finish/re-audit/route-75-lit.sav");
    require(!known_travel_destination(here.chapter, ZORK2_ANGLED_ENTRY, 9), "guidance offered the unrevealed stairs");
    walk_to(6, 202);
    walk_to(3, ZORK2_ANGLED_ENTRY);
    require(known_travel_destination(here.chapter, ZORK2_ANGLED_ENTRY, 9) == ZORK2_CERBERUS_ROOM &&
            !known_travel_destination(here.chapter, ZORK2_ANGLED_ENTRY, 3),
            "revealing the stairs did not distinguish them from the maze");
    walk_to(9, ZORK2_CERBERUS_ROOM);
    route_destination = ZORK2_ANGLED_ENTRY;
    refresh_route_guidance();
    require(world_route_len == 1 && displayed_route_direction() == 8,
            "guidance omitted Up from Cerberus Room");
    walk_to(8, ZORK2_ANGLED_ENTRY);

    open_pause_row(4);
    expect_screen(MAP);
    render();
    tap_button('r');
    require(world_selected == ZORK2_CERBERUS_ROOM, "the revealed stairs did not open the lower map layer");
    tap_button('a');
    require(route_destination == ZORK2_CERBERUS_ROOM && world_route_len == 1 && world_route_direction == 9,
            "the map did not route Down the revealed stairs");
    tap_button('b'); tap_button('t');
    walk_to(9, ZORK2_CERBERUS_ROOM);
    require(!route_destination, "the Cerberus Room mark did not clear on arrival");
}

void check_header_compass_triangles(void) {
    fixture = "Room header diagonal triangles";
    static const char *const shape[4][5] = {
        {"#####", ".####", "..###", "...##", "....#"},
        {"....#", "...##", "..###", ".####", "#####"},
        {"#....", "##...", "###..", "####.", "#####"},
        {"#####", "####.", "###..", "##...", "#...."},
    };
    fill(0, 0, 24, 7, UI_INK);
    for (unsigned i = 0; i < 4; i++) draw_direction_label(i * 6, 0, i + 4, NULL, UI_BACK);
    for (unsigned i = 0; i < 4; i++)
        for (unsigned row = 0; row < 5; row++)
            for (unsigned col = 0; col < 5; col++)
                require(visual_qa_pixel(i * 6 + col, row + 1) ==
                        (shape[i][row][col] == '#' ? UI_BACK : UI_INK), "diagonal triangle faced the wrong way");
}

void check_typed_travel_forms(void) {
    static const struct {
        const char *command;
        unsigned direction;
    } cases[] = {
        {"N", 0}, {"walk east", 1}, {"run south", 2}, {"step west", 3},
        {"proceed northeast", 4}, {"go se", 5}, {"southwest", 6}, {"Go nortHw.", 7},
        {"u", 8}, {"d", 9}, {"inside", 10}, {"go into", 10}, {"out.", 11},
        {"call out north", GRAPH_DIR_OTHER}, {"say north", GRAPH_DIR_OTHER},
        {"push north wall", GRAPH_DIR_OTHER}, {"north. east", GRAPH_DIR_OTHER},
    };
    fixture = "typed direction vocabulary";
    for (unsigned game = 0; game < 3; game++)
        for (unsigned i = 0; i < sizeof(cases) / sizeof(*cases); i++) {
            start_story(game, 7);
            send_command(cases[i].command);
            unsigned direction = travel_room ? travel_direction : GRAPH_DIR_OTHER;
            require(direction == cases[i].direction, "typed command was assigned the wrong movement");
            finish_turn();
        }
}

void check_compass_aliases(void) {
    fixture = "Paths compass aliases";
    start_story(0, 7);
    walk_to(0, 137);
    walk_to(1, 85);
    send_command("north");
    finish_turn();
    require(here.room_object == 137, "the parser no longer accepts a hidden compass alias");
    require(world_graph_destination(&graph, 85, 7) == 137 &&
            !world_graph_destination(&graph, 85, 0),
            "the typed North alias did not record the canonical Northwest connection");
    GraphEdge north_alias = {85, 0, 137};
    require(map_edge_direction(&north_alias) == 7, "a North alias edge did not draw as Northwest");
    walk_to(1, 85);
    send_command("go north.");
    require(travel_direction == 0 && travel_room == 85,
            "the prefixed North form was not recognized as movement");
    finish_turn();
    require(here.room_object == 137 && world_graph_destination(&graph, 85, 7) == 137 &&
            !world_graph_destination(&graph, 85, 0),
            "the prefixed North form did not use the same canonical passage");
    walk_to(1, 85);

    open_pause_row(4);
    expect_screen(MAP);
    map_select_room(137);
    render();
    tap_button('a');
    require(world_route_len == 1 && world_route_direction == 7,
            "the walked alias was not routed as Northwest");
    tap_button('b');
    tap_button('t');
    tap_button('u');
    expect_screen(PATHS);
    require(path_count == 4 && path_options[0] == 1 && path_options[1] == 6 &&
            path_options[2] == 7 && path_options[3] == 10,
            "Paths did not keep the reversible exits in clockwise order");
    require(displayed_route_direction() == 7 && direction_to_previous_room() == 7,
            "Route or Way back did not resolve to the displayed direction");
    render();
    require(visual_qa_pixel(42, TEXT_Y + 3) == UI_INK, "Paths revealed an unvisited destination");
    select_row(3);
    render();
    require(frame_has_label(165, TEXT_Y + 45, "Window", UI_DIM),
            "the In path did not name the kitchen window");
    select_row(2);
    render();
    require(frame_has_label(48, TEXT_Y + 3, "North of House", UI_PAPER),
            "Paths did not show the selected destination");
    require(frame_has_label(110, TEXT_Y + 35, "Route", UI_BACK),
            "the Northwest row did not show the Route label");
    tap_button('a');
    require(status.busy && !strcmp(pending_command, "nw"), "Paths did not submit the displayed direction");
    finish_turn();
    require(here.room_object == 137 && !route_destination, "Northwest did not reach the marked room");
    collect_paths();
    require(path_alias[1] == 5 && path_alias[5] == 5 &&
            direction_to_previous_room() == 5, "Southeast was not the visible return to Behind House");
    walk_to(5, 85);
    send_command("open window"); finish_turn();
    walk_to(10, 27);
    collect_paths();
    require(path_alias[1] == 11 && direction_to_previous_room() == 11, "Out was not the window return");
    walk_to(11, 85);
    z_set_difficulty(0);
}

void check_lake_return_paths(void) {
    fixture = "Zork III lake return Paths";
    start_story(2, 15);
    send_command("take lamp"); finish_turn();
    send_command("turn on lamp"); finish_turn();
    walk_to(2, 217);
    walk_to(2, 55);
    walk_to(2, 64);
    walk_to(2, ZORK3_LAKE_SHORE);
    send_command("drop lamp"); finish_turn();
    send_command("enter lake"); finish_turn();
    require(here.room_object == ZORK3_LAKE, "could not reach On the Lake");
    static const uint8_t shores[] = {ZORK3_SOUTH_SHORE, ZORK3_WEST_SHORE};
    for (unsigned direction = 0; direction < sizeof(shores); direction++) {
        unsigned shore = shores[direction];
        walk_to(world_graph_opposite(direction), shore);
        send_command(path_commands[direction]); finish_turn();
        require(here.room_object == shore && !world_graph_destination(&graph, shore, direction),
                "the bare compass command unexpectedly swam to the lake");
        tap_button('u');
        expect_screen(PATHS);
        require(direction_to_previous_room() == direction, "Way back did not identify the swim");
        unsigned row = 0;
        while (row < path_count && path_options[row] != direction) row++;
        require(row < path_count, "Paths omitted the swim direction");
        select_row(row);
        render();
        require(frame_has_label(48, TEXT_Y + 3, "On the Lake", UI_PAPER), "Paths did not name the swim destination");
        require(frame_has_label(165, TEXT_Y + 15 + (int)(row - view_start(path_count)) * 10,
                                "Enter lake", UI_DIM), "Paths did not label the swim");
        tap_button('a');
        require(status.busy && !strcmp(pending_command, "enter lake"), "Paths did not submit Enter lake");
        finish_turn();
        require(here.room_object == ZORK3_LAKE &&
                world_graph_destination(&graph, shore, direction) == ZORK3_LAKE,
                "the swim did not record the compass return");
        walk_to(world_graph_opposite(direction), shore);
        route_destination = ZORK3_LAKE;
        refresh_route_guidance();
        require(world_route_len == 1 && world_route_direction == direction,
                "route guidance did not use the learned swim");
        send_command("enter lake"); finish_turn();
        require(here.room_object == ZORK3_LAKE && !route_destination, "the swim did not clear the route");
    }
}

void check_default_route_guidance(void) {
    fixture = "default route guidance and difficulty preferences";
    save_write_difficulty(SRAM, 0);
    start_story(0, 7);
    tap_button('t');
    expect_screen(PAUSE);
    tap_button('>');
    tap_button('d');
    require(nav.selected == PAUSE_DIFFICULTY_ROW && pause_tab_for(nav.selected) == GAME_TAB,
            "Difficulty could not be reached from the Game tab");
    tap_button('<');
    require(nav.selected == 2, "Save game is not beside Adjust difficulty");
    tap_button('>');
    tap_button('u');
    require(nav.selected == PAUSE_AWARDS_ROW, "Achievements is not above Adjust difficulty");
    tap_button('d');
    tap_button('a');
    expect_screen(DIFFICULTY_SETTINGS);
    require(list_count() == DIFFICULTY_COUNT && DIFFICULTY_COUNT == 9, "Difficulty did not show all nine options");
    unsigned moves = z_global(2);
    for (unsigned i = 0; i < list_count(); i++) {
        tap_button('a');
        tap_button('d');
    }
    require(z_difficulty() == DIFFICULTY_ALL && save_read_difficulty(SRAM) == DIFFICULTY_ALL &&
            z_global(2) == moves, "difficulty options did not toggle independently without spending a turn");
    // Six rows fit; the header chevrons show the seventh above or below.
    int arrows = 233 - label_width("Game") - 21;
    require(nav.selected == 0, "the difficulty cursor did not wrap to the first option");
    render();
    require(visual_qa_pixel(arrows + 2, 6) == UI_DIM && visual_qa_pixel(arrows + 12, 6) == UI_GOLD &&
            frame_has_label(30, 22, difficulty_choices[0].name, UI_FOCUS_TEXT),
            "the top of the difficulty list did not mark more options below");
    tap_button('u');
    render();
    require(nav.selected == DIFFICULTY_COUNT - 1 && visual_qa_pixel(arrows + 2, 6) == UI_GOLD &&
            visual_qa_pixel(arrows + 12, 6) == UI_DIM &&
            frame_has_label(30, 122, difficulty_choices[DIFFICULTY_COUNT - 1].name, UI_FOCUS_TEXT),
            "the bottom of the difficulty list did not scroll or mark more options above");
    tap_button('d');
    require(save_read_difficulty(SRAM) == DIFFICULTY_ALL, "the difficulty options were not saved");
    SRAM[SRAM_SIZE - 2] ^= 1; // A damaged preference record.
    require(save_read_difficulty(SRAM) == 0, "a damaged difficulty record still turned options on");
    render();
    tap_button('t');
    z_set_difficulty(0);
    save_write_difficulty(SRAM, 0);
    walk_to(2, 209);
    walk_to(1, 85);
    send_command("open window"); finish_turn();
    send_command("enter window"); finish_turn();
    walk_to(3, 75);
    walk_to(1, 27);
    walk_to(3, 75);
    open_pause_row(4);
    expect_screen(MAP);
    render();
    require(footer_has("Curr", UI_PAPER) && footer_key_color(KEY_SELECT, UI_GOLD) &&
            footer_has("Mark", UI_DIM) && footer_key_color(KEY_A, UI_DIM) && !footer_overflowed,
            "the map footer did not show Select Curr and dim A Mark in the current room");
    tap_button('a');
    require(!route_destination && world_selected == 75, "A marked the current room");
    // West of House holds the spot left of the Kitchen, so this room sits up and left.
    tap_button('>');
    tap_button('d');
    require(world_selected == 27 && map_can_mark(), "a visited destination could not be marked");
    render();
    require(footer_has("Mark", UI_PAPER) && footer_key_color(KEY_A, UI_GOLD),
            "the map did not enable A Mark for a visited room");
    tap_button('a');
    render();
    require(route_destination == 27 && world_route_len == 1 && world_route_direction == 1,
            "the Map did not trace the route to the marked room");
    require(footer_has("Clear", UI_PAPER) && !footer_overflowed,
            "the Mark cue did not change to Clear");
    tap_button('a');
    require(!route_destination && !world_route_len, "A did not clear the marked route");
    tap_button('a');
    tap_button('s');
    require(world_selected == 75 && map_room == 75 && route_destination == 27,
            "Select did not recenter while preserving the route");
    tap_button('b');
    tap_button('t');
    require(write_progress(), "could not save a route on default difficulty");
    route_destination = 0;
    restore_saved_game(); finish_turn();
    require(route_destination == 27 && world_route_len == 1,
            "restoring a save on default difficulty lost its route");
    tap_button('u');
    expect_screen(PATHS);
    unsigned row = 0;
    while (row < path_count && path_options[row] != 1) row++;
    select_row(row);
    render();
    require(frame_has_label(110, TEXT_Y + 15 + (int)(row - view_start(path_count)) * 10, "Route", UI_BACK),
            "Paths did not label the next route direction");
    tap_button('a');
    finish_turn();
    require(here.room_object == 27 && !route_destination && !world_route_len,
            "the route did not clear on arrival");
}

void check_vertical_route_capacity(void) {
    fixture = "vertical route capacity";
    start_story(0, 7);
    send_command("south");
    finish_turn();
    send_command("east");
    finish_turn();
    send_command("open window");
    finish_turn();
    send_command("enter window");
    finish_turn();
    send_command("west");
    finish_turn();
    require(here.room_object == 75, "did not reach the Living Room");
    require(visual_qa_vertical_routes(0, 177, 0) > 0, "the stairs offered no vertical route");
    require(visual_qa_vertical_routes(0, 177, MAX_ACTIONS - 1) == 0,
            "vertical routes wrote past the action capacity");
}

// Plays the six controller routes and writes one golden row per turn (see golden_row).
void run_golden_trace(const char *path) {
    golden = fopen(path, "w");
    require(golden != NULL, "could not create the golden trace");
    static FILE *quiet;
    if (!quiet) quiet = fopen("/dev/null", "w");
    fputs("# Generated by `make golden-update`; compared by `make test-golden`.\n"
          "# Checksums are 32-bit FNV-1a. taps = every frame drawn after each button of the row;\n"
          "# frame = the screen after the turn; save = the SRAM image Save game would write.\n"
          "# route\tline\tcommand\troom\tscore\tscreen\ttrack\tresponse\ttranscript\ttaps\tframe\tsave\n",
          golden);
    run_route(0, "tests/fixtures/zork1-button-route.tsv", 7, 244, 350, NULL, quiet);
    run_route(1, "tests/fixtures/zork2-button-route.tsv", 4372, 230, 400, NULL, quiet);
    run_route(2, "tests/fixtures/zork3-button-route.tsv", 15, ZORK3_TREASURY, 7, NULL, quiet);
    run_route(0, "tests/fixtures/zork1-alternate-button-route.tsv", 7, 244, 350,
              "unlock grating with skeleton key", quiet);
    run_route(1, "tests/fixtures/zork2-alternate-button-route.tsv", 4372, 230, 400, "kick dragon", quiet);
    run_route(2, "tests/fixtures/zork3-alternate-button-route.tsv", 15, ZORK3_TREASURY, 7,
              "drink from vial", quiet);
    require(!ferror(golden) && !fclose(golden), "could not write the golden trace");
    golden = NULL;
}

#ifdef Z_MEMORY_AUDIT
// Plays the six winning routes through the button UI, including the menu
// probes, and reports how the interpreter read story memory. Static reads are
// the ones that would move from EWRAM to the cartridge if only dynamic memory
// stayed in RAM. Cycle estimates use EWRAM at 3 cycles per access and ROM at
// the cartridge's 3/1 wait states: 4 cycles for a random access, 2 sequential.
void run_memory_audit(void) {
    static FILE *quiet;
    if (!quiet) quiet = fopen("/dev/null", "w");
    run_route(0, "tests/fixtures/zork1-button-route.tsv", 7, 244, 350, NULL, quiet);
    run_route(1, "tests/fixtures/zork2-button-route.tsv", 4372, 230, 400, NULL, quiet);
    run_route(2, "tests/fixtures/zork3-button-route.tsv", 15, ZORK3_TREASURY, 7, NULL, quiet);
    run_route(0, "tests/fixtures/zork1-alternate-button-route.tsv", 7, 244, 350,
              "unlock grating with skeleton key", quiet);
    run_route(1, "tests/fixtures/zork2-alternate-button-route.tsv", 4372, 230, 400, "kick dragon", quiet);
    run_route(2, "tests/fixtures/zork3-alternate-button-route.tsv", 15, ZORK3_TREASURY, 7,
              "drink from vial", quiet);
    ZMemoryAudit a = z_memory_audit();
    // Text is read a 16-bit word at a time; code and tables a byte or word per access.
    double reads = (double)a.code_bytes + a.text_words + a.table_static;
    double ewram = 3.0 * reads;
    // Best case: bytes after a jump stream in order at 2 cycles. Worst case: the
    // interpreter's own work between reads makes every access random, at 4.
    double rom_best = 4.0 * a.code_jumps + 2.0 * (a.code_bytes - a.code_jumps) + 2.0 * a.text_words +
                      4.0 * a.table_static;
    double rom_worst = 4.0 * reads;
    printf("Instructions executed:      %lu\n", a.instructions);
    printf("Code bytes in order:        %lu (%.2f per instruction)\n", a.code_bytes,
           (double)a.code_bytes / a.instructions);
    printf("Jumps, calls, and returns:  %lu (%.1f%% of instructions)\n", a.code_jumps,
           100.0 * a.code_jumps / a.instructions);
    printf("Text words decoded:         %lu\n", a.text_words);
    printf("Table reads, dynamic:       %lu (stay in RAM)\n", a.table_dynamic);
    printf("Table reads, static:        %lu (would move to ROM)\n", a.table_static);
    printf("Table reads, high memory:   %lu (code and text area)\n", a.table_high);
    printf("Reads that would move to ROM: %.0f (%.2f per instruction)\n", reads, reads / a.instructions);
    printf("Cycles for those reads: EWRAM %.0f; ROM %.0f to %.0f (%+.0f%% to %+.0f%%)\n", ewram, rom_best,
           rom_worst, 100.0 * (rom_best - ewram) / ewram, 100.0 * (rom_worst - ewram) / ewram);
    printf("Extra cycles per instruction in the worst case: %.2f\n", (rom_worst - ewram) / a.instructions);
}
#endif
