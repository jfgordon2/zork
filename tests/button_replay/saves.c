// Saving, restoring, pausing and restarting.

#include "button_replay.h"

static void check_recovered_turn_save(void) {
    static uint8_t saved_transcript[sizeof(transcript)];
    uint8_t encoded_graph[GRAPH_ENCODED_MAX], restored_graph[GRAPH_ENCODED_MAX];
    unsigned saved_size = transcript_used, saved_room = here.room_object, saved_moves = z_global(2);
    unsigned saved_graph_size = world_graph_encode(&graph, encoded_graph, sizeof(encoded_graph));
    require(saved_graph_size != 0 && graph.count != 0 && transcript_count != 0,
            "missing story log or map before save");
    unsigned last = transcript_count - 1;
    unsigned expanded = 0;
    require(transcript_codec_expand((const uint8_t *)transcript + transcript_start[last], transcript_length[last],
                                    transcript_expanded, sizeof(transcript_expanded), &expanded) &&
            text_has(transcript_expanded, "Nothing was dropped."),
            "the failed command was missing from the story log");
    memcpy(saved_transcript, transcript, saved_size);

    tap_button('t');
    expect_screen(PAUSE);
    select_row(2);
    tap_button('a');
    accept_save_replacement();
    require(has_progress && text_has(response, "Nothing was dropped."), "save failed after command recovery");
    require(audio_take_ui_cue() == AUDIO_CUE_SAVED, "successful save did not cue completion");

    send_command("down");
    finish_turn();
    require(!has_progress && here.room_object != saved_room, "did not move away from the recovered state");
    tap_button('t');
    expect_screen(PAUSE);
    select_row(3);
    tap_button('a');
    expect_screen(RESTORE_CONFIRM);
    select_row(1);
    tap_button('a');
    finish_turn();
    expect_screen(EXPLORE);
    require(has_progress && here.room_object == saved_room && z_global(2) == saved_moves,
            "restore did not recover the saved prompt and save status");
    render();
    int notice_x = (SCREEN_W - label_width("Game restored.")) / 2;
    require(frame_has_label(notice_x, 59, "Game restored.", UI_FOCUS_TEXT), "missing restore notice");
    require(text_has(response, "Nothing was dropped.") && !text_has(response, "> drop all"),
            "restore did not display the saved reply");
    tap_button('t');
    render();
    require(!frame_has_label(notice_x, 59, "Game restored.", UI_FOCUS_TEXT), "restore notice survived input");
    tap_button('t');
    require(transcript_used == saved_size && !memcmp(transcript, saved_transcript, saved_size),
            "restore lost the story log through the failed command");
    require(world_graph_encode(&graph, restored_graph, sizeof(restored_graph)) == saved_graph_size &&
            !memcmp(encoded_graph, restored_graph, saved_graph_size),
            "restore changed the saved map");
}

