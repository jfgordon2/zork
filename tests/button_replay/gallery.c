// The QA gallery: screenshots and Examine reports for every room.

#include "button_replay.h"
#include "story/attributes.h"
#include "story/zork3/ids.h"

static unsigned browse_targets(Screen target_screen) {
    expect_screen(target_screen);
    browse_rows();
    unsigned count = list_count();
    for (unsigned i = 0; i < count; i++) {
        unsigned target = target_screen == BAG ? carried.id[i] : here.nearby.id[i];
        select_row(i);
        tap_button('a');
        expect_screen(VERBS);
        require(action_object == target, "action menu opened for the wrong target");
        browse_rows();
        for (unsigned row = 0; row < action_count; row++) {
            ActionKind kind = action_list[row].kind;
            Screen picker;
            switch (kind) {
                case PICK_TARGET: case PICK_SELF: case PICK_ITEM: picker = SECOND_OBJECT; break;
                case PICK_DIRECTION: picker = HEADING; break;
                case PICK_DIGIT: case PICK_YEAR: picker = DIAL; break;
                case SHOW_CATEGORIES: picker = CATEGORIES; break;
                case SHOW_ORDERS: picker = ORDERS_MENU; break;
                default: continue;
            }
            select_row(row);
            tap_button('a');
            expect_screen(picker);
            if (picker == DIAL) {
                tap_button('u');
                tap_button('d');
            } else browse_rows();
            if (picker == CATEGORIES) {
                unsigned groups_count = list_count();
                for (unsigned group = 0; group < groups_count; group++) {
                    select_row(group);
                    tap_button('a');
                    expect_screen(GROUP);
                    browse_rows();
                    tap_button('b');
                    expect_screen(CATEGORIES);
                    require(nav.selected == group, "Back did not restore the selected category");
                }
            }
            tap_button('b');
            expect_screen(VERBS);
            require(nav.selected == row, "Back did not return to the selected action");
        }
        tap_button('b');
        expect_screen(target_screen);
        require(nav.selected == i, "Back did not restore the selected target");
    }
    tap_button('b');
    return count;
}

