// Hints and Next steps.

#include "button_replay.h"
#include "story/zork1/ids.h"
#include "story/zork3/ids.h"

// A next step fits the two lines of the Objectives panel.
static bool next_step_fits(const NextStep *step) {
    const char *end;
    const char *rest = wrap_line(step->text, OBJECTIVE_TEXT_W, &end);
    return !*wrap_line(rest, OBJECTIVE_TEXT_W, &end);
}

// Every next step the Objectives screen could show now must fit its panel,
// belong to one of the story's objectives and link to a real guide question,
// and the candidate list must never fill up (that would silently drop steps).
// The objectives found and done stay marked from turn to turn, never include
// one that only passes, and are never done before they are found.
bool check_next_step_candidates(void) {
    NextStepList list;
    next_steps_collect(&list, here.chapter, here.room_object, world.visited);
    const StoryObjectives *goals = story_objectives(here.chapter);
    require(list.count < NEXT_STEP_CANDIDATES, "Next steps ran out of room for suggestions");
    uint32_t passing = 0;
    for (unsigned i = 0; i < goals->count; i++)
        if (goals->items[i].passing) passing |= 1u << i;
    uint32_t found = world.objectives_found, done = world.objectives_done;
    require(!(found & passing) && (done & ~found) == 0, "an objective's marks broke their rules");
    for (unsigned i = 0; i < list.count; i++) {
        require(list.items[i].objective < goals->count, "a next step belongs to no objective");
        require(next_step_fits(&list.items[i]), "a Next steps suggestion is longer than two lines");
        if (list.items[i].topic && !next_step_topic(&list.items[i])) {
            fprintf(stderr, "Next steps topic not in the guide: %s\n", list.items[i].topic);
            exit(EXIT_FAILURE);
        }
        for (unsigned j = 0; j < i; j++)
            require(list.items[i].text != list.items[j].text, "a Next steps suggestion was offered twice");
    }
    return list.count != 0;
}

static void check_hint_section(unsigned *topics, unsigned *clues, unsigned *long_clues) {
    expect_screen(HINT_BROWSER);
    unsigned rows = hint_browser_count();
    for (unsigned row = 0; row < rows; row++) {
        select_row(row);
        const HintEntry *entry = hint_browser_entry(nav.selected);
        tap_button('a');
        if (!entry->clues) {
            check_hint_section(topics, clues, long_clues);
        } else {
            expect_screen(HINTS);
            require(!hint_step && !hint_offset, "opening a guide topic revealed a clue");
            (*topics)++;
            for (unsigned step = 1; step <= entry->count; step++) {
                tap_button('a');
                require(hint_step == step && !hint_offset && hint_text() == entry->clues[step - 1],
                        "guide did not reveal the correct clue");
                require(!text_has(hint_text(), "&gt;") && !text_has(hint_text(), "&lt;") &&
                        !text_has(hint_text(), "&amp;") && !text_has(hint_text(), "<pre>") &&
                        !text_has(hint_text(), "<li>"), "guide exposed source markup");
                (*clues)++;
                if (next_hint_page(hint_text(), 0)) {
                    (*long_clues)++;
                    render();
                    require(!footer_key_color(KEY_LEFT, UI_GOLD), "hint back arrow stayed gold on the first page");
                    require(footer_key_color(KEY_LEFT, UI_DIM), "hint back arrow was not dimmed on the first page");
                    require(footer_key_color(KEY_RIGHT, UI_GOLD), "hint forward arrow was dim with more pages");
                    while (next_hint_page(hint_text(), hint_offset) != hint_offset) {
                        unsigned previous = hint_offset;
                        tap_button('>');
                        require(hint_offset > previous, "Right did not page the long clue forward");
                    }
                    render();
                    require(!footer_key_color(KEY_RIGHT, UI_GOLD), "hint forward arrow stayed gold on the last page");
                    require(footer_key_color(KEY_RIGHT, UI_DIM), "hint forward arrow was not dimmed on the last page");
                    require(footer_key_color(KEY_LEFT, UI_GOLD), "hint back arrow was dim on the last page");
                    while (hint_offset) {
                        unsigned previous = hint_offset;
                        tap_button('<');
                        require(hint_offset < previous, "Left did not return to the clue's previous page");
                    }
                }
                render();
            }
            tap_button('a');
            require(hint_step == entry->count, "guide advanced past its last clue");
            if (entry->count > 1) {
                tap_button('l');
                require(hint_step == entry->count - 1u, "guide could not return to its previous clue");
            }
        }
        tap_button('b');
        expect_screen(HINT_BROWSER);
        require(nav.selected == row, "Back did not return to the guide's selected row");
    }
}

void check_full_hint_guides(void) {
    static const unsigned expected_topics[] = {96, 104, 92};
    static const unsigned expected_clues[] = {259, 287, 259};
    fixture = "Trilogy InvisiClues guide";
    fixture_line = 0;
    for (unsigned game = 0; game < CHAPTERS; game++) {
        start_story(game, 7);
        unsigned room = here.room_object, turn = z_global(2), score = z_global(1);
        uint32_t random = z_resume().random;
        tap_button('t');
        expect_screen(PAUSE);
        select_row(PAUSE_HINTS_ROW);
        tap_button('a');
        expect_screen(HINT_HOME);
        select_row(ALL_HINTS);
        tap_button('a');
        unsigned topics = 0, clues = 0, long_clues = 0;
        check_hint_section(&topics, &clues, &long_clues);
        require(topics == expected_topics[game] && clues == expected_clues[game] && long_clues,
                "guide topics, clues, or pagination coverage is incomplete");
        tap_button('b');
        expect_screen(HINT_HOME);
        require(nav.selected == ALL_HINTS, "Back did not return to Browse all hints");
        tap_button('b');
        expect_screen(PAUSE);
        tap_button('t');
        expect_screen(EXPLORE);
        require(here.room_object == room && z_global(2) == turn && z_global(1) == score &&
                z_resume().random == random, "browsing guide changed the story");
        printf("Zork %u InvisiClues passed (%u entries, %u clues and appendix pages).\n", game + 1, topics, clues);
    }
}

void check_context_ship_visibility(void) {
    static const char *const saves[] = {
        "qa/mgba-room-gallery/route-data/zork-iii-audit/route-181-lit.sav",
        "qa/mgba-room-gallery/route-data/zork-iii-audit/sailor-visible.sav"
    };
    fixture = "Zork III contextual ship hint";
    fixture_line = 0;
    for (unsigned i = 0; i < sizeof(saves) / sizeof(saves[0]); i++) {
        restore_checkpoint(2, saves[i]);
        require(here.room_object == 181, "ship checkpoint did not reach Flathead Ocean");
        tap_button('t');
        expect_screen(PAUSE);
        select_row(PAUSE_HINTS_ROW);
        tap_button('a');
        expect_screen(HINT_HOME);
        tap_button('a');
        expect_screen(HINT_BROWSER);
        const ContextHint *hint = context_hint_at(0);
        if (i == 0) require(!hint, "hints revealed the ship before it appeared");
        else require(hint && hint->target == ZORK3_VIKING_SHIP, "visible ship did not get a contextual hint");
    }
    puts("Zork III contextual ship hint passed visible and absent states.");

    // The unicorn comes and goes at the end of the garden.
    for (unsigned visible = 0; visible < 2; visible++) {
        replay_route_commands(1, "tests/fixtures/zork2-button-route.tsv", 4372, visible ? "exit" : "enter gazebo", visible + 1);
        if (visible) award_command("exit");
        fixture = "Zork II contextual unicorn hint";
        require(here.room_object == ZORK2_NORTH_END_OF_GARDEN, "the route did not reach the end of the garden");
        tap_button('t');
        select_row(PAUSE_HINTS_ROW);
        tap_button('a');
        expect_screen(HINT_HOME);
        tap_button('a');
        expect_screen(HINT_BROWSER);
        const ContextHint *hint = context_hint_at(0);
        if (!visible) require(!hint, "hints revealed the unicorn before it appeared");
        else require(hint && hint->target == ZORK2_UNICORN_26 && !strcmp(hint->label, "Unicorn"),
                     "the visible unicorn did not get a contextual hint");
    }
    puts("Zork II contextual unicorn hint passed visible and absent states.");

    // Pushed into the Jewel Room, the gold machine still offers its hints, and
    // they point at the cage's plaque before they name the year.
    replay_route_commands(2, "tests/fixtures/zork3-button-route.tsv", 15, "enter gold machine", 1);
    fixture = "Zork III gold machine hint";
    require(here.room_object == ZORK3_JEWEL_PRESENT, "the route did not bring the gold machine to the Jewel Room");
    tap_button('t');
    select_row(PAUSE_HINTS_ROW);
    tap_button('a');
    expect_screen(HINT_HOME);
    tap_button('a');
    expect_screen(HINT_BROWSER);
    unsigned row = room_hint_rows();
    while (row < local_hint_rows() && !(context_hint_at(row - room_hint_rows()) &&
                                        context_hint_at(row - room_hint_rows())->target == ZORK3_GOLD_MACHINE))
        row++;
    require(row < local_hint_rows(), "the gold machine had no hint in the Jewel Room");
    const HintEntry *machine = hint_browser_entry(row);
    int plaque = -1, year = -1;
    for (unsigned i = 0; i < machine->count; i++) {
        if (plaque < 0 && text_has(machine->clues[i], "bronze plaque")) plaque = (int)i;
        if (year < 0 && text_has(machine->clues[i], "776")) year = (int)i;
    }
    require(plaque > 0 && year > plaque && year == (int)machine->count - 1,
            "the gold machine's hints named the year before pointing to the plaque");
    tap_button('b');
    expect_screen(HINT_HOME);
    tap_button('b');
    tap_button('t');
    puts("Zork III gold machine hint passed: the plaque comes before the year.");
}

static void open_hint_home(void) {
    tap_button('t');
    expect_screen(PAUSE);
    select_row(PAUSE_HINTS_ROW);
    tap_button('a');
    expect_screen(HINT_HOME);
}