void check_failed_story_turn_recovery(void) {
    static const struct {
        const char *save, *first, *second;
    } cases[] = {
        {"checkpoints/zork-1-room-86.sav",
         "throw brass lantern at ground", "eat magic boat"},
        {"route-data/zork-i-mine-audit/cargo-downstream.sav",
         "take water", "eat magic boat"},
        {"route-data/zork-i-mine-audit/cargo-downstream.sav",
         "burn tan label", "eat magic boat"},
        {"route-data/zork-i-mine-audit/cargo-downstream.sav",
         "eat clove of garlic", "eat magic boat"},
        {"checkpoints/zork-1-room-166.sav",
         "throw brass lantern at ground", "eat magic boat"},
        {"route-data/zork-i-mine-audit/egg-in-nest.sav",
         "take all", "drop all"},
        {"route-data/zork-i-mine-audit/route-5-lit.sav",
         "take all", "drop all"},
        {"route-data/zork-i-mine-audit/route-174-lit.sav",
         "throw brass lantern at ground", "eat magic boat"},
        {"route-data/zork-i-mine-audit/route-45-lit.sav",
         "throw brass lantern at ground", "eat magic boat"},
    };
    static uint8_t dynamic[Z_DYNAMIC_MAX], stack[Z_STACK_WORDS * 2];
    fixture = "failed story turn recovery";
    fixture_line = 0;
    for (unsigned i = 0; i < sizeof(cases) / sizeof(*cases); i++) {
        char save[160];
        snprintf(save, sizeof(save), "qa/mgba-room-gallery/%s", cases[i].save);
        restore_checkpoint(0, save);
        bool drop_all = text_equal(cases[i].second, "drop all");
        if (drop_all && !graph.count) {
            unsigned tree_room = here.room_object;
            send_command("down");
            finish_turn();
            send_command("up");
            finish_turn();
            require(here.room_object == tree_room && graph.count != 0,
                    "could not chart a path before the recovery case");
        }
        send_command(cases[i].first);
        finish_turn();

        ZResume before = z_resume();
        unsigned dynamic_size = z_dynamic_size(), stack_size = before.sp * 2u;
        memcpy(dynamic, z_dynamic(), dynamic_size);
        memcpy(stack, z_stack_bytes(), stack_size);
        audio_take_ui_cue();
        send_command(cases[i].second);
        finish_turn();
        require(audio_take_ui_cue() == AUDIO_CUE_ERROR, "recovered turn did not play the error cue");

        ZResume after = z_resume();
        const char *feedback = drop_all ? "DROP ALL did not work. Nothing was dropped." :
                                        "That command did not work. Your progress is unchanged.";
        require(nav.screen == EXPLORE && after.waiting && text_has(response, feedback),
                "failed command did not return to the story prompt");
        require(after.pc == before.pc && after.random == before.random &&
                after.sp == before.sp && after.bp == before.bp &&
                after.input == before.input && after.parse == before.parse &&
                !memcmp(dynamic, z_dynamic(), dynamic_size) &&
                !memcmp(stack, z_stack_bytes(), stack_size),
                "failed command changed the story state");
        if (drop_all) check_recovered_turn_save();
        send_command("look");
        finish_turn();
        require(z_resume().waiting && response_size && !text_has(response, "did not work."),
                "could not continue after a failed command");
        if (drop_all) {
            send_command("drop nest");
            finish_turn();
            require(text_has(response, "the egg spills out of it"),
                    "dropping the nest individually did not complete");
        }
    }
    puts("Zork I recovered from nine failed story turns and continued at the prompt.");
}

// Commands whose routines ask about object 0. The stories' own replies show.
void check_missing_object_replies(void) {
    static const struct { unsigned chapter; const char *save, *command, *reply; } cases[] = {
        {0, "zork-i-mine-audit/hades-ritual.sav", "rub bell", "The heat from the bell is too intense."},
        {0, "zork-i-mine-audit/boat-afloat.sav", "fight", "Suicide is not the answer."},
        {0, "zork-i-mine-audit/boat-afloat.sav", "swim", "Swimming isn't usually allowed in the dungeon."},
        {0, "zork-i-mine-audit/route-5-lit.sav", "take it", "I don't see what you are referring to."},
        {1, "zork-ii-finish/re-audit/route-53-lit.sav", "swim", "Swimming isn't usually allowed in the dungeon."},
        {1, "zork-ii-finish/re-audit/route-53-lit.sav", "find water", "Beats me."},
    };
    fixture = "missing object replies";
    for (unsigned i = 0; i < sizeof cases / sizeof *cases; i++) {
        char save[160];
        snprintf(save, sizeof save, "qa/mgba-room-gallery/route-data/%s", cases[i].save);
        restore_checkpoint(cases[i].chapter, save);
        send_command(cases[i].command);
        finish_turn();
        require(text_has(response, cases[i].reply), "a command about a missing object lost the story's reply");
    }
    puts("Commands about a missing object showed the stories' replies.");
}