static void browse_room(unsigned *paths, unsigned *targets) {
    expect_screen(EXPLORE);
    unsigned room = z_global(0), score = z_global(1), turn = z_global(2);
    uint32_t random = z_resume().random;
    unsigned original_page = page;
    if (page_count > 1 && !page) {
        tap_button('>');
        require(page == 1, "Right did not advance the story page");
        tap_button('<');
        require(page == original_page, "Left did not restore the story page");
    }
    unsigned original_focus = focus;
    uint8_t order[TARGET_LIMIT];
    const PuzzleMap *map = !here.dark && here.chapter == 2 && here.room_object == ZORK3_ROYAL_PUZZLE_ROOM
        ? &world.puzzle_map : NULL;
    const Color *art = !map && (!here.dark || (here.chapter == 1 && here.room_object == 125))
        ? story_scene(here.chapter, here.room_name) : NULL;
    if (here.nearby.count) room_focus_order(here.chapter, here.room_object, art, map, &here.nearby, order);
    bool seen[TARGET_LIMIT] = {false};
    unsigned previous = 0, previous_layer = 0;
    tap_button('b');
    require(focus == here.nearby.count, "B did not restore the Room focus");
    if (here.nearby.count) {
        for (unsigned i = 0; i < here.nearby.count; i++) {
            tap_button('r');
            require(focus == order[i] && !seen[focus], "R skipped or revisited a room target");
            seen[focus] = true;
            rendered_box_object = 0;
            rendered_box_width = rendered_box_height = 0;
            render();
            // What the player rides in comes first, ahead of every layer.
            unsigned vehicle = z_parent(chapters[here.chapter].player);
            if (vehicle != here.room_object && here.nearby.id[focus] == vehicle) {
                require(i == 0, "R did not focus the vehicle first");
                continue;
            }
            // Characters, then props, then broad scenery, then targets with no box.
            bool character = here.nearby.id[focus] <= z_object_count() &&
                             z_attr(here.nearby.id[focus], ATTR_ACTOR);
            unsigned layer = character ? 0 : rendered_box_object == here.nearby.id[focus]
                ? room_focus_is_background(here.chapter, here.nearby.id[focus], rendered_box_width,
                                           rendered_box_height) ? 2 : 1
                : 3;
            unsigned position = rendered_box_object == here.nearby.id[focus] ? rendered_box_position : UINT16_MAX;
            require(layer > previous_layer || (layer == previous_layer && position >= previous),
                    "R moved focus backward within its scene layer");
            previous_layer = layer;
            previous = position;
        }
        tap_button('r');
        require(focus == here.nearby.count, "R did not wrap to Room Actions");
        tap_button('r');
        require(focus == order[0], "R did not continue from Room Actions to the first target");
    }
    tap_button('b');
    require(focus == here.nearby.count, "B did not restore the Room focus");
    if (here.nearby.count) {
        for (unsigned i = here.nearby.count; i; i--) {
            tap_button('l');
            require(focus == order[i - 1], "L did not reverse the rightward focus order");
        }
        tap_button('l');
        require(focus == here.nearby.count, "L did not wrap to Room Actions");
        tap_button('l');
        require(focus == order[here.nearby.count - 1], "L did not continue from Room Actions to the last target");
    }
    tap_button('b');
    require(focus == here.nearby.count, "B did not restore the Room focus");
    if (original_focus < here.nearby.count) {
        unsigned row = 0;
        while (row < here.nearby.count && order[row] != original_focus) row++;
        require(row < here.nearby.count, "original focus was absent from the ordered target list");
        for (unsigned i = 0; i <= row; i++) tap_button('r');
    }
    require(focus == original_focus, "browsing did not restore the original focus");
    tap_button('u');
    expect_screen(PATHS);
    *paths = path_count;
    browse_rows();
    tap_button('b');
    expect_screen(EXPLORE);

    open_room_actions();
    browse_rows();
    room_option("Speak...");
    expect_screen(SPEAK);
    browse_rows();
    select_row(0);
    tap_button('a');
    expect_screen(SPEECH);
    tap_button('>');
    tap_button('s');
    require(keyboard.browsing && keyboard.speaking, "Say did not open the keyboard's word list");
    tap_button('a');
    require(keyboard.length && !keyboard.browsing, "Say did not append a word");
    for (unsigned i = 0; keyboard.length && i < COMMAND_SIZE; i++) tap_button('b');
    expect_screen(SPEECH);
    tap_button('b');
    expect_screen(SPEAK);
    tap_button('b');
    expect_screen(ROOM_ACTIONS);
    room_option("Enter command...");
    expect_screen(COMMAND);
    require(!keyboard.length && keyboard.word_count, "expected empty draft with word choices");
    tap_button('b');
    expect_screen(ROOM_ACTIONS);
    require(room_options[room_option_at(nav.selected)].destination == COMMAND, "Back did not restore the command words row");
    room_option("Nearby objects");
    *targets = browse_targets(NEARBY);
    expect_screen(ROOM_ACTIONS);
    tap_button('b');
    expect_screen(EXPLORE);
    tap_button('s');
    *targets += browse_targets(BAG);
    expect_screen(EXPLORE);
    tap_button('t');
    expect_screen(PAUSE);
    require(nav.selected == 0, "Pause did not start on Resume");
    tap_button('d');
    require(nav.selected == 2, "Down did not reach Save");
    tap_button('>');
    require(nav.selected == PAUSE_DIFFICULTY_ROW, "Right did not reach Adjust difficulty");
    tap_button('d');
    require(nav.selected == 8, "Down did not reach Return to trilogy");
    tap_button('u');
    tap_button('u');
    require(nav.selected == PAUSE_AWARDS_ROW, "Up did not reach Achievements");
    tap_button('d');
    tap_button('d');
    tap_button('<');
    require(nav.selected == (pause_has_save ? 3u : 8u), "Left from Return to trilogy skipped badly");
    tap_button('r');
    require(nav.selected == 4, "R did not open the Story tab");
    tap_button('l');
    require(nav.selected == 0, "L did not return to the Game tab");
    select_row(1);
    tap_button('a');
    expect_screen(STORY_LOG);
    tap_button('r');
    tap_button('l');
    tap_button('b');
    expect_screen(PAUSE);
    select_row(4);
    tap_button('a');
    expect_screen(MAP);
    map_room = 0;
    world_ready = false;
    tap_button('s');
    require(map_room == here.room_object, "Select did not refocus on the player's room");
    tap_button('b');
    expect_screen(PAUSE);
    select_row(5);
    tap_button('a');
    expect_screen(TEXT_REVIEW);
    render();
    require(frame_has_label(8, TEXT_Y + 3, "Last response", UI_GOLD),
            "response review did not use the in-story response strip");
    require(footer_has("Back", UI_PAPER), "response review did not show Back");
    tap_button('>');
    tap_button('b');
    expect_screen(PAUSE);
    select_row(7);
    tap_button('a');
    expect_screen(CONTROLS);
    require(controls_tab == 0, "Controls did not start on Explore");
    tap_button('r');
    require(controls_tab == 1, "R did not open Paths controls");
    tap_button('r');
    require(controls_tab == 2, "R did not open Commands controls");
    tap_button('l');
    require(controls_tab == 1, "L did not return to Paths controls");
    tap_button('b');
    expect_screen(PAUSE);
    select_row(PAUSE_HINTS_ROW);
    tap_button('a');
    expect_screen(HINT_HOME);
    require(nav.selected == first_enabled(HINT_HOME_COUNT, hint_home_enabled),
            "Hints did not open on the first available option");
    for (unsigned row = 0; row < HINT_HOME_COUNT; row++)
        if (!hint_home_enabled(row)) require_row_skipped(row, HINT_HOME_COUNT);
    render();
    if (hint_home_enabled(ROOM_HINTS)) {
    select_row(ROOM_HINTS);
    tap_button('a');
    expect_screen(HINT_BROWSER);
    if (current_room_hint()) {
        tap_button('a');
        expect_screen(HINTS);
        require(!hint_topic && !hint_step, "opening local hints revealed a spoiler");
        render();
        require(frame_has_label(9, 19, "Hints for this room", UI_GOLD),
                "room hint card did not show its title");
        for (unsigned i = 1; i <= HINT_STEPS; i++) {
            tap_button('a');
            require(hint_step == i, "A did not reveal exactly one hint");
            render();
        }
        tap_button('a');
        require(hint_step == HINT_STEPS, "hint cursor advanced beyond the last hint");
        tap_button('l');
        require(hint_step == HINT_STEPS - 1, "L did not return to the previous hint");
        tap_button('b');
        expect_screen(HINT_BROWSER);
    }
    for (unsigned row = room_hint_rows(); row < local_hint_rows(); row++) {
        select_row(row);
        const ContextHint *context = hint_browser_context(row);
        require(context && context->room == room && context->chapter == here.chapter,
                "the hint browser suggested a different room");
        // The room's list names the question by its short label...
        render();
        int list_y = 33 + (int)(row % HINT_BROWSER_ROWS) * 28 + 3;
        require(frame_has_label(14, list_y, context->label, UI_FOCUS_TEXT),
                "the room's hint list did not use the short label");
        tap_button('a');
        expect_screen(HINTS);
        require(hint_topic == &hint_guide(here.chapter)[context->entry] && !hint_step && !hint_offset,
                "opening a contextual topic revealed or selected the wrong clue");
        // ...and the opened page heads its clues with the guide's full question.
        require(frame_shows_hint_question(hint_topic->title),
                "an opened room hint did not show the guide's full question");
        tap_button('a');
        require(hint_step == 1 && hint_text() == hint_topic->clues[0],
                "the contextual topic did not reveal its first clue");
        render();
        tap_button('b');
        expect_screen(HINT_BROWSER);
        require(nav.selected == row, "Back did not return to the contextual topic");
    }
    tap_button('b');
    expect_screen(HINT_HOME);
    require(nav.selected == ROOM_HINTS, "Back did not return to room hints");
    }
    tap_button('b');
    expect_screen(PAUSE);
    open_pause_row(PAUSE_OBJECTIVES_ROW);
    expect_screen(OBJECTIVES);
    render();
    tap_button('b');
    expect_screen(PAUSE);
    require(nav.selected == PAUSE_OBJECTIVES_ROW, "Back did not return to Objectives");
    tap_button('t');
    expect_screen(EXPLORE);
    require(!status.busy && z_global(0) == room && z_global(1) == score && z_global(2) == turn &&
            z_resume().random == random && page == original_page,
            "browsing changed room, score, turns, random state, or story page");
}