static void close_objectives(void) {
    expect_screen(PAUSE);
    require(nav.selected == PAUSE_OBJECTIVES_ROW, "Back from Objectives lost its row");
    tap_button('t');
    expect_screen(EXPLORE);
}

static bool open_next_steps(void) {
    if (nav.screen == HINT_HOME) tap_button('b');
    open_pause_row(PAUSE_OBJECTIVES_ROW);
    expect_screen(OBJECTIVES);
    return story_objectives_list()->count != 0;
}

static bool shows_next_step(const char *expected) {
    expect_screen(OBJECTIVES);
    NextStep steps[NEXT_STEP_LIMIT];
    unsigned count = story_next_steps(steps);
    for (unsigned i = 0; i < count; i++)
        if (!strcmp(steps[i].text, expected)) return true;
    return false;
}

// The Objectives row whose next step is these words, or -1.
static int objective_row(const char *step) {
    const ObjectiveList *list = story_objectives_list();
    for (unsigned i = 0; i < list->count; i++)
        if (list->items[i].step.text && !strcmp(list->items[i].step.text, step)) return (int)i;
    return -1;
}

// Renders the open hint page and reports whether its gold headline begins with
// the first line of this question.
bool frame_shows_hint_question(const char *question) {
    render();
    const char *line_end;
    wrap_line(question, 222, &line_end);
    char first_line[96];
    unsigned length = (unsigned)(line_end - question);
    require(length < sizeof first_line, "guide question line too long for the check");
    memcpy(first_line, question, length);
    first_line[length] = 0;
    return frame_has_label(9, 19, first_line, UI_GOLD);
}

void check_replay_hint(const ReplayHintCheckpoint *checkpoint, bool before) {
    unsigned room = here.room_object, turn = z_global(2), score = z_global(1);
    unsigned story_page = page, previous_focus = focus, log_size = transcript_used;
    uint32_t random = z_resume().random;
    open_hint_home();
    if (before) {
        tap_button('a');
        expect_screen(HINT_BROWSER);
        unsigned row = 0;
        if (checkpoint->context) {
            for (row = room_hint_rows(); row < local_hint_rows(); row++) {
                const ContextHint *context = hint_browser_context(row);
                if (context && !strcmp(context->label, checkpoint->context)) break;
            }
            require(row < local_hint_rows(), "the active puzzle did not get its contextual hint");
        } else require(room_hint_rows(), "the current room did not get its local hint");
        select_row(row);
        const HintEntry *topic = hint_browser_entry(row);
        const char *first_clue = topic ? topic->clues[0] : current_room_hint()->steps[0];
        tap_button('a');
        expect_screen(HINTS);
        require(hint_topic == topic && !hint_step && !hint_offset, "opening the topic did not preserve the selected clue");
        if (topic)
            require(frame_shows_hint_question(topic->title),
                    "an opened room hint did not show the guide's full question");
        audio_take_ui_cue();
        tap_button('a');
        require(hint_step == 1 && hint_text() == first_clue, "the puzzle did not reveal its first clue");
        require(audio_take_ui_cue() == AUDIO_CUE_HINT, "revealing a hint did not play its cue");
        render();
        tap_button('b');
        expect_screen(HINT_BROWSER);
        tap_button('b');
        expect_screen(HINT_HOME);
    }
    bool opened = open_next_steps();
    require((opened && shows_next_step(checkpoint->current_step)) == before,
            "the next step did not reflect the puzzle milestone");
    if (checkpoint->next_step)
        require((opened && shows_next_step(checkpoint->next_step)) != before,
                "the follow-up suggestion appeared at the wrong point");
    render();
    tap_button('b');
    close_objectives();
    require(!status.busy && here.room_object == room && z_global(2) == turn && z_global(1) == score &&
            page == story_page && focus == previous_focus && transcript_used == log_size &&
            z_resume().random == random, "examining a hint changed the replay state");
}

static void check_next_steps(const char *expected, bool visible) {
    unsigned room = here.room_object, turn = z_global(2), score = z_global(1);
    bool opened = open_next_steps();
    require((opened && shows_next_step(expected)) == visible,
            "next step did not match exploration and puzzle progress");
    render();
    tap_button('b');
    close_objectives();
    require(here.room_object == room && z_global(2) == turn && z_global(1) == score,
            "reading next steps changed the story");
}

void check_cross_room_next_steps(void) {
    fixture = "Zork III next steps across rooms";
    fixture_line = 0;
    const char *beam_step = "Bring the sword to the Beam Room.";
    const char *button_step = "Check the controls in the Button Room.";
    start_story(2, 15);
    check_next_steps(beam_step, false);

    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/beam-before.sav");
    walk_to(2, ZORK3_BUTTON_ROOM);
    check_next_steps(beam_step, true);
    check_next_steps(button_step, false);
    walk_to(0, ZORK3_BEAM_ROOM);
    open_target(27);
    choose_group(TOOLS);
    choose_verb("break");
    choose_argument("sword");
    finish_command("break red beam of light with sword");
    check_next_steps(beam_step, false);
    check_next_steps(button_step, true);
    puts("Zork III next steps passed discovery, cross-room suggestions, and puzzle progress.");
}

void check_hint_word_fingerprints(void) {
    static const struct {
        const char *checkpoint;
        const char *command;
        const char *expected;
        const char *equivalent;
    } probes[] = {
        {"route-64-lit", "zork", "At your service!", NULL},
        {"route-64-lit", "xyzzy", "Fool.", "plugh"},
        {"route-64-lit", "walk around house", "North of House", NULL},
        {"route-64-lit", "find house", "It's right here!", NULL},
        {"route-64-lit", "find hands", "Within six feet of your head", NULL},
        {"route-64-lit", "find teeth", "You find it.", NULL},
        {"route-64-lit", "find me", "You're around here somewhere", NULL},
        {"route-64-lit", "chomp", "Preposterous!", NULL},
        {"route-64-lit", "win", "Naturally!", NULL},
        {"route-64-lit", "mumble", "You'll have to speak up", "sigh"},
        {"route-64-lit", "repent", "too late", NULL},
        {"route-64-lit", "what is grue", "sinister, lurking presence", NULL},
        {"route-64-lit", "what is zorkmid", "unit of currency", NULL},
        {"route-64-lit", "yell", "Aaaarrrrgggghhhh!", "scream"},
        {"route-64-lit", "smell house", "smells like a white house", NULL},
        {"route-27-lit", "walk around house", "can't see any house here", NULL},
        {"route-178-lit", "oil bolt", "oil the bolt with?", NULL},
        {"route-178-lit", "lubricate bolt", "lubricate the bolt with?", NULL},
        {"grating-buried", "count leaves", "69,105 leaves", NULL},
        {"route-129-lit", "count candles", "objects in a pair", NULL},
        {"route-129-lit", "count matches", "You have 5 matches", NULL},
        {"troll-armed", "hello troll", "troll bows his head", NULL},
        {"troll-armed", "listen to troll", "in his guttural tongue", NULL},
        {"route-82-lit", "hello thief", "thief bows his head", NULL},
        {"route-82-lit", "listen to thief", "not been formally introduced", NULL},
        {"route-78-lit", "hello cyclops", "cyclops bows his head", NULL},
        {"route-78-lit", "listen to cyclops", "stomach rumbling", NULL},
        {"qa/mgba-room-gallery/checkpoints/zork-1-room-32.sav",
         "walk around forest", "dimly lit forest", NULL},
    };
    const char *checkpoint = "";
    for (unsigned i = 0; i < sizeof(probes) / sizeof(*probes); i++) {
        fixture = probes[i].command;
        fixture_line = 0;
        if (strcmp(checkpoint, probes[i].checkpoint)) {
            checkpoint = probes[i].checkpoint;
            char path[160];
            snprintf(path, sizeof(path), "qa/mgba-room-gallery/route-data/zork-i-mine-audit/%s.sav",
                     checkpoint);
            restore_checkpoint(0, strchr(checkpoint, '/') ? checkpoint : path);
        }
        unsigned saved_room = z_global(0);
        char reply[1024];
        ZProbeEffect effect;
        require(z_probe_with_effect(probes[i].command, reply, sizeof(reply), 200000, &effect) &&
                effect.valid && text_has(reply, probes[i].expected),
                "hint command did not produce its expected reply and fingerprint");
        if (probes[i].equivalent) {
            char alias_reply[1024];
            ZProbeEffect alias;
            require(z_probe_with_effect(probes[i].equivalent, alias_reply, sizeof(alias_reply),
                                        200000, &alias) &&
                    alias.valid && alias.first == effect.first && alias.second == effect.second &&
                    !strcmp(alias_reply, reply), "hint alias produced a different reply or fingerprint");
        }
        require(z_global(0) == saved_room, "hint probe changed the live room");
    }
}