// A run that can't be won asks before it replaces the save it came from.
void check_lost_run_saves(void) {
    fixture = "saving a lost run";
    static uint8_t earlier[SRAM_SIZE];
    replay_route_commands(0, "tests/fixtures/zork1-button-route.tsv", 7, "down", 1);
    require(write_progress(), "could not save before the egg broke");
    send_command("throw egg");
    finish_turn();
    expect_screen(DEAD_END);
    continue_past_dead_end();
    open_pause_row(2);
    expect_screen(SAVE_CONFIRM);
    // Tips and achievements are kept beside the save, so copy it only now.
    memcpy(earlier, qa_sram, sizeof earlier);
    require(!nav.selected, "saving a lost run did not default to keeping the save");
    render();
    tap_button('a');
    expect_screen(PAUSE);
    nav.screen = EXPLORE;
    require(!io.save(), "the story's own save replaced a good save with a lost run");
    require(!memcmp(earlier, qa_sram, sizeof earlier), "the good save changed without a yes");
    open_pause_row(2);
    select_row(1);
    tap_button('a');
    expect_screen(EXPLORE);
    require(memcmp(earlier, qa_sram, sizeof earlier), "the confirmed lost run was not saved");
    // The save is a lost run now, so neither saving nor restoring it asks again.
    for (unsigned restored = 0; restored < 2; restored++) {
        if (restored) restore_saved_game();
        else send_command("wait");
        finish_turn();
        open_pause_row(2);
        expect_screen(EXPLORE);
    }
    // Going back to the good save makes the run a good one.
    memcpy(qa_sram, earlier, sizeof earlier);
    start_story(0, 7);
    memcpy(qa_sram, earlier, sizeof earlier);
    restore_saved_game();
    finish_turn();
    open_pause_row(2);
    expect_screen(EXPLORE);
    puts("A lost run asked before it replaced a good save.");
}

void check_pause_restore_continues(void) {
    fixture = "pause restore";
    start_story(0, 7);
    send_command("south");
    finish_turn();
    unsigned room = here.room_object, moves = z_global(2);
    tap_button('t');
    expect_screen(PAUSE);
    select_row(2);
    tap_button('a');
    accept_save_replacement();
    expect_screen(EXPLORE);
    require(has_progress, "pause menu did not save");
    send_command("east");
    finish_turn();
    require(here.room_object != room, "the second move did not change rooms");
    tap_button('t');
    expect_screen(PAUSE);
    select_row(3);
    tap_button('a');
    expect_screen(RESTORE_CONFIRM);
    select_row(1);
    tap_button('a');
    require(status.busy, "pause restore did not load the story");
    finish_turn();
    expect_screen(EXPLORE);
    require(here.room_object == room && z_global(2) == moves,
            "pause restore did not recover the saved turn");
    send_command("look");
    finish_turn();
    require(!status.busy && nav.screen == EXPLORE, "the next command after restore did not complete");
}

void check_saved_route_destination(void) {
    fixture = "save and restore a marked map destination";
    start_story(0, 7);
    walk_to(2, 209);
    walk_to(1, 85);
    route_destination = 64;
    refresh_route_guidance();
    require(world_route_len == 2, "expected a two-step route back to West of House");
    open_pause_row(2);
    accept_save_replacement();
    require(has_progress, "the save with a mark failed");

    route_destination = 209;
    refresh_route_guidance();
    walk_to(2, 209);
    require(!route_destination, "the session mark did not clear on arrival");
    open_pause_row(3);
    expect_screen(RESTORE_CONFIRM);
    select_row(1);
    tap_button('a');
    finish_turn();
    render();
    require(here.room_object == 85, "Restore did not return to the saved room");
    require(route_destination == 64, "Restore did not recover the saved mark");
    require(world_route_len == 2 && world_route_direction == 2,
            "Restore did not rebuild the route to the saved mark");

    route_destination = 0;
    refresh_route_guidance();
    open_pause_row(2);
    accept_save_replacement();
    route_destination = 209;
    refresh_route_guidance();
    restore_saved_game();
    finish_turn();
    require(!route_destination && !world_route_len, "an unmarked save kept the session's mark");

    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/hatch-open.sav");
    route_destination = 64;
    restore_saved_game();
    finish_turn();
    require(!route_destination && !world_route_len, "a checkpoint without a mark kept the session's mark");
}