static bool examine_target(unsigned target, const char *screenshot, FILE *report) {
    open_target(target);
    char name[Z_NAME_MAX];
    story_noun(target, name);
    for (unsigned row = 0; row < action_count; row++) {
        Action action = action_list[row];
        if (action.kind != DO_OBJECT || strcmp(action.verb, "examine")) continue;
        select_row(row);
        tap_button('a');
        require(status.busy && !strncmp(pending_command, "examine ", 8), "Examine submitted the wrong command");
        char command[COMMAND_SIZE];
        strcpy(command, pending_command);
        finish_turn();
        fprintf(report, "%s\t%u\t%s\t%s\t%u\t%s\n", screenshot, target, name,
                command, here.room_object, response_size ? "text" : "empty");
        return true;
    }
    fprintf(report, "%s\t%u\t%s\t\t\tunavailable\n", screenshot, target, name);
    return false;
}

static unsigned exploration_row(unsigned target, const char *name) {
    // Prefer an object's specific interaction before the generic Take action.
    static const struct { const char *verb; bool control_only; } choices[] = {
        {"read plaque", false}, {"read", false}, {"turn on", false}, {"turn off", false},
        {"open", false}, {"close", false}, {"press", true}, {"push", true}, {"pull", true},
        {"take", false}, {"look in", false}, {"look under", false}
    };
    bool control = text_has(name, "button") || text_has(name, "lever") ||
                   text_has(name, "switch") || text_has(name, "panel");
    for (unsigned i = 0; i < sizeof(choices) / sizeof(choices[0]); i++) {
        const char *verb = choices[i].verb;
        if (choices[i].control_only && !control) continue;
        if (!strcmp(verb, "take") && !z_attr(target, ATTR_PORTABLE)) continue;
        for (unsigned row = 0; row < action_count; row++) {
            Action action = action_list[row];
            if ((action.kind == DO_OBJECT || action.kind == DO_LITERAL) && action.verb &&
                !strcmp(action.verb, verb)) return row;
        }
    }
    return action_count;
}