// Suggestions for the room the player is standing in come first, ahead of
// earlier puzzles elsewhere that are still open.
void check_next_steps_room_first(void) {
    fixture = "Zork I next steps ordering and hint links";
    fixture_line = 0;
    const char *dam = "Find a way to open the gates of the dam.";
    replay_route_commands(0, "tests/fixtures/zork1-button-route.tsv", 7, "turn bolt with wrench", 1);
    require(here.room_object == 178, "the route did not reach the Dam");
    unsigned turn = z_global(2);
    NextStep steps[NEXT_STEP_LIMIT];
    unsigned count = story_next_steps(steps);
    require(count >= 2, "the Dam checkpoint did not offer several suggestions");
    require(!strcmp(steps[0].text, dam), "the current room's suggestion was not listed first");

    // A opens the linked question; B comes back to the same row.
    require(open_next_steps(), "Next steps was not available with open suggestions");
    require(nav.selected == 0, "Objectives did not start on its first row");
    require(objective_row(dam) == 0 && story_objectives_list()->items[0].here,
            "the Dam's objective was not listed first, marked Here");
    render();
    require(frame_has_label(12, 4, "Objectives", UI_PAPER), "the Objectives screen lost its header");
    require(frame_has_label(OBJECTIVE_RIGHT - label_width("Here"), OBJECTIVE_ROW_Y + 2, "Here", UI_BACK),
            "the Dam's objective was not tagged Here");
    require(footer_key_color(KEY_SELECT, UI_DIM), "Mark was offered for the room the player is in");
    require(footer_key_color(KEY_A, UI_GOLD), "Select was dimmed for a suggestion with a guide question");
    tap_button('a');
    expect_screen(HINTS);
    // The suggestion's own words are the first hint, already shown; the
    // guide's clues follow, from the vaguest to the specific answer.
    require(hint_topic && !strcmp(hint_topic->title, "How is the control panel operated?") && hint_step == 1 &&
                !strcmp(hint_text(), dam),
            "Select did not open the suggestion's guide question with the suggestion as its first hint");
    render();
    require(frame_has_label(12, 4, "Objectives", UI_PAPER), "the linked hint did not keep the Objectives header");
    tap_button('a');
    require(hint_step == 2 && hint_text() == hint_topic->clues[0], "the second hint was not the guide's first clue");
    while (hint_step <= hint_topic->count) {
        require(!strstr(hint_text(), "yellow button"), "the specific answer came before a vaguer clue");
        tap_button('a');
    }
    require(strstr(hint_text(), "yellow button"), "the last hint was not the specific answer");
    while (hint_step > 1) tap_button('l');
    require(hint_step == 1 && !strcmp(hint_text(), dam), "Prev did not return to the suggestion's own words");
    tap_button('b');
    expect_screen(OBJECTIVES);
    require(nav.selected == 0, "Back from the hint did not return to the same suggestion");

    tap_button('b');
    close_objectives();
    require(z_global(2) == turn, "browsing Next steps used a turn");

    award_command("turn bolt with wrench");
    count = story_next_steps(steps);
    for (unsigned i = 0; i < count; i++)
        require(strcmp(steps[i].text, dam), "opening the gates left its suggestion");

    // Back in the Living Room with treasures, the trophy case suggestion leads
    // with the first clue of the cartridge's own Getting started question about
    // the case, and opens that question with the clue already shown.
    replay_route_commands(0, "tests/fixtures/zork1-button-route.tsv", 7, "put trunk of jewels in trophy case", 1);
    count = story_next_steps(steps);
    require(count >= 2 && next_step_topic(&steps[0]) &&
            !strcmp(next_step_topic(&steps[0])->title, "Where do I put the treasures I find?") &&
            steps[0].text == next_step_topic(&steps[0])->clues[0],
            "the Living Room did not lead with its trophy case suggestion");
    require(open_next_steps(), "Next steps was not available in the Living Room");
    require(objective_row(steps[0].text) == 0, "the trophy case objective was not listed first");
    render();
    require(footer_key_color(KEY_A, UI_GOLD), "Select was dimmed for the trophy case suggestion");
    tap_button('a');
    expect_screen(HINTS);
    require(hint_topic && !strcmp(hint_topic->title, "Where do I put the treasures I find?") && hint_step == 1,
            "Select did not open the trophy case question with its first clue shown");
    tap_button('b');
    expect_screen(OBJECTIVES);
    tap_button('b');
    close_objectives();
    puts("Next steps listed the current room first, opened linked hints, and cleared the dam suggestion once solved.");
}

static bool shows_hint_nudge(void) {
    render();
    for (int x = 60; x + label_width("Hint available") <= SCREEN_W; x++)
        if (frame_has_label(x, TEXT_Y + 3, "Hint available", UI_BACK)) return true;
    return false;
}

// Hint nudges flag a room once it has had three steps of attention: one per
// arrival and one per five turns spent there, while a hinted goal is open.
void check_hint_nudges(void) {
    enum { DAM = 178 };
    save_write_difficulty(SRAM, DIFFICULTY_HINTS);
    replay_route_commands(0, "tests/fixtures/zork1-button-route.tsv", 7, "turn bolt with wrench", 1);
    fixture = "hint nudges";
    require(here.room_object == DAM, "the route did not reach the Dam");
    for (unsigned i = 0; i < ROOM_ATTENTION_BYTES; i++) room_attention[i] = 0;
    award_command("down");
    award_command("up");
    require(here.room_object == DAM && room_attention_level(DAM) == 1, "arriving did not count as attention");
    for (unsigned i = 0; i < HINT_NUDGE_TURNS; i++) award_command("look");
    require(room_attention_level(DAM) == 2 && !status.hint_nudge && !shows_hint_nudge(),
            "the Dam was flagged before it had full attention");
    for (unsigned i = 0; i < HINT_NUDGE_TURNS; i++) award_command("look");
    require(status.hint_nudge && shows_hint_nudge(), "the Dam was not flagged after three steps of attention");
    z_set_difficulty(0);
    require(!shows_hint_nudge(), "the hint nudge showed with the option off");
    z_set_difficulty(DIFFICULTY_HINTS);
    require(write_progress(), "could not save the room attention");
    for (unsigned i = 0; i < ROOM_ATTENTION_BYTES; i++) room_attention[i] = 0;
    restore_saved_game(); finish_turn();
    require(room_attention_level(DAM) == ROOM_ATTENTION_FULL && status.hint_nudge,
            "restoring the save lost the room attention");
    award_command("turn bolt with wrench");
    require(!status.hint_nudge && !shows_hint_nudge(), "the hint nudge stayed after the dam puzzle was solved");
    save_write_difficulty(SRAM, 0);
    z_set_difficulty(0);
    puts("Hint nudges passed arrivals, turns spent, the option, save and restore, and clearing once solved.");
}

// After dying in Zork I with the Altar already visited, the player wanders as a
// spirit. Next steps then offers only the way back to life, and clears it once
// the player prays at the Altar.
void check_next_steps_spirit(void) {
    fixture = "Zork I next steps as a spirit";
    fixture_line = 0;
    const char *revive = "Find a way to resurrect yourself.";
    replay_route_commands(0, "tests/fixtures/zork1-button-route.tsv", 7, "read black book", 1);
    static const char *const die[] = {"down", "turn off brass lantern", "north", "north", "north"};
    for (unsigned i = 0; i < sizeof die / sizeof *die; i++) award_command(die[i]);
    require(zork1_player_is_ghost(), "the grue did not leave the player a spirit");
    NextStep steps[NEXT_STEP_LIMIT];
    require(story_next_steps(steps) == 1 && !strcmp(steps[0].text, revive) && next_step_topic(&steps[0]),
            "a spirit was not told only to come back to life");
    static const char *const walk[] = {"up", "north", "north", "north", "southeast", "east", "down", "south", "south"};
    for (unsigned i = 0; i < sizeof walk / sizeof *walk; i++) award_command(walk[i]);
    require(here.room_object == 129, "the spirit did not reach the Altar");
    require(story_next_steps(steps) == 1, "the spirit's suggestion changed before praying");
    award_command("pray");
    require(!zork1_player_is_ghost(), "praying at the Altar did not restore the player");
    unsigned count = story_next_steps(steps);
    for (unsigned i = 0; i < count; i++)
        require(strcmp(steps[i].text, revive), "the spirit suggestion outlasted coming back to life");
    puts("Zork I next steps guided a spirit back to life and cleared once revived.");
}

// True when Next steps would offer this suggestion now; also checks every
// suggestion fits its row and links to a real guide question.
static bool offers_step(const char *expected) {
    check_next_step_candidates();
    NextStepList list;
    next_steps_collect(&list, here.chapter, here.room_object, world.visited);
    for (unsigned i = 0; i < list.count; i++)
        if (!strcmp(list.items[i].text, expected)) return true;
    return false;
}

static void river_step(const char *command, const char *expected) {
    if (command) award_command(command);
    if (!offers_step(expected)) {
        fprintf(stderr, "after \"%s\" in room %u, Next steps did not offer \"%s\"\n",
                command ? command : "", here.room_object, expected);
        exit(EXIT_FAILURE);
    }
}

// The Objectives row for a step that can't wait comes first, tagged Now, both
// there and in the room's own suggestions.
static void check_urgent_step(const char *step) {
    const ObjectiveList *list = story_objectives_list();
    NextStep steps[NEXT_STEP_LIMIT];
    require(objective_row(step) == 0 && list->items[0].now, "a step that can't wait was not first and tagged Now");
    require(story_next_steps(steps) && !strcmp(steps[0].text, step), "a step that can't wait was not suggested first");
}

// Whether the chapter's guide still suggests something in answer to a question.
static bool guide_says(unsigned chapter, const char *title, const char *text) {
    NextStep step = {.topic = title};
    const HintEntry *topic = next_step_hint(chapter, &step);
    require(topic != NULL, "the guide lost a question");
    for (unsigned i = 0; i < topic->count; i++)
        if (text_has(topic->clues[i], text)) return true;
    return false;
}

// Chances that come only once: the princess leaves, the demon grants a single
// wish, and the man at the cliff doesn't wait long with his rope.
void check_one_time_steps(void) {
    static const char follow[] = "Follow the princess before she gets away.";
    static const char wish[] = "Choose the demon's one task carefully.";
    static const char rope[] = "Grab the rope before the man leaves.";
    static const char *const zork2 = "tests/fixtures/zork2-button-route.tsv";
    replay_route_commands(1, zork2, 4372, "kiss beautiful princess", 1);
    fixture = "Steps that come only once";
    award_command("kiss beautiful princess");
    check_urgent_step(follow);
    for (unsigned i = 0; i < 3; i++) award_command("wait");
    check_urgent_step(follow);
    for (unsigned i = 0; i < 20 && z_parent(ZORK2_PRINCESS); i++) award_command("wait");
    require(!z_parent(ZORK2_PRINCESS), "the princess never left");
    if (nav.screen == DEAD_END) continue_past_dead_end();
    require(objective_row(follow) < 0, "a princess who has gone could still be followed");
    const ObjectiveList *list = story_objectives_list();
    bool found = false;
    for (unsigned i = 0; i < list->count; i++) {
        if (list->items[i].step.text && !strcmp(list->items[i].step.text, "Follow the princess.")) {
            found = true;
            require(!list->items[i].done, "missing the princess counted as following her");
        }
    }
    require(found, "the princess's objective disappeared");

    replay_route_commands(1, zork2, 4372, "give coin to demon", 1);
    fixture = "Steps that come only once";
    require(objective_row(wish) < 0, "the demon's task was offered before his fee was paid");
    award_command("give coin to demon");
    require(objective_row(wish) >= 0, "Objectives did not say that the demon grants one task");
    award_command("demon, give me wand");
    require(objective_row(wish) < 0, "the demon's task was offered after he had gone");
    require(!guide_says(1, "Can the demon help me?", "or to move the menhir") &&
                guide_says(1, "Can the demon help me?", "only one wish") &&
                !guide_says(1, "How do I move the menhir?", "Another way is to ask") &&
                guide_says(1, "How do I move the menhir?", "only one wish"),
            "the guide still spends the demon's wish on the menhir");

    replay_route_commands(2, "tests/fixtures/zork3-button-route.tsv", 15, "tie rope to chest", 1);
    fixture = "Steps that come only once";
    award_command("tie rope to chest");
    require(objective_row("Find a way up from the Cliff Ledge.") >= 0 && objective_row(rope) < 0,
            "the rope was offered before the man came back");
    for (unsigned i = 0; i < 6 && !z_global(ZORK3_CLIFF_MAN_HERE); i++) award_command("wait");
    check_urgent_step(rope);
    award_command("take rope");
    require(here.room_object == ZORK3_CLIFF_TOP && objective_row(rope) < 0, "the rope was offered from the cliff top");
    puts("One-time steps: the princess and the rope are tagged Now, and the demon's one wish is not spent on the menhir.");
}