void check_pause_restore_root_frame(void) {
    fixture = "pause restore at the root frame";
    start_story(0, 7);
    uint8_t *dynamic, *stack;
    z_scratch(&dynamic, &stack);
    memcpy(dynamic, z_original(), z_dynamic_size());
    unsigned entry = ((unsigned)dynamic[6] << 8) | dynamic[7];
    unsigned pc = 0x38; // Unused header bytes in the bundled version 3 story.
    // Two branch descriptors let z_load set up a root-frame save and
    // independently let the restore take the successful save branch.
    dynamic[pc] = dynamic[pc + 1] = 0xc2;
    dynamic[pc + 2] = 0x8c; // jump to the real story entry point
    unsigned offset = entry - (pc + 3);
    dynamic[pc + 3] = offset >> 8;
    dynamic[pc + 4] = offset;
    // Code is read from the original story image, not the RAM copy. On the host
    // that image is start_story's buffer, so patch it to match; it is reloaded
    // from the file for the next fixture.
    memcpy((uint8_t *)z_original() + pc, dynamic + pc, 5);
    ZResume state = z_resume();
    state.pc = pc;
    state.waiting = false;
    state.sp = state.bp = 0;
    z_load(&state, dynamic, stack);
    require(!z_resume().waiting && z_resume().bp == 0 && z_resume().pc == pc + 1,
            "expected a root-frame save branch");
    require(write_progress(), "could not save the root-frame state");
    has_progress = false;
    tap_button('t');
    expect_screen(PAUSE);
    select_row(3);
    tap_button('a');
    expect_screen(RESTORE_CONFIRM);
    select_row(1);
    tap_button('a');
    require(status.busy && z_resume().pc == pc + 2, "restore did not take the saved branch");
    finish_turn();
    expect_screen(EXPLORE);
    require(here.room_object == 64 && z_resume().waiting, "restore did not reach the story prompt");
    send_command("south");
    finish_turn();
    require(here.room_object == 209, "next command failed after the root-frame restore");
}

void check_story_restart_resets_port_state(void) {
    fixture = "in-story restart";
    start_story(2, 15);
    unsigned start_room = here.room_object;
    world.visited[8] |= 1u; // A room that is not the Zork III start room.
    world_graph_record(&graph, 211, 0, 212);
    world.puzzle_map.valid = true;
    visual_state_observe(2, 160, "The pine wall swings open.", 26);
    require(zork3_mirror_pine_open(), "pine door did not open during setup");

    send_command("north");
    finish_turn();
    require(transcript_count != 0, "transcript did not record the first turn");

    send_command("restart");
    finish_turn();
    require(text_has(response, "Do you wish to restart?"), "the story did not offer its restart prompt");
    unsigned saved_room = here.room_object, saved_edges = graph.count, saved_turns = transcript_count;
    char reply[1024];
    require(z_probe("y", reply, sizeof(reply), 200000) && text_has(reply, "Restarting."),
            "restart confirmation probe did not reach the restart");
    z_probe_batch_begin();
    ZProbeStep step = z_probe_menu_begin("y", reply, sizeof(reply), 200000, 128);
    while (step == Z_PROBE_BUSY) step = z_probe_menu_continue(128);
    require(step == Z_PROBE_DONE && z_probe_menu_complete(NULL) && text_has(reply, "Restarting."),
            "sliced restart confirmation probe did not reach the restart");
    z_probe_batch_end();
    require(z_global(0) == saved_room && here.room_object == saved_room && room_seen(64) &&
            graph.count == saved_edges && world.puzzle_map.valid && zork3_mirror_pine_open() &&
            transcript_count == saved_turns, "restart probe changed live port state");
    send_command("y");
    finish_turn();
    require(io.restarted == story_restarted, "the production platform does not reset on restart");
    require(text_has(response, "Restarting."), "restart discarded the current response");

    require(here.room_object == start_room, "restart did not return to the start room");
    require(!room_seen(64), "restart kept an old visited room");
    require(graph.count == 0, "restart kept the trail");
    require(!world.puzzle_map.valid, "restart kept the puzzle map");
    require(!zork3_mirror_pine_open(), "restart kept the mirror door state");
    require(transcript_count == 1, "restart kept the old transcript");

    require(write_progress(), "save after restart failed");
    memset(world.visited, 0, sizeof(world.visited));
    require(restore_progress(), "restore after restart failed");
    require(!room_seen(64), "restart save kept an old visited room");
}