static void write_response(FILE *report) {
    bool separator = false, written = false;
    for (const char *p = response; *p; p++) {
        if (*p == '\n' || *p == '\r' || *p == '\t' || *p == ' ') {
            separator = written;
        } else {
            if (separator) fputc(' ', report);
            fputc(*p, report);
            separator = false;
            written = true;
        }
    }
    fputc('\n', report);
}

static bool explore_target(unsigned target, const char *screenshot, FILE *report) {
    open_target(target);
    char name[Z_NAME_MAX];
    story_noun(target, name);
    unsigned row = exploration_row(target, name);
    if (row == action_count) return false;

    Action action = action_list[row];
    char command[COMMAND_SIZE];
    require(action_command(action, target, NULL, command), "could not form exploratory command");
    unsigned room_before = here.room_object, score_before = z_global(1), parent_before = z_parent(target);
    bool open_before = z_attr(target, ATTR_OPEN), lit_before = z_attr(target, ATTR_LIT);
    bool dark_before = here.dark;
    select_row(row);
    tap_button('a');
    require(status.busy && !strcmp(pending_command, command), "exploratory menu sent the wrong command");
    finish_turn();
    if (action.kind == DO_LITERAL && !strcmp(command, "read plaque"))
        require(text_has(response, "The plaque explains") || text_has(response, "DIMWIT"),
                "Jewel Room plaque text did not appear");

    fprintf(report, "%s\t%u\t%s\t%s\t%u\t%u\t%u\t%u\t%u\t%u\t%d\t%d\t%d\t%d\t%d\t%d\t",
            screenshot, target, name, command, room_before, here.room_object, score_before, z_global(1),
            parent_before, z_parent(target), open_before, z_attr(target, ATTR_OPEN),
            lit_before, z_attr(target, ATTR_LIT), dark_before, here.dark);
    write_response(report);
    return true;
}