// The Dungeon Master's costume has one piece with no goal of its own: the staff
// from the chest at the cliff. Once the costume is the goal, Objectives leads
// to it while the man at the cliff can still hand it over, nudge first.
void check_staff_step(void) {
    static const char step[] = "Find a wooden staff like the one the old man leans on.";
    replay_route_commands(2, "tests/fixtures/zork3-button-route.tsv", 15, "knock on wooden door", 1);
    fixture = "Staff step";
    require(z_parent(ZORK3_WOODEN_STAFF) == chapters[2].player && objective_row(step) < 0,
            "the staff was asked for while it was carried");
    stage_object(ZORK3_WOODEN_STAFF, 0);
    stage_object(ZORK3_CHEST, ZORK3_CLIFF_LEDGE);
    stage_global(ZORK3_CLIFF_MAN_CAME, 0);
    stage_global(ZORK3_CLIFF_MAN_HERE, 0);
    stage_global(ZORK3_CLIFF_ROPE_LOWERED, 0);
    int row = objective_row(step);
    require(row >= 0, "Objectives did not lead to the staff");
    const ObjectiveList *list = story_objectives_list();
    require(!strcmp(story_objectives(2)->items[list->items[row].id].title, "Dress for the job you want"),
            "the staff step was not part of the costume goal");
    const HintEntry *topic = next_step_hint(2, &list->items[row].step);
    require(topic && topic->count == 3 && !text_has(topic->clues[0], "chest") &&
                text_has(topic->clues[topic->count - 1], "Tie the rope to the chest"),
            "the staff's clues did not run from a nudge to the answer");
    require(guide_says(2, "What must I do to satisfy the old man at the large door?",
                       "Where can I find the wooden staff?"),
            "the costume question did not point to the staff");
    // He comes only once; after he leaves, nothing can lead to the staff.
    stage_global(ZORK3_CLIFF_MAN_CAME, 1);
    require(objective_row(step) < 0, "the staff was asked for after the man at the cliff left");
    stage_global(ZORK3_CLIFF_MAN_CAME, 0);
    stage_object(ZORK3_BROKEN_STAFF, ZORK3_CLIFF_TOP);
    require(objective_row(step) < 0, "the staff was asked for after it broke");
    puts("Objectives leads to the Dungeon Master's staff, nudge first, while the man at the cliff can still hand it over.");
}

// The guide's list of moves must carry the book out of the Royal Puzzle. The
// original booklet leaves one out.
void check_guide_puzzle_solution(void) {
    NextStep step = {.topic = "I'm lost in the puzzle. How do I get out?"};
    const HintEntry *topic = next_step_hint(2, &step);
    require(topic != NULL, "the guide lost its Royal Puzzle question");
    static const char intro[] = "will solve the puzzle.\nD. ";
    const char *moves = NULL;
    for (unsigned i = 0; i < topic->count && !moves; i++) moves = strstr(topic->clues[i], intro);
    require(moves != NULL, "the guide lost its Royal Puzzle solution");
    moves += sizeof intro - 1;

    replay_route_commands(2, "tests/fixtures/zork3-button-route.tsv", 15, "push east wall", 1);
    fixture = "The guide's Royal Puzzle solution";
    while (here.room_object == ZORK3_ROYAL_PUZZLE_ROOM) {
        const char *end = strchr(moves, '.');
        char command[COMMAND_SIZE];
        require(end && (size_t)(end - moves) < sizeof command, "the solution ended inside the puzzle");
        unsigned length = (unsigned)(end - moves);
        for (unsigned i = 0; i < length; i++)
            command[i] = moves[i] >= 'A' && moves[i] <= 'Z' ? (char)(moves[i] + 32) : moves[i];
        command[length] = 0;
        award_command(command);
        require(nav.screen != DEAD_END, "a move in the guide's solution lost the puzzle");
        moves = end + 1;
        while (*moves == ' ') moves++;
    }
    require(!strncmp(moves, "YELL", 4) && z_parent(ZORK3_ANCIENT_BOOK) == chapters[2].player,
            "the guide's solution did not carry the book out");
    puts("The guide's Royal Puzzle solution carries the book out.");
}

// Next steps keeps guiding the boat trip in Zork I: a sharp knife punctures
// the boat, the tube patches it, and the river runs from launch past the red
// buoy to Sandy Beach, including a landing that misses the buoy.
// Killing the thief loses any tool he holds, so while he has one still needed
// the step is to find it, not to fight him.
void check_thief_steps(void) {
    static const char find[] = "Find what's gone missing before you fight the thief.";
    static const char fight[] = "Defeat the thief in the Treasure Room when you're ready.";
    replay_route_commands(0, "tests/fixtures/zork1-button-route.tsv", 7, "attack thief with nasty knife", 1);
    fixture = "Thief next steps";
    require(objective_row(fight) >= 0 && objective_row(find) < 0, "the thief's step was not to fight him");
    static const uint8_t needed[] = {ZORK1_SCREWDRIVER, ZORK1_BRASS_BELL};
    for (unsigned i = 0; i < sizeof needed; i++) {
        unsigned holder = z_parent(needed[i]);
        stage_object(needed[i], ZORK1_THIEF);
        require(objective_row(find) >= 0 && objective_row(fight) < 0, "the thief could be fought with a needed thing in his bag");
        check_next_step_candidates();
        stage_object(needed[i], holder);
        require(objective_row(fight) >= 0 && objective_row(find) < 0, "a returned thing still counted as missing");
    }
    // A treasure inside something plain is lost with it when he dies.
    static const uint8_t hiding[][2] = {{ZORK1_BIRDS_NEST, ZORK1_EGG}, {ZORK1_RED_BUOY, ZORK1_LARGE_EMERALD}};
    for (unsigned i = 0; i < sizeof hiding / sizeof *hiding; i++) {
        unsigned container = z_parent(hiding[i][0]), treasure = z_parent(hiding[i][1]);
        stage_object(hiding[i][1], hiding[i][0]);
        stage_object(hiding[i][0], ZORK1_THIEF);
        require(objective_row(find) >= 0 && objective_row(fight) < 0, "the thief could be fought with a treasure hidden in his bag");
        stage_object(hiding[i][1], here.room_object);
        require(objective_row(find) < 0, "an empty container put off the fight");
        stage_object(hiding[i][0], container);
        stage_object(hiding[i][1], treasure);
    }
    // A treasure comes back when he dies, and a finished tool isn't missed.
    unsigned holder = z_parent(ZORK1_PAINTING);
    stage_object(ZORK1_PAINTING, ZORK1_THIEF);
    require(objective_row(find) < 0, "a stolen treasure put off the fight");
    stage_object(ZORK1_PAINTING, holder);
    stage_attribute(ZORK1_DIAMOND, ZORK1_ATTR_TOUCHED, true);
    stage_object(ZORK1_SCREWDRIVER, ZORK1_THIEF);
    require(objective_row(find) < 0, "a screwdriver no longer needed put off the fight");
    puts("The thief's next step waits for a needed tool he has taken.");
}