void check_pause_from_room_menus(void) {
    fixture = "Pause from room menus";
    fixture_line = 0;
    start_story(0, 7);
    unsigned turn = z_global(2);

    tap_button('u');
    expect_screen(PATHS);
    require(path_count > 1, "the test room needs multiple paths");
    select_row(1);
    audio_take_ui_cue();
    tap_button('t');
    expect_screen(PAUSE);
    require(nav.selected == 0 && audio_take_ui_cue() == AUDIO_CUE_PANEL,
            "Start from Paths did not open Pause on Resume");
    tap_button('t');
    expect_screen(PATHS);
    require(nav.selected == 1, "Start did not resume the selected path");
    open_pause_row(2);
    accept_save_replacement();
    expect_screen(PATHS);
    require(has_progress && nav.selected == 1, "saving did not resume the selected path");
    tap_button('b');

    tap_button('s');
    expect_screen(BAG);
    tap_button('t');
    expect_screen(PAUSE);
    tap_button('a');
    expect_screen(BAG);
    tap_button('b');

    open_room_actions();
    room_option("Nearby objects");
    expect_screen(NEARBY);
    tap_button('a');
    expect_screen(VERBS);
    unsigned verb = nav.selected, object = action_object;
    open_pause_row(PAUSE_AUDIO_ROW);
    expect_screen(AUDIO_SETTINGS);
    tap_button('t');
    expect_screen(VERBS);
    require(nav.selected == verb && action_object == object,
            "Start did not resume the same object action after visiting settings");
    tap_button('t');
    expect_screen(PAUSE);
    tap_button('b');
    expect_screen(VERBS);
    require(z_global(2) == turn, "pausing from a room menu spent a story turn");
}

// A new run asks before its first save replaces another run's; later ones do not.
void check_save_replacement_confirm(void) {
    fixture = "saving over another run";
    static uint8_t earlier[SRAM_SIZE];
    for (unsigned game = 0; game < CHAPTERS; game++) {
        memset(qa_sram, 0, sizeof(qa_sram));
        start_story(game, 7);
        open_pause_row(2);
        expect_screen(EXPLORE);
        require(has_progress, "a first save asked to replace nothing");
        send_command("wait");
        finish_turn();
        open_pause_row(2);
        expect_screen(EXPLORE);
        require(has_progress, "saving the same run again asked first");
        memcpy(earlier, qa_sram, sizeof(earlier));

        // B, the first row and Start all keep the earlier save.
        start_story(game, 7);
        require(save_exists(qa_sram, game), "a new run lost the earlier save");
        open_pause_row(2);
        expect_screen(SAVE_CONFIRM);
        render();
        tap_button('b');
        expect_screen(PAUSE);
        require(nav.selected == 2, "B did not return to Save game");
        tap_button('a');
        expect_screen(SAVE_CONFIRM);
        tap_button('a');
        expect_screen(PAUSE);
        tap_button('a');
        tap_button('t');
        expect_screen(EXPLORE);

        // A typed save asks too, and B returns to the keyboard.
        open_command(EXPLORE);
        append_picker_word("save");
        update(KEY_START);
        expect_screen(SAVE_CONFIRM);
        tap_button('b');
        expect_screen(COMMAND);
        require(!strncmp(keyboard.text, "save", 4), "B lost the typed command");
        require(!io.save(), "the story's own save replaced another run");
        nav.screen = EXPLORE;
        require(!memcmp(earlier, qa_sram, sizeof(earlier)), "the earlier save changed without a yes");

        open_pause_row(2);
        select_row(1);
        tap_button('a');
        expect_screen(EXPLORE);
        require(has_progress && memcmp(earlier, qa_sram, sizeof(earlier)), "the confirmed save was not written");
        send_command("wait");
        finish_turn();
        open_pause_row(2);
        expect_screen(EXPLORE);

        // Continuing a save makes it this run's.
        send_command("wait");
        finish_turn();
        restore_saved_game();
        finish_turn();
        open_pause_row(2);
        expect_screen(EXPLORE);
    }
    puts("Saving over another run asked first in all three chapters.");
}