static void browse_zork3_ending(void) {
    run_route(2, "tests/fixtures/zork3-button-route.tsv", 15, ZORK3_TREASURY, 7, NULL, stderr);
    fixture = "Zork III ending";
    fixture_line = 0;
    expect_screen(FINISHED);
    require(page_count > 1 && page == 0, "ending did not start at the first story page");
    char counter[16];
    counter_text(counter, 1, page_count);
    render();
    require(frame_has_label(219 - label_width(counter), TEXT_Y + 3, counter, UI_PAPER),
            "first ending page did not show the room-style page counter");
    tap_button('>');
    require(page == 1, "Right did not advance the ending text");
    tap_button('<');
    require(page == 0, "Left did not return to the first ending page");
    tap_button('r');
    require(page == 1, "R did not advance the ending text");
    tap_button('l');
    require(page == 0, "L did not return to the first ending page");
    for (unsigned i = 0; i < page_count && nav.screen == FINISHED; i++) tap_button('a');
    expect_screen(FINISHED_MENU);
    // Restore comes first, as on a dead end, and is skipped when there is no save.
    bool saved = save_exists(qa_sram, 2);
    require(nav.selected == (saved ? FINISHED_RESTORE : FINISHED_RESTART),
            "ending menu did not open on Restore, or on Restart without a save");
    if (saved) {
        tap_button('d');
        require(nav.selected == FINISHED_RESTART, "ending menu did not reach Restart");
    }
    tap_button('d');
    require(nav.selected == FINISHED_RETURN, "ending menu did not reach Return to trilogy");
    tap_button('d');
    require(nav.selected == (saved ? FINISHED_RESTORE : FINISHED_RESTART),
            "ending menu did not wrap past a missing save");
    tap_button('u');
    require(nav.selected == FINISHED_RETURN, "ending menu did not wrap back to Return to trilogy");
    tap_button('b');
    expect_screen(FINISHED);
    require(page == page_count - 1, "Back did not restore the last ending page");
    counter_text(counter, page_count, page_count);
    render();
    require(frame_has_label(219 - label_width(counter), TEXT_Y + 3, counter, UI_PAPER),
            "last ending page did not show the room-style page counter");
    tap_button('a');
    expect_screen(FINISHED_MENU);
    tap_button('u');
    require(nav.selected == FINISHED_RETURN, "ending menu did not wrap to Return to trilogy");
    tap_button('a');
    expect_screen(LAUNCHER);
    tap_button('d');
    require(here.chapter == 0, "launcher did not wrap to Zork I");
    tap_button('u');
    require(here.chapter == 2, "launcher did not return to Zork III");
    tap_button('a');
    expect_screen(SLOT);
    browse_rows();
    tap_button('b');
    expect_screen(LAUNCHER);
}

// Some saves are staged where the walk in loses the run, such as one whose
// repellent wears off before the strange key is fetched.
static void enter_state(unsigned game, const char *save, unsigned start_room, unsigned room, const char *step) {
    enter_gallery_room(game, save, start_room, room, step);
    if (nav.screen == DEAD_END) continue_past_dead_end();
}