void check_river_next_steps(void) {
    replay_route_commands(0, "tests/fixtures/zork1-button-route.tsv", 7, "take pump", 3);
    fixture = "Zork I river next steps";
    require(here.room_object == ZORK1_LIVING_ROOM, "the route did not return to the Living Room");
    static const char *const to_dam_base[] = {"down", "north", "east", "east", "north", "north", "ne", "east", "down"};
    award_command("take nasty knife");
    award_command("take pump");
    for (unsigned i = 0; i < sizeof to_dam_base / sizeof *to_dam_base; i++) award_command(to_dam_base[i]);
    require(here.room_object == ZORK1_DAM_BASE, "the walk did not reach Dam Base");
    river_step("inflate plastic with pump", "Drop the nasty knife before you board the boat.");
    river_step("enter magic boat", "Get the tube in the Maintenance Room to patch the boat.");
    require(z_parent(ZORK1_PUNCTURED_BOAT) == ZORK1_DAM_BASE, "boarding with the knife did not puncture the boat");
    static const char *const to_tube[] = {"up", "north", "north", "take tube", "south", "south", "down"};
    for (unsigned i = 0; i < sizeof to_tube / sizeof *to_tube; i++) award_command(to_tube[i]);
    river_step(NULL, "Open the tube and squeeze it, then patch the boat with the gunk.");
    award_command("open tube");
    river_step("squeeze tube", "Patch the punctured boat with the gunk in your hand.");
    river_step("plug punctured boat with viscous material", "Find a way to inflate the pile of plastic at Dam Base.");
    river_step("inflate plastic with pump", "Drop the nasty knife before you board the boat.");
    river_step("drop nasty knife", "Board the boat at Dam Base.");
    river_step("enter magic boat", "Launch the boat from Room actions to reach the red buoy.");
    river_step("launch", "Wait and let the current carry you to the red buoy.");
    while (here.room_object != ZORK1_FRIGID_RIVER_182) {
        require(here.room_object != ZORK1_FRIGID_RIVER_53, "the boat drifted past the red buoy");
        award_command("wait");
        river_step(NULL, here.room_object == ZORK1_FRIGID_RIVER_182
                             ? "Take the red buoy, then land east at Sandy Beach at once."
                             : "Wait and let the current carry you to the red buoy.");
    }
    // Landing without the buoy sends the player back out for it.
    river_step("east", "Launch the boat from Room actions to reach the red buoy.");
    require(here.room_object == ZORK1_SANDY_BEACH, "landing east did not reach Sandy Beach");
    river_step("get out of magic boat", "Board the boat at Sandy Beach and launch it.");
    river_step("enter magic boat", "Launch the boat from Room actions to reach the red buoy.");
    river_step("launch", "Take the red buoy, then land east at Sandy Beach at once.");
    // Launching beside the buoy leaves one turn before the current moves on.
    river_step("take red buoy", "Land east right away. The falls are just downstream.");
    award_command("east");
    require(here.room_object == ZORK1_SHORE, "landing east from the last stretch did not reach the Shore");
    require(!offers_step("Carry the boat north to Sandy Beach and launch it there.") &&
            !offers_step("Launch the boat from Room actions to ride the river."),
            "the river trip stayed suggested after the buoy and Sandy Beach");
    award_command("get out of magic boat");
    award_command("north");
    river_step("northeast", "Search the sand in the Sandy Cave.");

    // On the winning route's first trip, taking the buoy leaves a turn to land.
    replay_route_commands(0, "tests/fixtures/zork1-button-route.tsv", 7, "take red buoy", 1);
    fixture = "Zork I river next steps";
    river_step("take red buoy", "Land east at Sandy Beach now, before the falls.");
    award_command("east");
    require(here.room_object == ZORK1_SANDY_BEACH, "landing east with the buoy did not reach Sandy Beach");
    require(!offers_step("Launch the boat from Room actions to ride the river."),
            "landing with the buoy still suggested the river");
    puts("Zork I next steps guided the boat from puncture and repair down the river to Sandy Beach.");
}

// The Objectives screen: every title fits its row beside a Here or Now tag,
// every goal fits the band beside the best score, and each default step fits
// the panel and links to a real guide question. At the Dam, Select marks an
// objective's room on the map and clears it again, and a save keeps the
// objectives found and done.
void check_objectives_tracker(void) {
    fixture = "Objectives tracker";
    fixture_line = 0;
    int tag = label_width("Here") > label_width("Now") ? label_width("Here") : label_width("Now");
    for (unsigned chapter = 0; chapter < CHAPTERS; chapter++) {
        const StoryObjectives *goals = story_objectives(chapter);
        require(goals && goals->goal && goals->count && goals->count <= OBJECTIVE_MAX, "a chapter has no objectives");
        char score[32], best[8];
        number(best, (int)goals->best_score);
        score[0] = 0;
        append_text(score, sizeof score, "Score ");
        append_text(score, sizeof score, best);
        append_text(score, sizeof score, "/");
        append_text(score, sizeof score, best);
        // The goal's count sits after it, as wide as it can get ("19/19").
        ObjectiveDetail goal_detail;
        objective_detail(chapter, NO_OBJECTIVE, world.visited, &goal_detail);
        int count_w = 0;
        if (goal_detail.total) {
            char count[16];
            counter_text(count, goal_detail.total, goal_detail.total);
            count_w = 6 + label_width(count);
        }
        if (8 + label_width(goals->goal) + count_w + 8 + label_width(score) > 232) {
            fprintf(stderr, "Goal does not fit beside its score: %s (%d)\n", goals->goal, label_width(goals->goal));
            exit(EXIT_FAILURE);
        }
        for (unsigned i = 0; i < goals->count; i++) {
            const Objective *goal = &goals->items[i];
            if (OBJECTIVE_TITLE_X + label_width(goal->title) + 4 + tag > OBJECTIVE_RIGHT) {
                fprintf(stderr, "Objective title too long: %s\n", goal->title);
                exit(EXIT_FAILURE);
            }
            for (unsigned j = 0; j < i; j++)
                require(strcmp(goal->title, goals->items[j].title), "two objectives share a title");
            // Every part fits its indented line, and its count fits the panel's first line.
            ObjectiveDetail detail;
            objective_detail(chapter, i, world.visited, &detail);
            require(detail.part_count <= OBJECTIVE_PART_MAX, "an objective has too many parts");
            for (unsigned p = 0; p < detail.part_count; p++)
                if (OBJECTIVE_PART_X + label_width(detail.parts[p].text) + 1 > OBJECTIVE_RIGHT) {
                    fprintf(stderr, "Objective part too long: %s\n", detail.parts[p].text);
                    exit(EXIT_FAILURE);
                }
            if (detail.total) {
                // The count shares the panel's first line with the objective's
                // place and hint count, leaving both lines below for its step.
                char count[16];
                counter_text(count, detail.total, detail.total);
                require(label_width(count) + 6 + label_width("99 hints") + 6 + label_width("Not explored yet") <=
                            OBJECTIVE_TEXT_W,
                        "an objective's count does not fit beside its place and hints");
            }
            NextStep step = {goal->room, (uint8_t)i, false, goal->step, goal->topic};
            if (goal->step) require(next_step_fits(&step), "an objective's step is longer than its panel");
            if (goal->topic && !next_step_hint(chapter, &step)) {
                fprintf(stderr, "Objective topic not in the guide: %s\n", goal->topic);
                exit(EXIT_FAILURE);
            }
        }
    }

    replay_route_commands(0, "tests/fixtures/zork1-button-route.tsv", 7, "turn bolt with wrench", 1);
    route_destination = 0;
    refresh_route_guidance();
    const ObjectiveList *list = story_objectives_list();
    int row = -1;
    for (unsigned i = 0; i < list->count && row < 0; i++) {
        unsigned room = list->items[i].step.room;
        if (!list->items[i].done && room && room != here.room_object && room_seen(room)) row = (int)i;
    }
    require(row >= 0, "no open objective at the Dam had a room to mark");
    unsigned room = list->items[row].step.room, turn = z_global(2);
    require(open_next_steps(), "Objectives was not available at the Dam");
    select_row((unsigned)row);
    render();
    require(footer_key_color(KEY_SELECT, UI_GOLD), "Mark was dimmed for an objective's explored room");
    tap_button('s');
    require(route_destination == room && nav.screen == OBJECTIVES && nav.selected == (unsigned)row,
            "Select did not mark the objective's room on the map");
    render();
    require(footer_key_color(KEY_SELECT, UI_GOLD), "the marked objective did not offer Unmark");
    tap_button('s');
    require(route_destination == 0, "Select did not clear the objective's mark");
    tap_button('s');
    tap_button('b');
    close_objectives();
    require(z_global(2) == turn && route_destination == room, "marking from Objectives used a turn or lost the mark");

    uint32_t found = world.objectives_found, done = world.objectives_done;
    require(found && done, "the Dam checkpoint had no objectives found and done");
    require(write_progress(), "could not save the objectives");
    world.objectives_found = world.objectives_done = 0;
    restore_saved_game();
    finish_turn();
    require(world.objectives_found == found && world.objectives_done == done,
            "restoring the save lost the objectives found and done");
    route_destination = 0;
    refresh_route_guidance();
    puts("Objectives passed titles, goals and steps for all three chapters, Mark from the list, and save and restore.");
}

// The objective titled this in the current chapter's table.
static unsigned objective_titled(const char *title) {
    const StoryObjectives *goals = story_objectives(here.chapter);
    for (unsigned i = 0; i < goals->count; i++)
        if (!strcmp(goals->items[i].title, title)) return i;
    fail("no objective has that title");
}

static ObjectiveDetail detail_of(const char *title) {
    ObjectiveDetail detail;
    objective_detail(here.chapter, title ? objective_titled(title) : NO_OBJECTIVE, world.visited, &detail);
    return detail;
}

// Whether the objective is listed, and whether it is checked off.
static bool objective_listed(const char *title, bool *done) {
    const ObjectiveList *list = story_objectives_list();
    unsigned id = objective_titled(title);
    for (unsigned i = 0; i < list->count; i++)
        if (list->items[i].id == id) {
            if (done) *done = list->items[i].done;
            return true;
        }
    return false;
}

// A part's state: -1 not listed yet, 0 open, 1 done.
static int part_state(const char *title, const char *part) {
    ObjectiveDetail detail = detail_of(title);
    for (unsigned p = 0; p < detail.part_count; p++)
        if (!strcmp(detail.parts[p].text, part))
            return detail.parts[p].done ? 1 : detail.parts[p].shown ? 0 : -1;
    fail("an objective has no part with those words");
}

// Opens Objectives on this objective and checks one indented line on screen.
static bool objective_screen_shows(const char *title, const char *text, Color color) {
    const ObjectiveList *list = story_objectives_list();
    unsigned id = objective_titled(title), row = 0;
    while (row < list->count && list->items[row].id != id) row++;
    require(row < list->count, "the objective was not listed");
    require(open_next_steps(), "Objectives was not available");
    select_row(row);
    render();
    bool shown = false;
    for (unsigned r = 0; r < OBJECTIVE_ROWS && !shown; r++)
        shown = frame_has_label(OBJECTIVE_PART_X, OBJECTIVE_ROW_Y + (int)r * OBJECTIVE_ROW_H + 2, text, color);
    tap_button('b');
    close_objectives();
    return shown;
}

// Opens Objectives on this objective and checks its panel's gold count, just
// before the hint count on the first line, and that its step keeps both lines.
static bool objective_panel_shows(const char *title, const char *count) {
    const ObjectiveList *list = story_objectives_list();
    unsigned id = objective_titled(title), row = 0;
    while (row < list->count && list->items[row].id != id) row++;
    require(row < list->count, "the objective was not listed");
    const char *end, *step = list->items[row].step.text;
    char second[64] = "";
    const char *rest = wrap_line(step, OBJECTIVE_TEXT_W, &end);
    if (*rest) {
        wrap_line(rest, OBJECTIVE_TEXT_W, &end);
        size_t n = (size_t)(end - rest) < sizeof second - 1 ? (size_t)(end - rest) : sizeof second - 1;
        memcpy(second, rest, n);
        second[n] = 0;
    }
    require(open_next_steps(), "Objectives was not available");
    select_row(row);
    render();
    char amount[16];
    next_step_amount(&list->items[row].step, amount);
    int count_x = 226 - label_width(amount) - 6 - label_width(count);
    bool shown = frame_has_label(count_x, OBJECTIVE_PANEL_Y + 3, count, UI_GOLD) &&
                 (!second[0] || frame_has_label(14, OBJECTIVE_PANEL_Y + 23, second, UI_PAPER));
    tap_button('b');
    close_objectives();
    return shown;
}

// Objectives with stages list them under the objective as they become plain,
// crossed out once done, with a dim line counting the ones not shown yet; the
// trophy case and the demon's gifts count up; and the Zork I maze is tracked.
void check_objective_stages(void) {
    // Zork I maze: found inside it, done once out the far side.
    replay_route_commands(0, "tests/fixtures/zork1-button-route.tsv", 7, "take leather bag of coins", 1);
    fixture = "Objective stages";
    bool done = true;
    require(objective_listed("Twisty little passages", &done) && !done,
            "the maze was not an open objective inside the maze");
    replay_route_commands(0, "tests/fixtures/zork1-button-route.tsv", 7, "ulysses", 1);
    fixture = "Objective stages";
    require(objective_listed("Twisty little passages", &done) && done,
            "reaching the Cyclops Room did not check off the maze");

    // Hades: each step stays hidden until it is done.
    replay_route_commands(0, "tests/fixtures/zork1-button-route.tsv", 7, "ring brass bell", 1);
    fixture = "Objective stages";
    const char *hades = "Give up the ghosts";
    require(part_state(hades, "Ring the bell") == -1 && part_state(hades, "Read the prayer") == -1,
            "a Hades step showed before it was done");
    require(objective_screen_shows(hades, "3 more steps", UI_LINE), "Hades did not count its 3 hidden steps");
    award_command("ring brass bell");
    require(part_state(hades, "Ring the bell") == 1 && part_state(hades, "Light the candles") == -1,
            "ringing the bell did not cross out only that step");
    require(objective_screen_shows(hades, "Ring the bell", UI_DIM), "the rung bell was not crossed out and dimmed");
    require(objective_screen_shows(hades, "2 more steps", UI_LINE), "Hades did not count the 2 steps left");
    award_command("take candles");
    award_command("light match");
    award_command("light candles with match");
    require(part_state(hades, "Light the candles") == 1, "lighting the candles was not crossed out");

    // Dam: the button shows from the start and crosses out once pressed.
    replay_route_commands(0, "tests/fixtures/zork1-button-route.tsv", 7, "press yellow button", 1);
    fixture = "Objective stages";
    const char *dam = "Dam busters";
    require(part_state(dam, "Light the green bubble") == 0 && part_state(dam, "Turn the bolt") == 0,
            "the Dam steps were not both shown and open");
    award_command("press yellow button");
    replay_route_commands(0, "tests/fixtures/zork1-button-route.tsv", 7, "turn bolt with wrench", 1);
    fixture = "Objective stages";
    require(part_state(dam, "Light the green bubble") == 1 && part_state(dam, "Turn the bolt") == 0,
            "the green bubble was not crossed out before the bolt");
    require(objective_screen_shows(dam, "Light the green bubble", UI_DIM), "the lit bubble was not drawn crossed out");
    require(objective_screen_shows(dam, "Turn the bolt", UI_PAPER), "the bolt step was not drawn open");

    // Trophy case: counts treasures in the case, nested ones included.
    replay_route_commands(0, "tests/fixtures/zork1-button-route.tsv", 7, "put torch in trophy case", 1);
    fixture = "Objective stages";
    ObjectiveDetail chest = detail_of(NULL);
    require(chest.total == 19 && chest.counted == 18, "the trophy case did not count 18 of 19 before the torch");
    award_command("put torch in trophy case");
    chest = detail_of(NULL);
    require(chest.counted == 19, "the trophy case did not reach 19 of 19");
    unsigned chest_id = objective_titled("Trophy case (350 to finish)");
    const ObjectiveList *completed = story_objectives_list();
    bool checked = false;
    for (unsigned i = 0; i < completed->count; i++)
        if (completed->items[i].id == chest_id) checked = completed->items[i].done;
    require(checked, "the full trophy case was not retained as a checked objective");

    // Zork II demon: counts the gifts up to the 10 it asks for.
    replay_route_commands(1, "tests/fixtures/zork2-button-route.tsv", 4372, "give portrait to demon", 1);
    fixture = "Objective stages";
    const char *demon = "Make a deal with the devil";
    ObjectiveDetail gifts = detail_of(demon);
    require(gifts.counted == 4, "the demon count was not 4 before the portrait");
    award_command("give portrait to demon");
    require(detail_of(demon).counted == 5, "giving the portrait did not count");
    require(objective_panel_shows(demon, "5/10"), "the panel did not show 5/10 beside the hint count");
    replay_route_commands(1, "tests/fixtures/zork2-button-route.tsv", 4372, "demon, give me wand", 1);
    fixture = "Objective stages";
    require(detail_of(demon).counted == 10, "the demon count did not reach 10 of 10");

    // Zork II volcano: the ledges show once the balloon lifts, one at a time.
    const char *volcano = "Up, up and away";
    replay_route_commands(1, "tests/fixtures/zork2-button-route.tsv", 4372, "enter basket", 1);
    fixture = "Objective stages";
    require(part_state(volcano, "Fill the balloon with hot air") == -1 &&
                part_state(volcano, "Land on the Narrow Ledge") == -1,
            "a volcano step showed before the balloon lifted");
    replay_route_commands(1, "tests/fixtures/zork2-button-route.tsv", 4372, "land", 1);
    fixture = "Objective stages";
    require(part_state(volcano, "Fill the balloon with hot air") == 1 &&
                part_state(volcano, "Land on the Narrow Ledge") == 0 &&
                part_state(volcano, "Land on the Wide Ledge") == -1,
            "the lifted balloon did not show the Narrow Ledge next");
    replay_route_commands(1, "tests/fixtures/zork2-button-route.tsv", 4372, "enter basket", 2);
    fixture = "Objective stages";
    require(part_state(volcano, "Land on the Narrow Ledge") == 1 && part_state(volcano, "Land on the Wide Ledge") == 0,
            "the Narrow Ledge was not crossed out with the Wide Ledge next");
    replay_route_commands(1, "tests/fixtures/zork2-button-route.tsv", 4372, "tie braided wire to hook", 2);
    fixture = "Objective stages";
    award_command("tie braided wire to hook");
    require(objective_listed(volcano, &done) && done, "landing on both ledges did not check off the volcano");

    // Zork III mirror: each step stays hidden until it is done.
    const char *mirror = "Work the mirror's controls";
    replay_route_commands(2, "tests/fixtures/zork3-button-route.tsv", 15, "lift short pole", 1);
    fixture = "Objective stages";
    require(part_state(mirror, "Step inside the mirror") == 1 &&
                part_state(mirror, "Move it past the guardians") == -1,
            "stepping inside the mirror was not crossed out alone");
    replay_route_commands(2, "tests/fixtures/zork3-button-route.tsv", 15, "push pine panel", 1);
    fixture = "Objective stages";
    require(part_state(mirror, "Move it past the guardians") == 1 &&
                part_state(mirror, "Get out at the Dungeon Entrance") == -1,
            "moving the mirror past the guardians was not crossed out");
    award_command("push pine panel");
    award_command("out");
    require(part_state(mirror, "Get out at the Dungeon Entrance") == 1, "leaving at the Dungeon Entrance was not crossed out");
    puts("Objective stages passed the maze, Hades, the Dam, the trophy case, the demon, the volcano and the mirror.");
}