void run_gallery(const char *plan, const char *examine_path, const char *action_path) {
    browse_zork3_ending();
    fixture = plan;
    fixture_line = 0;
    FILE *file = fopen(plan, "r");
    require(file != NULL, "could not open gallery button plan");
    FILE *examine_report = fopen(examine_path, "w");
    require(examine_report != NULL, "could not open item Examine report");
    fputs("screen\ttarget_id\ttarget\tcommand\tresult_room\tresponse\n", examine_report);
    FILE *action_report = fopen(action_path, "w");
    require(action_report != NULL, "could not open exploratory action report");
    fputs("screen\ttarget_id\ttarget\tcommand\troom_before\troom_after\tscore_before\tscore_after\t"
          "parent_before\tparent_after\topen_before\topen_after\tlit_before\tlit_after\t"
          "dark_before\tdark_after\tresponse\n", action_report);
    unsigned cases = 0, ending_screens = 0, total_examined = 0, total_items = 0;
    unsigned total_explored = 0;
    unsigned chapter_cases[CHAPTERS] = {0}, chapter_explored[CHAPTERS] = {0};
    char line[1024];
    puts("screen\tstatus\tpaths\ttarget_menus\tlook_room\tlook_response\titems\texamined\tobject_actions");
    fflush(stdout);
    while (fgets(line, sizeof(line), file)) {
        unsigned game, start_room, room;
        char view[16], save[256], screenshot[256];
        int end = 0;
        fixture = plan;
        fixture_line++;
        require(sscanf(line, "%u\t%u\t%u\t%15s\t%255s\t%255s%n",
                       &game, &start_room, &room, view, save, screenshot, &end) == 6,
                "invalid gallery button plan row");
        require(game < CHAPTERS, "invalid gallery plan chapter");
        fixture = screenshot;
        const char *step = line + end;
        if (!strcmp(screenshot, "zork-iii/states/ending-story.png") ||
            !strcmp(screenshot, "zork-iii/states/ending-options.png")) {
            printf("%s\tpassed\t\t\t\t\t\t\t\n", screenshot);
            ending_screens++;
            continue;
        }
        enter_state(game, save, start_room, room, step);
        if (!strcmp(screenshot, "zork-iii/states/puzzle-restored.png")) check_puzzle_restore();
        unsigned paths, targets;
        browse_room(&paths, &targets);
        look_around();
        unsigned look_room = here.room_object;
        bool look_response = response_size != 0;
        unsigned examined = 0, explored = 0;
        enter_state(game, save, start_room, room, step);
        Targets room_items = here.nearby;
        for (unsigned i = 0; i < room_items.count; i++) {
            if (i) enter_state(game, save, start_room, room, step);
            examined += examine_target(room_items.id[i], screenshot, examine_report);
            enter_state(game, save, start_room, room, step);
            explored += explore_target(room_items.id[i], screenshot, action_report);
        }
        total_examined += examined;
        total_items += room_items.count;
        total_explored += explored;
        chapter_explored[game] += explored;
        chapter_cases[game]++;
        printf("%s\t%s\t%u\t%u\t%u\t%s\t%u\t%u\t%u\n",
               screenshot, examined == room_items.count ? "passed" : "missing-examine",
               paths, targets, look_room, look_response ? "text" : "empty",
               room_items.count, examined, explored);
        fflush(stdout);
        cases++;
    }
    require(!ferror(file) && cases && ending_screens == 2, "incomplete gallery button plan");
    fclose(file);
    require(!ferror(examine_report), "could not write item Examine report");
    require(fclose(examine_report) == 0, "could not close item Examine report");
    require(!ferror(action_report), "could not write exploratory action report");
    require(fclose(action_report) == 0, "could not close exploratory action report");
    fprintf(stderr, "Examined %u/%u Nearby targets.\n", total_examined, total_items);
    fprintf(stderr, "Submitted %u additional object-specific actions.\n", total_explored);
    fprintf(stderr, "Explored %u gallery states with button controls, including %u ending screens.\n",
            cases + ending_screens, ending_screens);
    fixture = examine_path;
    fixture_line = 0;
    for (unsigned game = 0; game < CHAPTERS; game++) {
        fprintf(stderr, "Zork %u: %u exploratory actions across %u playable gallery states.\n",
                game + 1, chapter_explored[game], chapter_cases[game]);
        require(chapter_cases[game] && chapter_explored[game] >= chapter_cases[game],
                "chapter averages fewer than one exploratory action per playable gallery state");
    }
    require(total_examined == total_items, "one or more Nearby targets have no selectable Examine action");
}