// The six objectives added after the first stages: the Zork I mirrors, the
// Zork II dragon, ruby, Tiny Room door and sphere stands, and the Dungeon
// Master's things in Zork III.
void check_objective_gaps(void) {
    // Zork I mirrors: found at the mirror, done once rubbing it moves you.
    const char *mirrors = "Mirror, mirror";
    bool done = true;
    replay_route_commands(0, "tests/fixtures/zork1-button-route.tsv", 7, "north", 5);
    fixture = "Objective gaps";
    require(objective_listed(mirrors, &done) && !done, "the mirrors were not an open objective at the mirror");
    award_command("rub mirror");
    require(objective_listed(mirrors, &done) && done, "riding the mirror did not check off the mirrors");
    replay_route_commands(0, "tests/fixtures/zork1-button-route.tsv", 7, "north", 5);
    fixture = "Objective gaps";
    award_command("break mirror with sword");
    require(objective_listed(mirrors, &done) && done, "breaking the mirror did not close the mirrors");

    // Zork II Tiny Room door: each step stays hidden until it is done.
    const char *door = "Get through the Tiny Room's door";
    replay_route_commands(1, "tests/fixtures/zork2-button-route.tsv", 4372, "put place mat under door", 1);
    fixture = "Objective gaps";
    require(part_state(door, "Slide the place mat under the door") == -1 &&
                part_state(door, "Push the key out of the lock") == -1,
            "a Tiny Room step showed before it was done");
    award_command("put place mat under door");
    require(part_state(door, "Slide the place mat under the door") == 1 &&
                part_state(door, "Push the key out of the lock") == -1,
            "sliding the mat under the door was not crossed out alone");
    award_command("open metal lid");
    award_command("put letter opener in keyhole");
    require(part_state(door, "Push the key out of the lock") == 1 &&
                part_state(door, "Pull the mat back with the key") == -1,
            "pushing the key out was not crossed out");
    award_command("take place mat");
    require(part_state(door, "Pull the mat back with the key") == 1, "pulling the mat back was not crossed out");

    // Zork II dragon: following, then led into the Ice Room; the ruby after.
    const char *dragon = "Here be dragons", *ruby = "Explore past the melted glacier";
    replay_route_commands(1, "tests/fixtures/zork2-button-route.tsv", 4372, "attack dragon with elvish sword", 1);
    fixture = "Objective gaps";
    require(part_state(dragon, "Get the dragon to follow you") == -1, "the dragon's first step showed too soon");
    require(!objective_listed(ruby, NULL), "the ruby objective showed before the glacier melted");
    award_command("attack dragon with elvish sword");
    award_command("south");
    require(part_state(dragon, "Get the dragon to follow you") == 1 &&
                part_state(dragon, "Lead it into the Ice Room") == -1,
            "the dragon following was not crossed out alone");
    replay_route_commands(1, "tests/fixtures/zork2-button-route.tsv", 4372, "take ruby", 1);
    fixture = "Objective gaps";
    require(part_state(dragon, "Lead it into the Ice Room") == 1, "leading the dragon to the ice was not crossed out");
    require(objective_listed(ruby, &done) && !done, "the ruby was not an open objective once the glacier melted");
    award_command("take ruby");
    require(objective_listed(ruby, &done) && done, "taking the ruby did not check it off");

    // Zork II stands: counts the spheres set on their stands.
    const char *stands = "Use the Workroom's stands";
    replay_route_commands(1, "tests/fixtures/zork2-button-route.tsv", 4372, "put clear sphere on diamond stand", 1);
    fixture = "Objective gaps";
    require(detail_of(stands).counted == 0 && detail_of(stands).total == 3, "the stands did not start at 0 of 3");
    award_command("put clear sphere on diamond stand");
    require(detail_of(stands).counted == 1, "the first sphere did not count");
    award_command("put red sphere on ruby stand");
    require(detail_of(stands).counted == 2, "the second sphere did not count");
    require(objective_panel_shows(stands, "2/3"), "the panel did not show 2/3 beside the hint count");
    award_command("put blue sphere on sapphire stand");
    require(detail_of(stands).counted == 3, "the third sphere did not count after the stands vanished");

    // Zork III gear: counts what the player carries of the old man's things.
    const char *gear = "Dress for the job you want";
    replay_route_commands(2, "tests/fixtures/zork3-button-route.tsv", 15, "take cloak", 1);
    fixture = "Objective gaps";
    ObjectiveDetail things = detail_of(gear);
    require(things.total == 7 && things.counted == 6, "the old man's things did not count 6 of 7 before the cloak");
    award_command("take cloak");
    require(detail_of(gear).counted == 7, "the cloak did not bring the count to 7 of 7");
    replay_route_commands(2, "tests/fixtures/zork3-button-route.tsv", 15, "push pine panel", 1);
    fixture = "Objective gaps";
    award_command("push pine panel");
    award_command("drop cloak");
    award_command("out");
    require(objective_listed(gear, &done) && !done && detail_of(gear).counted == 6,
            "arriving without the cloak did not leave the old man's things open at 6 of 7");
    require(objective_panel_shows(gear, "6/7"), "the panel did not show 6/7 beside the hint count");
    replay_route_commands(2, "tests/fixtures/zork3-button-route.tsv", 15, "push pine panel", 1);
    fixture = "Objective gaps";
    award_command("push pine panel");
    award_command("out");
    require(objective_listed(gear, &done) && done,
            "reaching the Dungeon Entrance with all seven did not check off the old man's things");
    puts("Objective gaps passed the mirrors, the Tiny Room door, the dragon, the ruby, the stands and the old man's things.");
}

// Whether the note's words are in the reply, with any run of spaces and line
// breaks counting as one space.
static bool reply_holds(const char *reply, const char *words) {
    static char flat_reply[4096], flat_words[1024];
    const char *sources[2] = {reply, words};
    char *targets[2] = {flat_reply, flat_words};
    size_t sizes[2] = {sizeof flat_reply, sizeof flat_words};
    for (unsigned t = 0; t < 2; t++) {
        size_t n = 0;
        bool space = true;
        for (const char *c = sources[t]; *c && n + 1 < sizes[t]; c++) {
            bool blank = *c == ' ' || *c == '\n' || *c == '\r' || *c == '\t';
            if (blank) {
                if (!space) targets[t][n++] = ' ';
                space = true;
            } else {
                targets[t][n++] = *c;
                space = false;
            }
        }
        while (n && targets[t][n - 1] == ' ') n--;
        targets[t][n] = 0;
    }
    return strstr(flat_reply, flat_words) != NULL;
}

static uint16_t notes_checked[CHAPTERS];

// After each turn: any note read this turn holds the story's words exactly.
static void check_notes_this_turn(const char *command) {
    (void)command;
    const StoryObjectives *goals = story_objectives(here.chapter);
    for (unsigned i = 0; i < goals->note_count; i++) {
        const ObjectiveNote *note = &goals->notes[i];
        if (!text_has(response, note->match)) continue;
        require(world.clues_read & (1u << i), "a clue the story showed was not kept as a note");
        if (!reply_holds(response, note->text)) {
            fprintf(stderr, "Note not in the story's words: %s\n%s\n", note->where, response);
            exit(EXIT_FAILURE);
        }
        notes_checked[here.chapter] |= (uint16_t)(1u << i);
    }
}

// The row on Objectives for this objective, or -1 when it is not listed.
static int objective_row_of(const char *title) {
    const ObjectiveList *list = story_objectives_list();
    unsigned id = objective_titled(title);
    for (unsigned i = 0; i < list->count; i++)
        if (list->items[i].id == id) return (int)i;
    return -1;
}

static unsigned notes_for(const char *title) {
    const ObjectiveNote *notes[OBJECTIVE_NOTE_MAX];
    return objective_notes(here.chapter, objective_titled(title), world.clues_read, world.trips_made, notes);
}

// Clue notes: every note is the story's own words, read on a route or by a
// probe; a note that shows its objective lists it; R opens the Notes page,
// which scrolls, opens the objective's hints and returns to Objectives; and
// the notes survive a save.
void check_objective_notes(void) {
    for (unsigned chapter = 0; chapter < CHAPTERS; chapter++) {
        const StoryObjectives *goals = story_objectives(chapter);
        require(goals->notes && goals->note_count && goals->note_count <= OBJECTIVE_NOTE_MAX,
                "a chapter has no notes or too many");
        for (unsigned i = 0; i < goals->note_count; i++) {
            const ObjectiveNote *note = &goals->notes[i];
            require(note->objective < goals->count && !goals->items[note->objective].passing,
                    "a note belongs to no lasting objective");
            require(label_width(note->where) <= 222, "a note's place is wider than the page");
        }
    }
    static const struct {
        unsigned game, seed;
        const char *route;
    } routes[] = {
        {0, 7, "tests/fixtures/zork1-button-route.tsv"},
        {1, 4372, "tests/fixtures/zork2-button-route.tsv"},
        {2, 15, "tests/fixtures/zork3-button-route.tsv"},
        {0, 7, "tests/fixtures/zork1-alternate-button-route.tsv"},
        {1, 4372, "tests/fixtures/zork2-alternate-button-route.tsv"},
        {2, 15, "tests/fixtures/zork3-alternate-button-route.tsv"},
    };
    route_command_check = check_notes_this_turn;
    for (unsigned r = 0; r < sizeof routes / sizeof routes[0]; r++) {
        replay_route_commands(routes[r].game, routes[r].route, routes[r].seed, "", 1);
        require(z_object_count() < ITEM_OBJECT_LIMIT, "a story's objects reach the side record's clue bytes");
    }
    // Clues no route reads.
    static const struct {
        unsigned game, seed;
        const char *route, *stop;
        unsigned occurrence;
        const char *commands[6];
    } probes[] = {
        {0, 7, "tests/fixtures/zork1-button-route.tsv", "enter magic boat", 1, {"read label"}},
        {0, 7, "tests/fixtures/zork1-button-route.tsv", "take ancient map", 1, {"take ancient map", "read map"}},
        {1, 4372, "tests/fixtures/zork2-button-route.tsv", "eat green cake", 1, {"read green cake", "read orange cake"}},
        {1, 4372, "tests/fixtures/zork2-button-route.tsv", "walk through north wall", 1, {"read paper"}},
        {1, 4372, "tests/fixtures/zork2-button-route.tsv", "eat blue cake", 1,
         {"e", "take flask", "read red cake through flask", "read orange cake through flask", "w",
          "read blue cake through flask"}},
        {2, 15, "tests/fixtures/zork3-button-route.tsv", "down", 6, {"read note"}},
        {1, 4372, "tests/fixtures/zork2-button-route.tsv", "open purple book", 1, {"read white book"}},
        {1, 4372, "tests/fixtures/zork2-button-route.tsv", "apply repellent to me", 1, {"read repellent"}},
        {2, 15, "tests/fixtures/zork3-button-route.tsv", "turn dial to 4", 1, {"read book"}},
        {2, 15, "tests/fixtures/zork3-button-route.tsv", "enter gold machine", 1, {"read plaque"}},
    };
    for (unsigned p = 0; p < sizeof probes / sizeof probes[0]; p++) {
        route_command_check = NULL;
        replay_route_commands(probes[p].game, probes[p].route, probes[p].seed, probes[p].stop, probes[p].occurrence);
        for (unsigned c = 0; c < 6 && probes[p].commands[c]; c++) {
            award_command(probes[p].commands[c]);
            check_notes_this_turn(probes[p].commands[c]);
        }
    }
    // The cyclops asks for a drink only once he has eaten the lunch.
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/cyclops-food-start.sav");
    award_command("give lunch to cyclops");
    check_notes_this_turn("give lunch to cyclops");
    route_command_check = NULL;
    fixture = "Objective notes";
    fixture_line = 0;
    for (unsigned chapter = 0; chapter < CHAPTERS; chapter++) {
        unsigned all = (1u << story_objectives(chapter)->note_count) - 1;
        if (notes_checked[chapter] != all) {
            fprintf(stderr, "Chapter %u notes never read: %x\n", chapter + 1, all & ~notes_checked[chapter]);
            exit(EXIT_FAILURE);
        }
    }

    // Zork I black book: kept as a note before the cyclops is met, but the
    // cyclops waits until he is plain.
    const char *cyclops = "It's all Greek to the cyclops";
    replay_route_commands(0, "tests/fixtures/zork1-button-route.tsv", 7, "read black book", 1);
    fixture = "Objective notes";
    require(objective_row_of(cyclops) < 0, "the cyclops was listed before the book was read");
    award_command("read black book");
    require(notes_for(cyclops) == 1 && objective_row_of(cyclops) < 0,
            "reading the book did not keep its note, or showed the cyclops too soon");
    replay_route_commands(0, "tests/fixtures/zork1-button-route.tsv", 7, "ulysses", 1);
    fixture = "Objective notes";
    int row = objective_row_of(cyclops);
    require(row >= 0 && notes_for(cyclops) == 1, "the cyclops had no note at the Cyclops Room");
    require(open_next_steps(), "Objectives was not available at the Cyclops Room");
    select_row((unsigned)row);
    render();
    require(footer_key_color(KEY_R, UI_GOLD), "Notes was dimmed for an objective with a note");
    tap_button('r');
    expect_screen(OBJECTIVE_NOTES);
    render();
    require(frame_has_label(8, 19, "The black book", UI_BACK), "the Notes page did not name where the note was read");
    require(footer_key_color(KEY_DOWN, UI_GOLD), "the commandment did not scroll");
    uint32_t before = golden_frame();
    tap_button('d');
    render();
    require(golden_frame() != before, "Down did not scroll the notes");
    tap_button('b');
    expect_screen(OBJECTIVES);
    require(nav.selected == (unsigned)row, "leaving the notes lost the chosen objective");
    tap_button('r');
    tap_button('a');
    expect_screen(HINTS);
    tap_button('b');
    expect_screen(OBJECTIVES);
    // An objective with no notes dims R and stays put.
    int quiet = -1;
    const ObjectiveList *list = story_objectives_list();
    for (unsigned i = 0; i < list->count && quiet < 0; i++) {
        const ObjectiveNote *notes[OBJECTIVE_NOTE_MAX];
        if (!objective_notes_read_for(&list->items[i], notes)) quiet = (int)i;
    }
    require(quiet >= 0, "every objective had a note");
    select_row((unsigned)quiet);
    render();
    require(!footer_key_color(KEY_R, UI_GOLD), "Notes was offered for an objective with none");
    tap_button('r');
    expect_screen(OBJECTIVES);
    tap_button('b');
    close_objectives();

    // Notes are saved with the run.
    uint16_t read = world.clues_read;
    require(read, "no notes were read by the Cyclops Room");
    require(write_progress(), "could not save the notes");
    world.clues_read = 0;
    restore_saved_game();
    finish_turn();
    require(world.clues_read == read, "restoring the save lost the notes");

    // Zork II riddle: reading it shows the objective, with its note.
    const char *riddle = "Riddle me this";
    replay_route_commands(1, "tests/fixtures/zork2-button-route.tsv", 4372, "se", 2);
    fixture = "Objective notes";
    require(objective_row_of(riddle) < 0 && !notes_for(riddle), "the riddle showed before the Riddle Room");
    award_command("se");
    require(objective_row_of(riddle) >= 0 && notes_for(riddle) == 1, "the riddle's words did not show its objective");

    // Zork II grue repellent: the label read before the Crypt is kept, but its
    // gloss about the Crypt waits with the objective until the Crypt is seen.
    const char *crypt = "Search the Crypt", *gloss = "A crypt is a tomb";
    replay_route_commands(1, "tests/fixtures/zork2-button-route.tsv", 4372, "take repellent", 1);
    fixture = "Objective notes";
    award_command("take repellent");
    award_command("read repellent");
    require(notes_for(crypt) == 1 && objective_row_of(crypt) < 0,
            "reading the label did not keep its note, or showed the Crypt before it was seen");
    replay_route_commands(1, "tests/fixtures/zork2-button-route.tsv", 4372, "apply repellent to me", 1);
    fixture = "Objective notes";
    award_command("read repellent");
    row = objective_row_of(crypt);
    require(row >= 0 && notes_for(crypt) == 1, "the Crypt had no note in the Crypt");
    require(open_next_steps(), "Objectives was not available in the Crypt");
    select_row((unsigned)row);
    tap_button('r');
    expect_screen(OBJECTIVE_NOTES);
    render();
    require(frame_has_label(8, 19, "The grue repellent label", UI_BACK), "the Crypt's note did not name the label");
    bool glossed = false;
    for (int y = 30; y < FOOT_Y && !glossed; y++) glossed = frame_has_label(8, y, gloss, UI_DIM);
    require(glossed, "the label's note did not explain where it points");
    tap_button('b');
    expect_screen(OBJECTIVES);
    tap_button('b');
    close_objectives();
    puts("Objective notes passed the story's words for all 22 clues, revealing, glosses, the Notes page, and save and "
         "restore.");
}

// The lines the objective's trip log shows now, or 0 when it shows none.
static unsigned trip_log_lines(const char *title, const char **text) {
    const ObjectiveNote *notes[OBJECTIVE_NOTE_MAX];
    unsigned count = objective_notes(here.chapter, objective_titled(title), world.clues_read, world.trips_made, notes);
    const TripLog *log = story_objectives(here.chapter)->trip_log;
    if (!count || notes[count - 1]->where != log->where) return 0;
    *text = notes[count - 1]->text;
    unsigned lines = 1;
    for (const char *c = *text; *c; c++) lines += *c == '\n';
    return lines;
}

// Walks through the curtain and requires where it led and that the log now
// holds this trip with the earlier ones, and no trip not yet made.
static void curtain_trip(const char *command, unsigned to, unsigned lines, const char *line) {
    award_command(command);
    require(here.room_object == to, "the curtain led somewhere unexpected");
    const char *text = "";
    require(trip_log_lines("Break the bank", &text) == lines, "the curtain log did not gain exactly this trip");
    require(strstr(text, line) != NULL, "the curtain log did not show this trip");
}

// Zork II's curtain of light: each trip through it is kept on the bank's Notes
// page by where the player came into the Safety Depository from and where the
// curtain led, only once made, and the log is saved with the run.
void check_curtain_trip_log(void) {
    for (unsigned chapter = 0; chapter < CHAPTERS; chapter++) {
        const TripLog *log = story_objectives(chapter)->trip_log;
        if (!log) continue;
        require(log->count <= TRIP_LOG_MAX && label_width(log->where) <= 222, "a trip log does not fit its note");
        for (unsigned i = 0; i < log->count; i++)
            require(label_width(log->trips[i].text) <= 200, "a logged trip wraps on the Notes page");
    }
    const char *bank = "Break the bank", *text = "";
    // In from the Chairman's Office; the Small Room and Vault send each other on.
    replay_route_commands(1, "tests/fixtures/zork2-button-route.tsv", 4372, "walk through north wall", 1);
    fixture = "Curtain trip log";
    require(here.room_object == ZORK2_DEPOSITORY && !trip_log_lines(bank, &text),
            "the curtain log showed before any trip");
    curtain_trip("walk through north wall", ZORK2_BANK_SMALL_ROOM, 1, "From Chairman's Office: Small Room");
    award_command("walk through south wall");
    curtain_trip("walk through north wall", ZORK2_VAULT, 2, "From Small Room: Vault");
    award_command("walk through north wall");
    curtain_trip("walk through north wall", ZORK2_BANK_SMALL_ROOM, 3, "From Vault: Small Room");
    require(trip_log_lines(bank, &text) == 3 && !strstr(text, "Teller") && !strstr(text, "Viewing Room:"),
            "the curtain log listed a trip not yet made");

    // The log is saved with the run.
    uint16_t trips = world.trips_made;
    require(write_progress(), "could not save the curtain log");
    world.trips_made = 0;
    restore_saved_game();
    finish_turn();
    require(world.trips_made == trips, "restoring the save lost the curtain log");

    // In from either teller, and back in through either viewing room's wall.
    replay_route_commands(1, "tests/fixtures/zork2-button-route.tsv", 4372, "walk through north wall", 1);
    fixture = "Curtain trip log";
    award_command("drop portrait");
    award_command("east");
    award_command("east");
    require(!world.trips_made, "walking out to a teller logged a curtain trip");
    curtain_trip("walk through north wall", ZORK2_EAST_VIEWING_ROOM, 1, "From East Teller's Room: East Viewing Room");
    award_command("walk through west wall");
    curtain_trip("walk through north wall", ZORK2_WEST_VIEWING_ROOM, 2, "From East Viewing Room: West Viewing Room");
    award_command("walk through east wall");
    curtain_trip("walk through north wall", ZORK2_EAST_VIEWING_ROOM, 3, "From West Viewing Room: East Viewing Room");
    award_command("south");
    award_command("nw");
    award_command("west");
    curtain_trip("walk through north wall", ZORK2_WEST_VIEWING_ROOM, 4, "From West Teller's Room: West Viewing Room");
    // Trips list in the log's own order, whatever order they were made in.
    trip_log_lines(bank, &text);
    require(strstr(text, "From East Teller's Room") < strstr(text, "From West Teller's Room") &&
            strstr(text, "From West Teller's Room") < strstr(text, "From East Viewing Room"),
            "the curtain log did not keep its order");

    // The Notes page shows the log under its own heading.
    int row = objective_row_of(bank);
    require(row >= 0, "the bank was not on Objectives");
    require(open_next_steps(), "Objectives was not available in the bank");
    select_row((unsigned)row);
    render();
    require(footer_key_color(KEY_R, UI_GOLD), "Notes was dimmed with curtain trips logged");
    tap_button('r');
    expect_screen(OBJECTIVE_NOTES);
    render();
    require(frame_has_label(8, 19, "Curtain of light, where it led you", UI_BACK),
            "the Notes page did not head the curtain log");
    tap_button('b');
    expect_screen(OBJECTIVES);
    tap_button('b');
    close_objectives();
    puts("Curtain trip log passed all seven trips, only once made, in order, on the Notes page, and save and restore.");
}
