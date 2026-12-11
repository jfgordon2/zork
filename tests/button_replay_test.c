// Exercise the cartridge's input handlers without starting its hardware loop.
// trilogy.c is built on its own (as build/trilogy-qa.o); trilogy_internal.h
// shares its state and steps with this test.
#include "achievements.h"
#include "audio.h"
#include "difficulty.h"
#include "hints.h"
#include "interaction.h"
#include "iwram.h"
#include "room_visuals.h"
#include "save.h"
#include "story/zork1/rules.h"
#include "story_pages.h"
#include "transcript.h"
#include "transcript_codec.h"
#include "travel_rules.h"
#include "trilogy_internal.h"
#include "ui/map_view.h"
#include "ui/pause_menu.h"
#include "ui/paths.h"
#include "ui/pickers.h"
#include "ui/room_view.h"
#include "ui/route_warnings.h"
#include "ui/settings.h"
#include "ui/theme.h"
#include "ui/ui_state.h"
#include "ui/widgets.h"
#include "visual_state.h"
#include "world_map.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static unsigned route_seed;
static const char *fixture;
static unsigned fixture_line;
static bool award_coverage[AWARD_COUNT];

extern Color visual_qa_pixel(int x, int y);

static bool footer_has_color(int x, int width, Color color) {
    for (int row = 148; row < 159; row++)
        for (int col = x; col < x + width; col++)
            if (visual_qa_pixel(col, row) == color) return true;
    return false;
}

static _Noreturn void fail(const char *message);

// Checks the color drawn in one button's badge in the most recent footer.
static bool footer_key_color(uint16_t key, Color color) {
    static const uint16_t arrows[] = {KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT};
    for (unsigned i = 0; i < footer_drawn_count; i++) {
        uint16_t keys = footer_drawn[i].keys;
        if (!(keys & key)) continue;
        int x = footer_drawn[i].x;
        if (ARROW_KEYS(keys) == DPAD_KEYS) return footer_has_color(x, BADGE_SIZE, color);
        for (unsigned a = 0; a < 4; a++) {
            if (!(keys & arrows[a])) continue;
            if (arrows[a] == key) return footer_has_color(x, BADGE_SIZE, color);
            x += BADGE_SIZE + 2;
        }
        return footer_has_color(x, label_width(button_text(keys & ~DPAD_KEYS)) + 6, color);
    }
    fail("the footer does not show that button");
}

static _Noreturn void fail(const char *message) {
    fprintf(stderr, "%s:%u: %s\n", fixture, fixture_line, message);
    exit(EXIT_FAILURE);
}

static void require(bool condition, const char *message) {
    if (!condition) fail(message);
}

static bool frame_has_label(int x, int y, const char *text, Color color) {
    Color actual[7][SCREEN_W];
    int width = label_width(text);
    for (int row = 0; row < 7; row++)
        for (int col = 0; col < width; col++)
            actual[row][col] = visual_qa_pixel(x + col, y + row);
    fill(x, y, width, 7, UI_PANEL);
    label(x, y, text, color);
    bool matches = true;
    for (int row = 0; row < 7; row++) {
        for (int col = 0; col < width; col++) {
            if (visual_qa_pixel(x + col, y + row) == color && actual[row][col] != color)
                matches = false;
            pixel(x + col, y + row, actual[row][col]);
        }
    }
    return matches;
}

// Finds a footer label wherever the shared footer layout placed it.
static bool footer_has(const char *text, Color color) {
    for (int x = 0; x + label_width(text) <= SCREEN_W; x++)
        if (frame_has_label(x, 150, text, color)) return true;
    return false;
}

void visual_qa_abort(void) {
    fail("cartridge reported a fatal story error");
}

void visual_qa_marker(int x, int y, int width, int height) {
    (void)x; (void)y; (void)width; (void)height;
}

static unsigned rendered_box_object, rendered_box_position;
static unsigned rendered_box_width, rendered_box_height;

void visual_qa_focused_box(unsigned object, int x, int y, int width, int height) {
    rendered_box_object = object;
    rendered_box_position = (x + width / 2) * 128 + y + height / 2;
    rendered_box_width = width;
    rendered_box_height = height;
}

void visual_qa_focused_visual(unsigned object, int kind, int x, int y, int width, int height) {
    (void)object; (void)kind;
    visual_qa_marker(x, y, width, height);
}

static uint32_t fixed_entropy(void) {
    return route_seed;
}

static uint16_t decode_button(char code) {
    static const char codes[] = "abud<>lrst";
    static const uint16_t buttons[] = {
        KEY_A, KEY_B, KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT,
        KEY_L, KEY_R, KEY_SELECT, KEY_START
    };
    const char *button = strchr(codes, code);
    require(button != NULL, "unknown button code");
    return buttons[button - codes];
}

// Golden trace: checksums of what the player sees and what a save would hold,
// taken after every button and every turn of the six controller routes. The
// routes check room, score, and command; the trace also pins pixels, story text,
// the transcript, the music track, and the save image, so a refactor that
// changes any of them fails `make test-golden`. Only `--golden-trace` turns it on.
static FILE *golden;
enum { FNV_OFFSET = 2166136261u };
static uint32_t golden_taps = FNV_OFFSET; // Frames drawn after each button since the last row.

static uint32_t fnv1a(uint32_t hash, const void *data, size_t size) {
    const uint8_t *bytes = data;
    for (size_t i = 0; i < size; i++) hash = (hash ^ bytes[i]) * 16777619u;
    return hash;
}

// Draws the current screen the way the cartridge's frame loop would, then hashes it.
static uint32_t golden_frame(void) {
    render();
    uint32_t hash = FNV_OFFSET;
    for (int y = 0; y < SCREEN_H; y++) {
        for (int x = 0; x < SCREEN_W; x++) {
            Color color = visual_qa_pixel(x, y);
            hash = fnv1a(hash, &color, sizeof color);
        }
    }
    return hash;
}

// The bytes Start -> Save game would write now, into an otherwise empty SRAM.
static uint32_t golden_save(void) {
    static uint8_t image[SRAM_SIZE];
    memset(image, 0, sizeof image);
    if (!save_write_run(image, here.chapter, world.visited, &graph, &world.puzzle_map,
                        (const uint8_t *)transcript, transcript_used, transcript_trimmed,
                        award_attempt, route_destination, world.last_seen_item_room, room_attention))
        return 0;
    return fnv1a(FNV_OFFSET, image, sizeof image);
}

static void golden_tap(void) {
    if (!golden) return;
    uint32_t frame = golden_frame();
    golden_taps = fnv1a(golden_taps, &frame, sizeof frame);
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

static void finish_turn(void) {
    uint8_t before[ACHIEVEMENT_LEDGER_BYTES];
    memcpy(before, award_ledger, sizeof before);
    for (unsigned frames = 0; status.busy && frames < 1000; frames++) complete_turn();
    require(!status.busy, "story turn did not finish");
    if (memcmp(before, award_ledger, sizeof before)) {
        uint8_t saved[ACHIEVEMENT_LEDGER_BYTES];
        save_read_achievements(qa_sram, saved);
        require(!memcmp(award_ledger, saved, sizeof saved), "new award did not persist");
        for (unsigned id = 0; id < AWARD_COUNT; id++) {
            if (award_earned(id) && !(before[id / 8] & (1u << (id % 8)))) {
                require(id / AWARDS_PER_CHAPTER == here.chapter, "award credited to another chapter");
                award_coverage[id] = true;
                if (id == Z1_THE_FULL_COLLECTION)
                    require(award_case_treasures() == 19, "The Full Collection fired without all 19 treasures");
            }
        }
    }
}

static void tap_button(char code) {
    require(!status.busy, "a command was submitted before the last button");
    update(decode_button(code));
    require(nav.screen != COMMAND, "route opened the keyboard");
    // Allow the action list to settle before choosing its next row.
    for (unsigned frames = 0; menu_filter_running && story_menu_filter_active() && frames < 2048; frames++) {
        step_primary_menu_filter();
        require(!z_probe_menu_is_live(), "filter batch left live probe state");
        require(z_probe_menu_state_is_base(), "filter batch left speculative story state");
    }
    require(!menu_filter_running || !story_menu_filter_active(), "action menu did not settle");
    golden_tap();
}

static void start_story(unsigned game, unsigned seed) {
    route_seed = seed;
    static uint8_t story[96 * 1024];
    static const ZPlatform platform = {story_text, fatal_error, fixed_entropy, NULL, NULL,
                                       story_restarted};
    char story_path[32];
    snprintf(story_path, sizeof(story_path), "stories/zork%u.z3", game + 1);
    FILE *file = fopen(story_path, "rb");
    require(file != NULL, "could not open story");
    size_t size = fread(story, 1, sizeof(story), file);
    require(!ferror(file) && feof(file), "could not read complete story");
    fclose(file);

    here.chapter = game;
    award_attempt = 0;
    award_notice_frames = 0;
    invalidate_primary_menu_cache();
    nav.screen = EXPLORE;
    here.room_object = focus = here.nearby.count = carried.count = 0;
    world_graph_reset(&graph);
    travel_room = 0;
    status.finished_prompt = status.successful_ending = world.puzzle_map.valid = false;
    memset(world.visited, 0, sizeof(world.visited));
    memset(world.last_seen_item_room, 0, sizeof(world.last_seen_item_room));
    text_reset();
    transcript_clear();
    visual_state_reset();
    start_chapter_story(story, size, &platform);
    status.busy = true;
    finish_turn();
}

typedef struct {
    unsigned room;
    const char *command, *context, *current_step, *next_step;
} ReplayHintCheckpoint;

static const ReplayHintCheckpoint replay_hint_checkpoints[] = {
    {129, "read black book", NULL, "Read the black book at the Altar.", NULL},
    {238, "answer \"well\"", "Riddle from the door", "Try an answer to the riddle in the Riddle Room.", NULL},
    {ZORK3_BEAM_ROOM, "break red beam of light with sword", "Red beam of light",
     "Bring the sword to the Beam Room.", "Check the controls in the Button Room."}
};

static void check_replay_hint(const ReplayHintCheckpoint *checkpoint, bool before);

// Next steps rows wrap the way draw_next_steps lays them out.
static bool next_step_fits(const NextStep *step) {
    char amount[16];
    next_step_amount(step, amount);
    const char *end;
    const char *rest = wrap_line(step->text, next_step_first_width(amount), &end);
    return !*wrap_line(rest, NEXT_STEP_RIGHT - NEXT_STEP_X, &end);
}

// Every suggestion Next steps could offer now must fit its two-line row and
// link to a real guide question, and the candidate list must never fill up
// (that would silently drop suggestions).
static bool check_next_step_candidates(void) {
    NextStepList list;
    next_steps_collect(&list, here.chapter, here.room_object, world.visited);
    require(list.count < NEXT_STEP_CANDIDATES, "Next steps ran out of room for suggestions");
    for (unsigned i = 0; i < list.count; i++) {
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

static bool has_recorded_transfer(unsigned from, unsigned to) {
    for (unsigned i = 0; i < graph.count; i++)
        if (graph.edges[i].from == from && graph.edges[i].to == to &&
            (graph.edges[i].dir_flags & GRAPH_TRANSFER))
            return true;
    return false;
}

static void run_route(unsigned game, const char *route, unsigned seed,
                      unsigned final_room, unsigned final_score,
                      const char *alternate_command, FILE *summary) {
    fixture = route;
    fixture_line = 0;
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
                require(!z_treasure_room_thief_attack(), "defeating the thief left his entry attack enabled");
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
        if (!strcmp(expected_command, "read plaque")) {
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
    require(award_earned(Z1_CONTROLLER_IN_HAND + game * AWARDS_PER_CHAPTER),
            "controller-only ending did not award Controller in Hand");
    require(!alternate_command || used_alternate, "replay did not use the required alternate action");
    require(checked_hints, "winning replay did not reach its before-and-after hint check");
    NextStep leftover[NEXT_STEP_LIMIT];
    require(!story_next_steps(leftover), "a Next steps suggestion outlasted the puzzle it describes");
    require(suggested_turns * 3 >= turns, "Next steps had suggestions on too few turns of the route");
    if (game == 0) require(checked_thief_hit && checked_thief_defeat, "replay did not verify thief combat cues");
    if (game == 2) {
        require(status.successful_ending, "Zork III successful ending did not appear");
        require(read_plaque, "Zork III route did not read the plaque");
    }
    fprintf(summary, "Zork %u %sbutton replay passed (%u commands, score %u).\n",
            game + 1, alternate_command ? "alternate " : "", turns, final_score);
}

static void expect_screen(Screen expected) {
    require(nav.screen == expected, "unexpected screen after button press");
}

// Steps the cursor through a list twice and checks it never stops on a dimmed row.
static void require_row_skipped(unsigned row, unsigned count) {
    unsigned start = nav.selected;
    for (unsigned i = 0; i < count * 2; i++) {
        tap_button('d');
        require(nav.selected != row, "the cursor landed on a disabled row");
    }
    for (unsigned i = 0; nav.selected != start && i < count; i++) tap_button('d');
    require(nav.selected == start, "the cursor did not return to its starting row");
}

static void select_row(unsigned row) {
    if (nav.screen == PAUSE) {
        unsigned tab = pause_tab_for(row);
        while (pause_tab_for(nav.selected) != tab) tap_button('r');
        unsigned current = 0, target = 0;
        while (pause_rows[tab][current] != nav.selected) current++;
        while (pause_rows[tab][target] != row) target++;
        for (unsigned i = 2; i <= current; i += 2) tap_button('u');
        if ((current % 2) != (target % 2)) tap_button(target % 2 ? '>' : '<');
        for (unsigned i = 2; i <= target; i += 2) tap_button('d');
        require(nav.selected == row, "pause option could not be reached");
        return;
    }
    require(row < list_count(), "menu row is unavailable");
    for (unsigned i = 0; nav.selected != row && i < list_count(); i++) tap_button('d');
    require(nav.selected == row, "menu row could not be reached");
}

static void browse_rows(void) {
    unsigned count = list_count();
    if (!count) return;
    unsigned original_row = nav.selected;
    Screen original_screen = nav.screen;
    if (nav.screen == SLOT && !slot_row_enabled(0)) {
        // Continue is dimmed without a save, so Up and Down step over it.
        require_row_skipped(0, count);
        return;
    }
    tap_button('u');
    require(nav.selected == (original_row + count - 1) % count, "Up did not move to the previous row");
    for (unsigned i = 0; i < count; i++) {
        unsigned row = nav.selected;
        tap_button('d');
        require(nav.selected == (row + 1) % count, "Down did not reach the next row");
    }
    tap_button('d');
    require(nav.selected == original_row, "menu did not restore its selection after browsing");
    if (count > MENU_LINES) {
        tap_button('r');
        unsigned next = original_row + MENU_LINES < count ? original_row + MENU_LINES : count - 1;
        require(nav.selected == next, "R did not advance the menu page");
        tap_button('l');
        require(nav.selected == (next >= MENU_LINES ? next - MENU_LINES : 0),
                "L did not move to the previous menu page");
        select_row(original_row);
    }
    expect_screen(original_screen);
}

static void open_room_actions(void) {
    expect_screen(EXPLORE);
    tap_button('b');
    require(focus == here.nearby.count, "Room actions could not be focused");
    tap_button('a');
    expect_screen(ROOM_ACTIONS);
}

static void room_option(const char *name) {
    expect_screen(ROOM_ACTIONS);
    unsigned row = 0;
    while (row < list_count() && strcmp(room_options[row].name, name)) row++;
    select_row(row);
    tap_button('a');
}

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

static void walk_to(unsigned direction, unsigned destination) {
    tap_button('u');
    expect_screen(PATHS);
    if (direction < sizeof(path_alias) && path_alias[direction] != GRAPH_DIR_OTHER)
        direction = path_alias[direction];
    unsigned row = 0;
    while (row < path_count && path_options[row] != direction) row++;
    if (row == path_count) {
        fprintf(stderr, "%s:%u: %s missing from Paths in room %u\n",
                fixture, fixture_line, path_names[direction], here.room_object);
        exit(EXIT_FAILURE);
    }
    select_row(row);
    tap_button('a');
    require(status.busy && !strcmp(pending_command, path_commands[direction]), "Paths sent the wrong direction");
    finish_turn();
    require(here.room_object == destination, "Paths reached the wrong destination");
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
            unsigned layer = rendered_box_object == here.nearby.id[focus]
                ? room_focus_is_background(here.chapter, here.nearby.id[focus], rendered_box_width,
                                           rendered_box_height) ? 1 : 0
                : 2;
            unsigned position = rendered_box_object == here.nearby.id[focus] ? rendered_box_position : UINT16_MAX;
            require(layer > previous_layer || (layer == previous_layer && position >= previous),
                    "R moved focus backward within its scene layer");
            previous_layer = layer;
            previous = position;
        }
        tap_button('r');
        require(focus == here.nearby.count, "R did not wrap to Room Actions");
        tap_button('r');
        require(focus == order[0], "R did not continue from Room Actions to the leftmost target");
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
        require(focus == order[here.nearby.count - 1], "L did not continue from Room Actions to the rightmost target");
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
    expect_screen(LETTERS);
    tap_button('>');
    tap_button('a');
    expect_screen(WORDS);
    tap_button('r');
    tap_button('l');
    if (speech.word_count) {
        tap_button('a');
        expect_screen(LETTERS);
        require(speech.spoken_count == 1, "word picker did not append a word");
        tap_button('s');
        require(speech.spoken_count == 0, "word picker did not erase the selected word");
        tap_button('a');
        expect_screen(WORDS);
    }
    tap_button('b');
    expect_screen(LETTERS);
    tap_button('b');
    expect_screen(SPEAK);
    tap_button('b');
    expect_screen(ROOM_ACTIONS);
    room_option("Choose command words...");
    expect_screen(LETTERS);
    require(speech.mode == WORDS_COMMAND && !speech.spoken_count, "command word picker did not start empty");
    tap_button('b');
    expect_screen(ROOM_ACTIONS);
    require(room_options[nav.selected].destination == LETTERS, "Back did not restore the command words row");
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
        tap_button('a');
        expect_screen(HINTS);
        require(hint_topic == &hint_guide(here.chapter)[context->entry] && hint_context_label == context->label &&
                !hint_step && !hint_offset, "opening a contextual topic revealed or selected the wrong clue");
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
    if (hint_home_enabled(NEXT_STEP_HINTS)) {
        select_row(NEXT_STEP_HINTS);
        tap_button('a');
        expect_screen(NEXT_STEPS);
        render();
        tap_button('b');
        expect_screen(HINT_HOME);
        require(nav.selected == NEXT_STEP_HINTS, "Back did not return to Next steps");
    }
    tap_button('b');
    expect_screen(PAUSE);
    tap_button('t');
    expect_screen(EXPLORE);
    require(!status.busy && z_global(0) == room && z_global(1) == score && z_global(2) == turn &&
            z_resume().random == random && page == original_page,
            "browsing changed room, score, turns, random state, or story page");
}

static void look_around(void) {
    open_room_actions();
    room_option("Look");
    require(status.busy && !strcmp(pending_command, "look"), "Look did not submit the expected command");
    finish_turn();
}

static void open_target(unsigned target) {
    open_room_actions();
    room_option("Nearby objects");
    expect_screen(NEARBY);
    unsigned row = 0;
    while (row < here.nearby.count && here.nearby.id[row] != target) row++;
    select_row(row);
    tap_button('a');
    expect_screen(VERBS);
    require(action_object == target, "opened the wrong target menu");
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

static void restore_checkpoint(unsigned game, const char *save) {
    static const unsigned seeds[] = {7, 4372, 15};
    require(game < CHAPTERS, "invalid checkpoint chapter");
    start_story(game, seeds[game]);
    FILE *file = fopen(save, "rb");
    require(file != NULL, "could not open checkpoint");
    require(fread(qa_sram, 1, sizeof(qa_sram), file) == sizeof(qa_sram) && fgetc(file) == EOF &&
            !ferror(file), "invalid checkpoint size");
    fclose(file);
    save_read_achievements(qa_sram, award_ledger);
    require(save_exists(qa_sram, game), "checkpoint contains no save for this chapter");
    restore_saved_game();
    require(status.busy, "checkpoint did not restore");
    finish_turn();
}

static void choose_action(const char *verb, const char *argument) {
    require(nav.screen == VERBS || nav.screen == GROUP, "expected an object action menu");
    unsigned row = 0;
    for (; row < action_count; row++) {
        Action action = action_list[row];
        if (action.verb && !strcmp(action.verb, verb) &&
            (!argument || (action.argument && !strcmp(action.argument, argument)))) break;
    }
    if (row == action_count) {
        fprintf(stderr, "%s:%u: action '%s' is unavailable for target %u\n",
                fixture, fixture_line, verb, action_object);
        exit(EXIT_FAILURE);
    }
    select_row(row);
    tap_button('a');
}

static void choose_verb(const char *verb) {
    choose_action(verb, NULL);
}

static void choose_group(ActionGroup group) {
    expect_screen(VERBS);
    unsigned row = 0;
    while (row < action_count && action_list[row].kind != SHOW_CATEGORIES) row++;
    select_row(row);
    tap_button('a');
    expect_screen(CATEGORIES);
    for (row = 0; row < list_count() && groups[row] != group; row++) {}
    select_row(row);
    tap_button('a');
    expect_screen(GROUP);
}

static void open_bag_item(const char *name) {
    expect_screen(EXPLORE);
    tap_button('s');
    expect_screen(BAG);
    unsigned row = 0;
    for (; row < carried.count; row++) {
        char noun[Z_NAME_MAX];
        story_noun(carried.id[row], noun);
        if (!strcmp(noun, name)) break;
    }
    if (row == carried.count) {
        fprintf(stderr, "%s:%u: '%s' is missing from the bag\n", fixture, fixture_line, name);
        exit(EXIT_FAILURE);
    }
    select_row(row);
    tap_button('a');
    expect_screen(VERBS);
}

static void finish_command(const char *expected) {
    require(status.busy && !strcmp(pending_command, expected), "menu sent the wrong command");
    finish_turn();
}

static void choose_argument(const char *name) {
    expect_screen(SECOND_OBJECT);
    unsigned row = 0;
    for (; row < second.count; row++) {
        char noun[Z_NAME_MAX];
        story_noun(second.id[row], noun);
        if (!strcmp(noun, name)) break;
    }
    select_row(row);
    tap_button('a');
}

static void append_picker_word(const char *word) {
    expect_screen(LETTERS);
    while (speech.letter != (unsigned)(word[0] - 'a')) tap_button('>');
    tap_button('a');
    expect_screen(WORDS);
    unsigned row = 0;
    for (; row < speech.word_count; row++) {
        char candidate[Z_WORD_MAX];
        speech_word(speech.words[row], candidate);
        if (!strcmp(candidate, word)) break;
    }
    require(row < speech.word_count, "word is missing from the word picker");
    for (unsigned i = 0; i < row; i++) tap_button('d');
    tap_button('a');
    expect_screen(LETTERS);
}

static void submit_spoken_word(unsigned speech_row, const char *word, const char *expected) {
    open_room_actions();
    room_option("Speak...");
    expect_screen(SPEAK);
    select_row(speech_row);
    tap_button('a');
    append_picker_word(word);
    tap_button('t');
    finish_command(expected);
}

static void check_clue_word(const char *word, bool visible) {
    open_room_actions();
    room_option("Choose command words...");
    expect_screen(LETTERS);
    for (unsigned i = 0; i < (unsigned)(word[0] - 'a'); i++) tap_button('>');
    tap_button('a');
    expect_screen(WORDS);
    bool found = false;
    for (unsigned row = 0; row < speech.word_count; row++) {
        char candidate[Z_WORD_MAX];
        speech_word(speech.words[row], candidate);
        if (!strcmp(candidate, word)) found = true;
    }
    require(found == visible, "Cyclops name visibility did not match the clue state");
    tap_button('b');
    expect_screen(LETTERS);
    tap_button('b');
    expect_screen(ROOM_ACTIONS);
    tap_button('b');
    expect_screen(EXPLORE);
}

static void read_cyclops_clue(void) {
    open_target(196);
    choose_verb("read");
    finish_command("read black book");
    require(text_has(response, "Commandment #12592"), "the book did not show the commandment");
}

static void check_zscii_decoding(void) {
    fixture = "ZSCII decoding";
    extern char z_debug_decode_zscii_char(unsigned val);
    require(z_debug_decode_zscii_char(9) == ' ', "tab did not map to a space");
    require(z_debug_decode_zscii_char(11) == ' ', "sentence space did not map to a space");
    require(z_debug_decode_zscii_char(13) == '\n', "newline did not map to a newline");
    require(z_debug_decode_zscii_char(155) == 'a', "a-umlaut did not transliterate");
    require(z_debug_decode_zscii_char(157) == 'u', "u-umlaut did not transliterate");
    require(z_debug_decode_zscii_char(161) == 's', "sharp s did not transliterate");
    require(z_debug_decode_zscii_char(162) == '>', "right guillemet did not transliterate");
    require(z_debug_decode_zscii_char(163) == '<', "left guillemet did not transliterate");
    require(z_debug_decode_zscii_char(170) == 'e', "e-acute did not transliterate");
    require(z_debug_decode_zscii_char(181) == 'a', "a-grave did not transliterate");
    require(z_debug_decode_zscii_char(203) == 'o', "o-slash did not transliterate");
    require(z_debug_decode_zscii_char(213) == 'c', "c-cedilla did not transliterate");
    require(z_debug_decode_zscii_char(215) == 't', "thorn did not transliterate");
    require(z_debug_decode_zscii_char(219) == 'L', "pound sign did not transliterate");
    require(z_debug_decode_zscii_char(223) == '?', "inverted question mark did not transliterate");
    require(z_debug_decode_zscii_char(224) == '?', "reserved ZSCII did not fall back");
}

static void check_tour_guidebook_text(void) {
    fixture = "Zork I Dam Lobby tour guidebook";
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/route-120-lit.sav");
    open_target(215);
    choose_verb("read");
    finish_turn();
    const char heading[] = "Flood Control Dam #3";
    const char *title = strstr(response, heading);
    require(title != NULL, "the tour guidebook title did not render correctly");
    require(title == response || title[-1] != '?',
            "the tour guidebook title contained an unrendered control character");
}

static void check_cyclops_clue_visibility(void) {
    fixture = "Zork I Cyclops clue visibility";
    fixture_line = 0;
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/route-129-lit.sav");
    check_clue_word("odysseus", false);
    check_clue_word("ulysses", false);
    audio_take_story_cue();
    read_cyclops_clue();
    require(audio_take_story_cue() == AUDIO_CUE_BOOK, "reading the clue did not play the book cue");
    send_command("read black book"); finish_turn();
    require(audio_take_story_cue() == AUDIO_CUE_NONE, "rereading the clue replayed the book cue");
    check_clue_word("odysseus", true);
    check_clue_word("ulysses", true);

    restore_saved_game();
    require(status.busy, "could not restore the save from before reading");
    finish_turn();
    check_clue_word("odysseus", false);
    check_clue_word("ulysses", false);
    read_cyclops_clue();
    tap_button('t');
    expect_screen(PAUSE);
    select_row(2);
    tap_button('a');
    require(text_has(response, "Game saved."), "could not save after reading the clue");
    visual_state_reset();
    restore_saved_game();
    require(status.busy, "could not restore the save from after reading");
    finish_turn();
    check_clue_word("odysseus", true);
    check_clue_word("ulysses", true);
    puts("Zork I button replay passed Cyclops clue discovery and save/restore.");
}

static void check_learned_spells(void) {
    fixture = "Zork II learned spells";
    fixture_line = 0;
    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-finish/re-audit/route-16-lit.sav");
    require(!visual_state_wizard_spells(), "old checkpoint unexpectedly knows a spell");
    open_room_actions();
    room_option("Speak...");
    expect_screen(SPEAK);
    unsigned ordinary_options = sizeof(speech_options) / sizeof(speech_options[0]);
    require(list_count() == ordinary_options, "spell shortcuts appeared before hearing a spell");
    tap_button('b');
    tap_button('b');

    audio_take_story_cue();
    for (unsigned i = 0; i < 60 && !visual_state_wizard_spells(); i++) {
        open_room_actions();
        room_option("Wait");
        finish_command("wait");
    }
    uint16_t heard = visual_state_wizard_spells();
    const char *spell = learned_spell_at(0);
    require(spell && !learned_spell_at(1) && text_has(response, spell),
            "the Wizard's dialogue did not reveal exactly the audible spell");
    require(audio_take_story_cue() == AUDIO_CUE_SPELL, "learning the spell did not cue magic");

    tap_button('t');
    expect_screen(PAUSE);
    select_row(2);
    tap_button('a');
    require(text_has(response, "Game saved."), "could not save the learned spell");
    visual_state_reset();
    restore_saved_game();
    require(status.busy, "could not restore the learned spell");
    finish_turn();
    require(visual_state_wizard_spells() == heard, "Restore did not recover the exact spell list");

    open_room_actions();
    room_option("Speak...");
    expect_screen(SPEAK);
    require(list_count() == ordinary_options + 1, "Speak did not add the learned spell menu");
    select_row(ordinary_options);
    tap_button('a');
    expect_screen(LEARNED_SPELLS);
    require(list_count() == 1 && learned_spell_at(0) == spell, "learned spell list is incorrect");
    tap_button('b');
    expect_screen(SPEAK);
    require(nav.selected == ordinary_options, "Back did not return to Learned spells");
    tap_button('a');
    expect_screen(LEARNED_SPELLS);
    tap_button('a');
    char expected[COMMAND_SIZE];
    require(speech_command(WORDS_SAY, spell, expected), "could not build the spell command");
    finish_command(expected);
    puts("Zork II button replay passed learning, saving, restoring, and selecting a Wizard spell.");
}

static void check_place_mat_actions(void) {
    fixture = "place mat key discovery";
    fixture_line = 0;
    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/keyhole-knocked.sav");
    open_target(100);
    require(action_count == 7 && text_equal(action_list[2].name, "Pull") &&
            text_equal(action_list[3].name, "Move"),
            "the hidden key did not enable both actions that move the mat");
    choose_verb("pull");
    audio_take_story_cue();
    finish_command("pull place mat");
    require(text_has(response, "rusty iron key falls from it"), "pulling the mat failed to reveal the key");
    require(audio_take_story_cue() == AUDIO_CUE_MAT, "revealing the key did not cue the mat sound");
    open_target(100);
    require(action_count == 5 && text_equal(action_list[2].name, "Smell") &&
            text_equal(action_list[3].name, "Look inside"),
            "the menu kept the key-discovery actions after revealing the key");
}

static void check_bulk_story_commands(void) {
    fixture = "bulk story commands";
    fixture_line = 0;
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/living-dropped.sav");
    send_command("take all");
    finish_turn();
    unsigned player = chapters[here.chapter].player;
    require(z_parent(227) == player && z_parent(146) == player &&
            text_has(response, "the rug is extremely heavy") &&
            text_has(response, "the trophy case is securely fastened"),
            "ordinary refusals discarded successful bulk pickups");

    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/route-27-lit.sav");
    send_command("take all");
    finish_turn();
    require(z_parent(138) == player && z_parent(186) == 138 &&
            text_has(response, "brown sack: Taken."),
            "bulk pickup did not preserve the contents of the bottle");
    audio_take_story_cue();
    send_command("drop all except bottle");
    finish_turn();
    require(z_parent(138) == player && z_parent(186) == 138 &&
            text_has(response, "brown sack: Dropped."),
            "bulk drop did not honor the exception and its contents");
    require(audio_take_story_cue() == AUDIO_CUE_DROP, "bulk drop did not play its cue");
    puts("Zork I bulk commands preserved successful actions, exceptions, and nested contents.");
}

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
    require(has_progress && text_has(response, "Game saved."), "save failed after command recovery");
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
    require(transcript_used >= saved_size && !memcmp(transcript, saved_transcript, saved_size),
            "restore lost the story log through the failed command");
    require(world_graph_encode(&graph, restored_graph, sizeof(restored_graph)) == saved_graph_size &&
            !memcmp(encoded_graph, restored_graph, saved_graph_size),
            "restore changed the saved map");
}

static void check_failed_story_turn_recovery(void) {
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

static void check_boat_launch(void) {
    fixture = "Zork I boat launch";
    fixture_line = 0;
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/boat-on-land.sav");
    unsigned player = chapters[here.chapter].player;
    require(here.room_object == 111 && z_parent(player) != 208, "expected to be ashore at Dam Base");
    require(current_audio_track() == AUDIO_WATER, "Dam Base did not select the water bed");
    open_target(208);
    choose_verb("enter");
    finish_command("enter magic boat");
    require(here.room_object == 111 && z_parent(player) == 208, "boarding did not put the player in the boat");
    require(!known_travel_destination(here.chapter, ZORK1_DAM_BASE, 0) &&
            !known_travel_destination(here.chapter, ZORK1_DAM_BASE, 8),
            "guidance told the player to climb aboard the boat");
    walk_to(0, ZORK1_DAM_BASE);
    require(text_has(response, "boat's instructions"), "the story allowed climbing aboard the boat");
    open_room_actions();
    room_option("Launch");
    audio_take_story_cue();
    finish_command("launch");
    require(here.room_object == 37 && z_parent(player) == 208 && text_has(response, "Frigid River"),
            "launch did not carry the occupied boat onto the river");
    require(current_audio_track() == AUDIO_WATER, "the river changed the water bed after launch");
    require(audio_take_story_cue() == AUDIO_CUE_LAKE, "launching did not play a splash");
    require(known_travel_destination(here.chapter, 37, 3) == 111 && !known_travel_destination(here.chapter, 37, 9),
            "the boat route did not distinguish a landing from drift");
    send_command("west"); finish_turn();
    require(here.room_object == 111, "the boat did not return to Dam Base");
    send_command("exit magic boat"); finish_turn();
    require(!boat_occupied_at(111) && !known_travel_destination(here.chapter, 37, 3),
            "the water route remained available after disembarking");
    require(available_travel_destination(ZORK1_DAM_BASE, 0) == ZORK1_DAM,
            "disembarking did not restore the uphill route");

    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/river-launched.sav");
    send_command("wait"); finish_turn();
    require(here.room_object == 174 && has_recorded_transfer(37, 174) &&
            world_graph_destination(&graph, 37, 9) != 174,
            "waiting for the current was recorded as a Down exit");
    GraphEdge old_drift = {37, 9, 174};
    require(map_edge_direction(&old_drift) == WORLD_MAP_TRANSFER_LINK,
            "an old river record still appeared as a descent");
    puts("Zork I button replay passed boarding and launching the boat.");
}

static void check_white_cliffs_footpaths(void) {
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

static void check_temporary_map_passages(void) {
    fixture = "solid and immaterial rainbow guidance";
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/rainbow-solid.sav");
    require(here.room_object == ZORK1_RAINBOW_END, "expected End of Rainbow");
    send_command("east"); finish_turn();
    require(here.room_object == ZORK1_RAINBOW &&
            world_graph_destination(&graph, ZORK1_RAINBOW_END, 8) == ZORK1_RAINBOW,
            "East did not record the canonical Up onto the rainbow");
    walk_to(3, ZORK1_RAINBOW_END);
    route_destination = ZORK1_RAINBOW;
    send_command("wave sceptre"); finish_turn();
    require(route_destination == ZORK1_RAINBOW && !world_route_len,
            "guidance kept the rainbow route after it vanished");
    send_command("wave sceptre"); finish_turn();
    require(world_route_len == 1 && displayed_route_direction() == 8,
            "the solid rainbow did not restore the canonical route");
    walk_to(8, ZORK1_RAINBOW);
    require(!route_destination, "the rainbow mark did not clear on arrival");

    fixture = "independent trapdoor return";
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/hatch-open.sav");
    require(vertical_exit(ZORK1_LIVING_ROOM, 9) == ZORK1_CELLAR,
            "the open trapdoor did not show a descent");
    walk_to(9, ZORK1_CELLAR);
    require(!trapdoor_open() && !vertical_exit(ZORK1_CELLAR, 8) &&
            !known_travel_destination(here.chapter, ZORK1_CELLAR, 8),
            "the descent invented an Up connection after the hatch shut");
    require(!world_graph_direction_is_consistent(&graph, ZORK1_CELLAR, 8, ZORK1_LIVING_ROOM),
            "the barred return was not recorded");
    require(vertical_exit(ZORK1_LIVING_ROOM, 9) == ZORK1_CELLAR,
            "the barred return erased the known descent");
    walk_to(8, ZORK1_CELLAR);
}

static void check_bat_routes(void) {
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
    WorldGraph before_legacy = graph;
    world_graph_record(&graph, 171, 0, 72);
    refresh_route_guidance();
    require(world_route_len == 1 && world_route_direction == 0,
            "legacy carryaway history overrode the verified Bat Room route");
    graph = before_legacy;
    send_command("drop clove of garlic"); finish_turn();
    walk_to(0, 72);
    require(text_has(response, "swoops down") && text_has(response, "Ladder Bottom"),
            "entering without garlic did not trigger the bat carryaway");
    require(audio_take_story_cue() == AUDIO_CUE_BAT, "the bat carryaway did not play its sound");
    require(world_graph_destination(&graph, 171, 0) != 72 &&
            world_graph_destination(&graph, 171, GRAPH_DIR_OTHER) == 72,
            "the bat carryaway was recorded as a compass exit");
    GraphEdge old_carryaway = {171, 0, 72};
    require(map_edge_direction(&old_carryaway) == WORLD_MAP_NO_LINK,
            "an old bat carryaway was projected as a passage");
    puts("Zork I button replay passed the Bat Room with and without garlic.");
}

static void check_well_bucket(void) {
    fixture = "Zork II well bucket";
    fixture_line = 0;
    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/bucket-before-rise.sav");
    unsigned player = chapters[here.chapter].player;
    require(here.room_object == 119 && z_parent(player) == 52, "expected to be in the bucket at the well bottom");
    audio_take_story_cue();
    open_bag_item("water");
    choose_group(COMBINE);
    choose_action("pour", "in");
    choose_argument("bucket");
    finish_command("pour water in bucket");
    require(here.room_object == 8 && z_parent(player) == 52 && text_has(response, "bucket rises"),
            "water did not raise the occupied bucket");
    require(audio_take_story_cue() == AUDIO_CUE_WELL, "raising the well bucket did not cue the chain");
    require(has_recorded_transfer(119, 8) && !vertical_exit(8, 9),
            "the bucket ride appeared as a downward passage");
    open_bag_item("teapot");
    choose_verb("fill");
    finish_command("fill teapot");
    require(here.room_object == 119 && z_parent(player) == 52 && text_has(response, "bucket descends"),
            "recovering the water did not lower the bucket");
    require(audio_take_story_cue() == AUDIO_CUE_WELL, "lowering the well bucket did not cue the chain");
    require(has_recorded_transfer(8, 119) && !vertical_exit(119, 8),
            "the downward bucket ride appeared as an upward passage");
    open_target(52);
    choose_verb("stand");
    finish_command("stand");
    require(z_parent(player) != 52, "standing did not let the player out of the bucket");
    puts("Zork II button replay passed the well bucket round trip.");
}

static void check_aquarium_sphere(void) {
    fixture = "Zork II aquarium sphere";
    fixture_line = 0;
    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/aquarium-intact.sav");
    require(here.room_object == ZORK2_AQUARIUM_ROOM, "expected the Aquarium Room");
    unsigned score = z_global(1);
    open_bag_item("elvish sword");
    choose_group(COMBINE);
    choose_verb("throw");
    choose_argument("aquarium");
    audio_take_story_cue();
    finish_command("throw elvish sword at aquarium");
    require(text_has(response, "shatters the glass") && z_parent(17) == here.room_object,
            "throwing the sword did not break the aquarium and expose the dead serpent");
    require(audio_take_story_cue() == AUDIO_CUE_GLASS, "breaking the aquarium did not play glass");
    open_target(31);
    choose_verb("take");
    finish_command("take clear sphere");
    require(z_parent(31) == chapters[here.chapter].player && z_global(1) == score + 20,
            "the clear sphere did not enter the bag or award its points");
    puts("Zork II button replay passed breaking the aquarium and taking the sphere.");
}

static void check_beam_entry(void) {
    fixture = "Zork III beam and mirror entry";
    fixture_line = 0;
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/beam-before.sav");
    require(here.room_object == ZORK3_BEAM_ROOM, "expected the Beam Room");
    audio_take_story_cue();
    walk_to(2, ZORK3_BUTTON_ROOM);
    send_command("push red button"); finish_turn();
    require(!zork3_mirror_panel_open() && audio_take_story_cue() == AUDIO_CUE_NONE,
            "the unblocked beam played the successful latch cue");
    walk_to(0, ZORK3_BEAM_ROOM);
    open_target(27);
    choose_group(TOOLS);
    choose_verb("break");
    choose_argument("sword");
    finish_command("break red beam of light with sword");
    require(z_parent(202) == here.room_object && text_has(response, "beam is now interrupted"),
            "the sword did not stay on the floor and interrupt the beam");
    require(audio_take_story_cue() == AUDIO_CUE_BEAM, "interrupting the beam did not play its cue");
    walk_to(2, ZORK3_BUTTON_ROOM);
    open_target(191);
    choose_verb("push");
    finish_command("push red button");
    require(text_has(response, "Click"), "button did not respond to the interrupted beam");
    require(audio_take_story_cue() == AUDIO_CUE_LATCH, "opening the mirror did not play its latch");
    walk_to(0, ZORK3_BEAM_ROOM);
    walk_to(0, 169);
    walk_to(0, 160);
    require(text_has(response, "Inside Mirror"), "the button did not open the route into the mirror");
    puts("Zork III button replay passed beam interruption and mirror entry.");
}

static void check_mirror_rotation(void) {
    fixture = "Zork III mirror rotation";
    fixture_line = 0;
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/mirror-initial.sav");
    require(here.room_object == 160, "expected to be inside the mirror");
    audio_take_story_cue();
    open_target(197);
    choose_verb("push");
    finish_command("push red panel");
    require(text_has(response, "doesn't move"), "lowered pole did not block rotation");
    require(audio_take_story_cue() == AUDIO_CUE_NONE, "blocked rotation played the mirror cue");
    open_target(2);
    choose_verb("lift");
    finish_command("lift short pole");
    require(text_has(response, "above the floor"), "short pole did not lift");
    open_target(212);
    choose_verb("push");
    finish_command("push yellow panel");
    require(here.room_object == 160 && text_has(response, "rotates clockwise") &&
            text_has(response, "indicates northwest"), "mirror did not rotate to northwest");
    require(audio_take_story_cue() == AUDIO_CUE_MIRROR, "rotating the mirror did not play its cue");
    puts("Zork III button replay passed blocked rotation and rotation after lifting the pole.");
}

static void check_grating_route(void) {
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

static void check_light_aware_guidance(void) {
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

static void check_fluoresce_route_guidance(void) {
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
    require(text_has(response, "Fluoresce") && !here.dark && !route_light_hint() &&
            displayed_route_direction() == 1,
            "guidance still required portable light after Fluoresce");
    walk_to(1, 248);
    require(!here.dark && !route_light_hint() && world_route_len == 1,
            "guidance lost the light from Fluoresce after entering the next room");
    walk_to(2, 80);
    require(!here.dark && !route_destination, "guidance did not reach the marked room using Fluoresce");
    puts("Zork II Fluoresce route guidance passed.");
}

static void check_dark_stretch_before_entry(void) {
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

static void check_hades_route_guidance(void) {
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

static void check_reservoir_route_guidance(void) {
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

static void check_maintenance_flood_guidance(void) {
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

static void check_underwater_route_guidance(void) {
    fixture = "low air guidance and forced surfacing";
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-184-lit.sav");
    walk_to(9, ZORK3_UNDERWATER);
    require(z_lake_air_turns_remaining() == 2 && urgent_route_direction() == GRAPH_DIR_OTHER,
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
    require(z_lake_air_turns_remaining() == 1, "expected the last turn of air");
    send_command("wait"); finish_turn();
    require(here.room_object == ZORK3_LAKE && !world_graph_destination(&graph, ZORK3_UNDERWATER, 8) &&
            world_graph_destination(&graph, ZORK3_UNDERWATER, GRAPH_DIR_OTHER) == ZORK3_LAKE,
            "running out of air was recorded as a deliberate Up move");
}

static void check_route_hazard_restrictions(void) {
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
    require(z_lake_roc_pending() && room_warning_visible("Roc above") && !world_route_len,
            "the roc did not suppress the surfacing route and warn the player");
    send_command("look"); finish_turn();
    render();
    require(!z_lake_roc_pending() && room_warning_visible(low_air_warning) &&
            world_route_len == 1 && urgent_route_direction() == 8,
            "safe surfacing did not return after the roc passed");
    walk_to(8, ZORK3_LAKE);
}

static void check_safe_blast(void) {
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

static void check_collapse_guidance_and_banker_escort(void) {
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
    require(z_dusty_room_collapse_turns_remaining() == 1 &&
            !z_attr(ZORK2_DUSTY_ROOM, ZORK2_ATTR_ROOM_COLLAPSED) &&
            route_destination == ZORK2_DUSTY_ROOM && !world_route_len,
            "guidance led into the Dusty Room on the fatal tick");
    send_command("look"); finish_turn();
    require(z_attr(ZORK2_DUSTY_ROOM, ZORK2_ATTR_ROOM_COLLAPSED) &&
            z_wide_ledge_collapse_pending() && !world_route_len,
            "guidance retained the route once rubble blocked it");
    walk_to(2, ZORK2_WIDE_LEDGE);
    require(text_has(response, "blocked by debris"), "South was not blocked after the collapse");
    for (unsigned i = 0; i < 5 && here.room_object == ZORK2_WIDE_LEDGE; i++) {
        send_command("wait"); finish_turn();
    }
    require(here.room_object != ZORK2_WIDE_LEDGE && text_has(response, "ledge to collapse") &&
            !wide_ledge_warning(), "the expected ledge collapse did not clear the warning");

    restore_checkpoint(1, save);
    walk_to(0, ZORK2_WIDE_LEDGE);
    send_command("enter basket"); finish_turn();
    send_command("untie wire"); finish_turn();
    send_command("close receptacle"); finish_turn();
    send_command("wait"); finish_turn();
    require(here.room_object == 177 && !wide_ledge_warning(),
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
    GraphEdge legacy_escort = {ZORK2_BANK_SMALL_ROOM, GRAPH_DIR_OTHER, ZORK2_BANK_ENTRANCE};
    require(map_edge_direction(&legacy_escort) == WORLD_MAP_TRANSFER_LINK &&
            !verified_route_edge(&legacy_escort), "older escort history became a walking route");
}

static void check_guardian_revival(void) {
    fixture = "Zork III unprotected Guardians";
    fixture_line = 0;
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/guardians-before-potion.sav");
    require(here.room_object == 54, "expected the approach to the Guardians");
    audio_take_story_cue();
    walk_to(0, 211);
    require(text_has(response, "You have died") && text_has(response, "awakening"),
            "Guardians did not trigger the expected death and revival");
    require(audio_take_story_cue() == AUDIO_CUE_REVIVAL, "the Guardians did not play the revival cue");
    require(current_audio_track() == AUDIO_STAIR, "revival did not restore the Endless Stair music");
    require(!award_earned(Z3_THE_GUARDIANS_SECRET), "fatal crossing unlocked the Guardians award");
    expect_screen(EXPLORE);
    look_around();
    require(here.room_object == 211 && text_has(response, "Endless Stair"),
            "player could not resume exploration at the Endless Stair");
    puts("Zork III button replay passed the Guardian death and revival.");
}

static void check_guardian_route_guidance(void) {
    fixture = "Zork III timed Guardian guidance";
    const char *save = "qa/mgba-room-gallery/route-data/zork-iii-audit/guardians-after-potion.sav";
    restore_checkpoint(2, save);
    require(z_guardian_protection_turns_remaining() == 2, "expected two protected moves");
    send_command("northeast"); finish_turn();
    require(here.room_object == ZORK3_GUARDIANS_HALL &&
            world_graph_destination(&graph, ZORK3_GUARDIANS_SOUTH, 0) == ZORK3_GUARDIANS_HALL,
            "Northeast did not record a canonical North crossing");
    route_destination = ZORK3_GUARDIANS_SOUTH;
    refresh_route_guidance();
    require(z_guardian_protection_turns_remaining() == 1 &&
            world_route_len == 1 && displayed_route_direction() == 2,
            "guidance omitted the safe last-turn return");
    walk_to(2, ZORK3_GUARDIANS_SOUTH);
    route_destination = ZORK3_GUARDIANS_HALL;
    refresh_route_guidance();
    GraphEdge crossing = {ZORK3_GUARDIANS_SOUTH, 0, ZORK3_GUARDIANS_HALL};
    require(!z_guardian_protection_turns_remaining() && !world_route_len &&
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

static void check_other_conditional_passages(void) {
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
}

static void check_workshop_cerberus_and_marble_routes(void) {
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

static void check_scenic_vista_return_guidance(void) {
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
    GraphEdge legacy_return = {ZORK3_ENGRAVINGS_ROOM, 6, ZORK3_SCENIC_VISTA};
    require(map_edge_direction(&legacy_return) == WORLD_MAP_TRANSFER_LINK,
            "an older Vista observation still appeared as a compass link");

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

static void check_cyclops_offerings(void) {
    fixture = "Zork I Cyclops offerings";
    fixture_line = 0;
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/cyclops-food-start.sav");
    require(here.room_object == 78, "expected the Cyclops Room");
    walk_to(8, 78);
    require(text_has(response, "let you past"), "awake Cyclops did not block the stairs");

    open_target(199);
    choose_verb("give");
    choose_argument("lunch");
    require(status.busy && !strcmp(pending_command, "give lunch to cyclops"), "food offering sent the wrong command");
    finish_turn();
    require(here.room_object == 78 && text_has(response, "hot peppers"), "Cyclops did not accept the food");

    open_target(199);
    choose_verb("give");
    choose_argument("glass bottle");
    require(status.busy && text_has(pending_command, "bottle to cyclops"), "drink offering sent the wrong command");
    audio_take_story_cue();
    finish_turn();
    require(here.room_object == 78 && text_has(response, "falls fast asleep"), "Cyclops did not fall asleep");
    require(audio_take_story_cue() == AUDIO_CUE_CYCLOPS_SLEEP, "the sleeping Cyclops did not play its cue");
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/cyclops-awake.sav");
    send_command("ulysses"); finish_turn();
    require(audio_take_story_cue() == AUDIO_CUE_CYCLOPS_FLEE, "the fleeing Cyclops did not play its cue");
    puts("Zork I button replay passed the blocked stair and Cyclops food-and-drink solution.");
}

static void check_cyclops_stair_guidance(void) {
    fixture = "Zork I Cyclops stairs and Thief warning";
    fixture_line = 0;
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/cyclops-awake.sav");
    require(!available_travel_destination(ZORK1_CYCLOPS_ROOM, 8) &&
            !path_entry_warning(ZORK1_CYCLOPS_ROOM, 8),
            "blocked stairs advertised a destination or danger warning");
    require(!available_travel_destination(ZORK1_LIVING_ROOM, 3),
            "the Living Room advertised an unopened shortcut");

    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/cyclops-sleep.sav");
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

static void answer_riddle(const char *word) {
    char expected[COMMAND_SIZE];
    snprintf(expected, sizeof(expected), "answer \"%s\"", word);
    submit_spoken_word(1, word, expected);
}

static void check_riddle_retry(void) {
    fixture = "Zork II riddle retry";
    fixture_line = 0;
    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/riddle-closed.sav");
    require(here.room_object == 238, "expected the closed Riddle Room");
    unsigned score = z_global(1);
    walk_to(1, 238);
    require(text_has(response, "stone door is closed"), "closed riddle door did not block east");
    audio_take_story_cue();
    answer_riddle("water");
    require(z_global(1) == score && text_has(response, "hollow laugh"), "wrong answer was not rejected");
    require(audio_take_story_cue() == AUDIO_CUE_NONE, "wrong riddle answer played the door cue");
    require(!award_earned(Z2_THE_RIGHT_ANSWER), "wrong riddle answer unlocked the award");
    check_replay_hint(&replay_hint_checkpoints[1], true);
    walk_to(1, 238);
    require(text_has(response, "stone door is closed"), "wrong answer opened the door");
    answer_riddle("well");
    require(z_global(1) == score + 5, "correct riddle answer did not award five points");
    require(audio_take_story_cue() == AUDIO_CUE_RIDDLE, "solving the riddle did not play its cue");
    check_replay_hint(&replay_hint_checkpoints[1], false);
    walk_to(1, 38);
    walk_to(3, 238);
    require(z_global(1) == score + 5 && z_attr(7, ATTR_OPEN), "door did not remain open on return");
    route_destination = ZORK2_PEARL_ROOM;
    refresh_route_guidance();
    require(world_route_len == 1 && displayed_route_direction() == 1,
            "guidance omitted the solved Riddle Room door");
    puts("Zork II button replay passed the wrong riddle answer, retry, and round trip.");
}

static void check_puzzle_wall(void) {
    fixture = "Zork III Royal Puzzle wall";
    fixture_line = 0;
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/puzzle-initial.sav");
    require(here.room_object == ZORK3_ROYAL_PUZZLE_ROOM, "expected the Royal Puzzle");
    look_around();
    require(world.puzzle_map.valid, "Look did not survey the puzzle");
    PuzzleMap original_map = world.puzzle_map;
    unsigned graph_count = graph.count;
    walk_to(8, ZORK3_ROYAL_PUZZLE_ROOM);
    require(graph.count == graph_count, "a ladder attempt inside the puzzle edited the world graph");
    unsigned score = z_global(1);
    tap_button('t');
    expect_screen(PAUSE);
    select_row(2);
    tap_button('a');
    expect_screen(EXPLORE);
    require(text_has(response, "Game saved."), "could not save the surveyed puzzle");

    open_target(TARGET_EAST_WALL);
    choose_verb("push");
    require(status.busy && !strcmp(pending_command, "push east wall"), "wall picker sent the wrong command");
    audio_take_story_cue();
    finish_turn();
    require(text_has(response, "wall slides forward") && z_global(1) == score + 1,
            "pushing the wall did not advance the puzzle");
    require(audio_take_story_cue() == AUDIO_CUE_WALL, "moving the wall did not cue the stone sound");
    require(room_entry == transcript_count && !strncmp(room_entry_text(), here.room_name, strlen(here.room_name)),
            "the puzzle push did not pin the new square description");
    walk_to(2, ZORK3_ROYAL_PUZZLE_ROOM);
    require(world.puzzle_map.valid &&
            memcmp(original_map.tiles, world.puzzle_map.tiles, sizeof(world.puzzle_map.tiles)),
            "wall push and movement did not change the surveyed map");
    require(graph.count == graph_count, "a successful grid step edited the world graph");

    tap_button('t');
    expect_screen(PAUSE);
    select_row(3);
    tap_button('a');
    expect_screen(RESTORE_CONFIRM);
    select_row(1);
    tap_button('a');
    require(status.busy, "Restore did not load the surveyed puzzle");
    finish_turn();
    require(here.room_object == ZORK3_ROYAL_PUZZLE_ROOM && z_global(1) == score && world.puzzle_map.valid &&
            !memcmp(original_map.tiles, world.puzzle_map.tiles, sizeof(world.puzzle_map.tiles)),
            "Restore did not recover the original Royal Puzzle map and score");
    puts("Zork III button replay passed the Royal Puzzle wall push, movement, and map Restore.");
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
    tap_button('d');
    require(nav.selected == 1, "ending menu did not reach Restore");
    tap_button('d');
    require(nav.selected == 2, "ending menu did not reach Quit");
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
    require(nav.selected == 2, "ending menu did not wrap to Quit");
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

static void check_puzzle_restore(void) {
    unsigned room = here.room_object, turns = z_global(2), score = z_global(1);
    look_around();
    expect_screen(EXPLORE);
    tap_button('t');
    expect_screen(PAUSE);
    select_row(3);
    tap_button('a');
    expect_screen(RESTORE_CONFIRM);
    browse_rows();
    tap_button('b');
    expect_screen(PAUSE);
    require(nav.selected == 3, "Back did not return to Restore");
    tap_button('a');
    expect_screen(RESTORE_CONFIRM);
    select_row(1);
    tap_button('a');
    require(status.busy, "confirming Restore did not load the save");
    audio_take_ui_cue();
    finish_turn();
    require(audio_take_ui_cue() == AUDIO_CUE_SAVED, "successful restore did not cue completion");
    expect_screen(EXPLORE);
    require(here.room_object == room && z_global(2) == turns && z_global(1) == score &&
            text_has(response, "Saved game restored."), "Restore did not recover the Royal Puzzle state");
}

static void enter_gallery_room(unsigned game, const char *save, unsigned start_room,
                               unsigned room, const char *step) {
    restore_checkpoint(game, save);
    require(here.room_object == start_room, "checkpoint restored to the wrong room");
    while (*step == '\t' || *step == ',') {
        if (step[1] == '\n') break;
        unsigned direction, destination;
        int consumed = 0;
        require(sscanf(step + 1, "%u:%u%n", &direction, &destination, &consumed) == 2 &&
                direction < sizeof(path_commands) / sizeof(path_commands[0]), "invalid Paths replay step");
        walk_to(direction, destination);
        step += consumed + 1;
    }
    require(*step == '\n' || (*step == '\t' && step[1] == '\n'), "unexpected gallery route suffix");
    require(here.room_object == room, "gallery route reached the wrong room");
}

static void run_gallery(const char *plan, const char *examine_path, const char *action_path) {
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
        enter_gallery_room(game, save, start_room, room, step);
        if (!strcmp(screenshot, "zork-iii/states/puzzle-restored.png")) check_puzzle_restore();
        unsigned paths, targets;
        browse_room(&paths, &targets);
        look_around();
        unsigned look_room = here.room_object;
        bool look_response = response_size != 0;
        unsigned examined = 0, explored = 0;
        enter_gallery_room(game, save, start_room, room, step);
        Targets room_items = here.nearby;
        for (unsigned i = 0; i < room_items.count; i++) {
            if (i) enter_gallery_room(game, save, start_room, room, step);
            examined += examine_target(room_items.id[i], screenshot, examine_report);
            enter_gallery_room(game, save, start_room, room, step);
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

static void check_full_hint_guides(void) {
    static const unsigned expected_topics[] = {90, 94, 88};
    static const unsigned expected_clues[] = {224, 240, 226};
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

static void check_context_ship_visibility(void) {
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
}

static void open_hint_home(void) {
    tap_button('t');
    expect_screen(PAUSE);
    select_row(PAUSE_HINTS_ROW);
    tap_button('a');
    expect_screen(HINT_HOME);
}

static void close_hint_home(void) {
    expect_screen(HINT_HOME);
    tap_button('b');
    expect_screen(PAUSE);
    tap_button('t');
    expect_screen(EXPLORE);
}

// Opens Next steps when it has suggestions; otherwise checks its card is dimmed and skipped.
static bool open_next_steps(void) {
    expect_screen(HINT_HOME);
    if (!hint_home_enabled(NEXT_STEP_HINTS)) {
        require_row_skipped(NEXT_STEP_HINTS, HINT_HOME_COUNT);
        return false;
    }
    select_row(NEXT_STEP_HINTS);
    tap_button('a');
    expect_screen(NEXT_STEPS);
    return true;
}

static bool shows_next_step(const char *expected) {
    expect_screen(NEXT_STEPS);
    NextStep steps[NEXT_STEP_LIMIT];
    unsigned count = story_next_steps(steps);
    for (unsigned i = 0; i < count; i++)
        if (!strcmp(steps[i].text, expected)) return true;
    return false;
}

static void check_replay_hint(const ReplayHintCheckpoint *checkpoint, bool before) {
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
    if (opened) tap_button('b');
    close_hint_home();
    require(!status.busy && here.room_object == room && z_global(2) == turn && z_global(1) == score &&
            page == story_page && focus == previous_focus && transcript_used == log_size &&
            z_resume().random == random, "examining a hint changed the replay state");
}

static void check_next_steps(const char *expected, bool visible) {
    unsigned room = here.room_object, turn = z_global(2), score = z_global(1);
    open_hint_home();
    bool opened = open_next_steps();
    require((opened && shows_next_step(expected)) == visible,
            "next step did not match exploration and puzzle progress");
    render();
    if (opened) tap_button('b');
    close_hint_home();
    require(here.room_object == room && z_global(2) == turn && z_global(1) == score,
            "reading next steps changed the story");
}

static void check_cross_room_next_steps(void) {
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

static void check_pinned_room_description(void) {
    fixture = "pinned room description";
    start_story(0, 7);
    unsigned arrival = room_entry;
    require(arrival && !text_has(room_entry_text(), "leaflet"), "unexpected opening description");
    send_command("open mailbox"); finish_turn();
    send_command("take leaflet"); finish_turn();
    send_command("drop leaflet"); finish_turn();
    send_command("look at mailbox"); finish_turn();
    require(room_entry == arrival, "an object inspection replaced the room description");

    look_around();
    unsigned look = room_entry;
    require(look == transcript_count && look > arrival &&
            text_has(room_entry_text(), "leaflet") && room_entry_text()[0] != '>',
            "Look did not pin the updated description without its command line");
    send_command("take leaflet"); finish_turn();
    unsigned moves = z_global(2);
    unsigned entries = transcript_count;
    tap_button('b');
    require(show_room_text && room_text_page == 0 && focus == here.nearby.count &&
            room_entry == look && text_has(room_entry_text(), "leaflet") &&
            !status.busy && z_global(2) == moves && transcript_count == entries,
            "B did not return to the pinned Look without spending a turn");

    send_command("L."); finish_turn();
    require(room_entry == transcript_count && room_entry > look &&
            !text_has(room_entry_text(), "leaflet"), "the Look alias did not refresh the pin");
    require(write_progress(), "could not save the updated description");
    walk_to(2, 209);
    require(text_has(room_entry_text(), "South of House"), "arrival did not replace the Look pin");
    restore_saved_game();
    finish_turn();
    tap_button('b');
    require(show_room_text && text_has(room_entry_text(), "West of House") &&
            !text_has(room_entry_text(), "leaflet") &&
            text_has(transcript_expanded, "> L."), "restore did not recover the Look pin");
}

static void check_light_reveals_room_description(void) {
    static const char *const checkpoints[] = {
        "qa/mgba-room-gallery/route-data/zork-i-mine-audit/cellar.sav",
        "qa/mgba-room-gallery/route-data/zork-ii-finish/re-audit/route-19-lit.sav",
    };
    for (unsigned game = 0; game < CHAPTERS; game++) {
        fixture = "lighting the lantern in darkness";
        if (game < sizeof(checkpoints) / sizeof(*checkpoints)) {
            fixture = checkpoints[game];
            restore_checkpoint(game, checkpoints[game]);
            send_command("turn off lamp"); finish_turn();
            tap_button('b');
            require(show_room_text && room_entry == transcript_count &&
                    !strncmp(room_entry_text(), "It is now pitch black.", sizeof("It is now pitch black.") - 1),
                    "B did not reread the new darkness description after the lantern went out");
        } else {
            start_story(game, 15);
            send_command("take lamp"); finish_turn();
            walk_to(2, 217);
        }
        unsigned room = here.room_object;
        require(here.dark && text_has(room_entry_text(), "pitch black"), "expected the pinned darkness description");

        send_command("turn on lamp"); finish_turn();
        require(!here.dark && here.room_object == room && text_has(response, "now on") &&
                room_entry == transcript_count && transcript_expand_entry(room_entry - 1) &&
                text_has(transcript_expanded, "now on"),
                "lighting the lantern did not record the newly revealed room and lamp response");
        unsigned moves = z_global(2);
        unsigned entries = transcript_count;
        tap_button('b');
        const char *pinned = room_entry_text();
        require(show_room_text && !strncmp(pinned, here.room_name, strlen(here.room_name)) &&
                !text_has(pinned, "now on") && !text_has(pinned, "pitch black") &&
                !status.busy && z_global(2) == moves && transcript_count == entries,
                "B did not reread the newly revealed room without spending a turn");
        require(write_progress(), "could not save the revealed room");
        restore_saved_game();
        finish_turn();
        tap_button('b');
        pinned = room_entry_text();
        require(show_room_text && !strncmp(pinned, here.room_name, strlen(here.room_name)) &&
                !text_has(pinned, "now on") && text_has(transcript_expanded, "now on"),
                "restoring did not preserve the revealed room description");
    }
}

static void check_story_log_pagination(void) {
    fixture = "story log";
    start_story(0, 7);
    for (unsigned i = 0; i < 8; i++) {
        send_command("look");
        finish_turn();
    }
    require(transcript_count >= 8, "story log did not record the turns");
    unsigned pages = transcript_page_count();
    require(pages > 1, "story log did not paginate");
    tap_button('t');
    expect_screen(PAUSE);
    select_row(1);
    tap_button('a');
    expect_screen(STORY_LOG);
    unsigned first = transcript_page;
    require(first == 0, "story log did not start at the newest page");
    render();
    require(frame_has_label(12, 4, "Story so far", UI_PAPER), "story log heading did not use the shared header");
    require(frame_has_label(8, 19, "Most recent first", UI_BACK), "story log order label did not use teal");
    require(frame_has_label(8, 30, "> look", UI_GOLD), "story log command did not use gold");
    require(!footer_key_color(KEY_LEFT, UI_GOLD), "L stayed gold on the newest log page");
    require(footer_key_color(KEY_LEFT, UI_DIM), "L was not dimmed on the newest log page");
    require(footer_key_color(KEY_RIGHT, UI_GOLD), "R was dim on a newer log page");
    audio_take_ui_cue();
    tap_button('<');
    require(audio_take_ui_cue() == AUDIO_CUE_NONE, "a blocked page change played a cue");
    tap_button('>');
    require(transcript_page == first + 1, "Right did not advance the story log");
    require(audio_take_ui_cue() == AUDIO_CUE_PAGE, "turning a story log page did not play its cue");
    render();
    require(footer_key_color(KEY_LEFT, UI_GOLD), "L stayed dim after paging forward");
    tap_button('<');
    require(transcript_page == first, "Left did not return to the previous log page");
    tap_button('r');
    require(transcript_page == first + 1, "R did not advance the story log");
    tap_button('l');
    require(transcript_page == first, "L did not return to the previous log page");
    while (transcript_page + 1 < transcript_page_count()) tap_button('>');
    render();
    require(!footer_key_color(KEY_RIGHT, UI_GOLD), "R stayed gold on the oldest log page");
    require(footer_key_color(KEY_RIGHT, UI_DIM), "R was not dimmed on the oldest log page");
    require(footer_key_color(KEY_LEFT, UI_GOLD), "L was dim on the oldest log page");
    require(!transcript_trimmed, "a short log was reported as trimmed");
    transcript_discard_oldest();
    require(transcript_trimmed, "dropping an entry did not mark the log trimmed");
    unsigned rows = transcript_count - 1;
    for (unsigned i = 0; i < transcript_count; i++) rows += transcript_entry_rows(i);
    while (transcript_page + 1 < transcript_page_count()) tap_button('>');
    render();
    require(frame_has_label(8, 30 + 10 * (int)(rows % LOG_SCREEN_LINES), "Earlier text trimmed.", UI_DIM),
            "trimmed log notice was missing from the oldest page");
    tap_button('b');
    expect_screen(PAUSE);
}

static void check_long_story_log_entry(void) {
    fixture = "long story log entry";
    start_story(0, 7);
    transcript_clear();
    char text[601];
    for (unsigned i = 0; i < 300; i++) {
        text[2 * i] = 'A';
        text[2 * i + 1] = '\n';
    }
    text[600] = 0;
    set_response(text);
    transcript_record_current();
    require(transcript_count == 1 && transcript_entry_rows(0) == 300 &&
            transcript_entry_rows(0) == 300,
            "a story log entry larger than the row cache was truncated");
    require(transcript_page_count() == (300 + LOG_SCREEN_LINES - 1) / LOG_SCREEN_LINES,
            "the large entry did not contribute all of its pages");
}

static bool response_chevron_has_color(int x, Color color) {
    for (int y = TEXT_Y + 2; y < TEXT_Y + 11; y++)
        for (int col = x; col < x + 9; col++)
            if (visual_qa_pixel(col, y) == color) return true;
    return false;
}

static void check_last_response_paging(void) {
    fixture = "last response paging";
    start_story(0, 7);
    char long_text[900];
    unsigned length = 0;
    const char *sentence = "The quick brown fox jumps over the lazy dog. ";
    while (length + 45 < sizeof(long_text) - 1) {
        for (const char *c = sentence; *c; c++) long_text[length++] = *c;
    }
    long_text[length] = 0;
    set_response(long_text);
    text_pages();
    require(page_count > 1, "long response did not paginate");
    page_before_review = 0;
    page = 0;
    nav.screen = TEXT_REVIEW;
    render();
    char counter[8], total[4];
    number(counter, 1);
    number(total, page_count);
    append_text(counter, sizeof(counter), "/");
    append_text(counter, sizeof(counter), total);
    int next_x = 223;
    int first_counter_x = next_x - 4 - label_width(counter);
    int previous_x = first_counter_x - 13;
    require(frame_has_label(first_counter_x, TEXT_Y + 3, counter, UI_PAPER),
            "response page count was not shown between the chevrons");
    require(!response_chevron_has_color(previous_x, UI_GOLD), "Left stayed gold on the first response page");
    require(response_chevron_has_color(previous_x, UI_DIM), "L was not dimmed on the first response page");
    require(response_chevron_has_color(next_x, UI_GOLD), "R was dim while more response pages exist");
    tap_button('>');
    require(page == 1, "Right did not advance the last response");
    render();
    require(response_chevron_has_color(previous_x, UI_GOLD), "L stayed dim after paging forward");
    while (page + 1 < page_count) tap_button('>');
    render();
    require(!response_chevron_has_color(next_x, UI_GOLD), "R stayed gold on the last response page");
    require(response_chevron_has_color(next_x, UI_DIM), "R was not dimmed on the last response page");
    unsigned last = page;
    tap_button('<');
    require(page == last - 1, "Left did not return to the previous response page");
    tap_button('b');
    expect_screen(PAUSE);
}

static void check_world_view(void) {
    fixture = "world view";
    start_story(0, 7);
    send_command("south");
    finish_turn();
    send_command("east");
    finish_turn();
    tap_button('t');
    expect_screen(PAUSE);
    select_row(4);
    tap_button('a');
    expect_screen(MAP);
    render();
    require(world_count > 0, "world map has no discovered rooms");
    bool frontier = false;
    for (unsigned i = 0; i < world_count; i++) frontier = frontier || world_nodes[i].frontier;
    require(frontier, "world map has no frontier stubs for missed rooms");
    update(KEY_RIGHT);
    update(KEY_DOWN);
    render();
    update(KEY_SELECT);
    render();
    tap_button('b');
    expect_screen(PAUSE);
}

static void check_map_vertical_navigation(void) {
    fixture = "map vertical navigation";
    start_story(0, 7);
    send_command("south"); finish_turn();
    send_command("east"); finish_turn();
    send_command("open window"); finish_turn();
    send_command("enter window"); finish_turn();
    send_command("west"); finish_turn();
    require(here.room_object == 75, "did not reach the Living Room");
    world_graph_record(&graph, 75, 8, 5);
    world_graph_record(&graph, 75, 9, 33);
    tap_button('t');
    expect_screen(PAUSE);
    select_row(4);
    tap_button('a');
    expect_screen(MAP);
    render();
    unsigned living = world_node_index(75);
    require(living < world_count && (world_node_ports(living) & 0x03) == 0x03,
            "known up/down edges did not draw their shadows");
    // The Kitchen is down and right: West of House holds the spot directly left of it.
    tap_button('>');
    tap_button('d');
    require(world_selected == 27, "D-pad did not move focus to the Kitchen");
    require(audio_take_ui_cue() == AUDIO_CUE_MOVE, "changing the map node did not play a tick");
    tap_button('s');
    require(map_room == 75, "Select did not return to the player's room");
    tap_button('l');
    require(map_room == 5, "L did not load the Up room");
    tap_button('r');
    require(map_room == 75, "R did not return by the inverse direction");
    map_room = 75;
    world_selected = 75;
    world_ready = false;
    tap_button('r');
    require(map_room == 33, "R did not load the Down room");
    tap_button('l');
    require(map_room == 75, "L did not return by the inverse direction");
    tap_button('b');
    expect_screen(PAUSE);
}

static void check_map_unvisited_vertical(void) {
    fixture = "map unvisited vertical";
    start_story(0, 7);
    audio_take_ui_cue();
    tap_button('r');
    require(audio_take_ui_cue() == AUDIO_CUE_MOVE, "changing the room target did not play a tick");
    send_command("south"); finish_turn();
    send_command("east"); finish_turn();
    send_command("open window"); finish_turn();
    send_command("enter window"); finish_turn();
    send_command("west"); finish_turn();
    require(here.room_object == 75, "did not reach the Living Room");
    world_graph_record(&graph, 75, 9, 33);
    tap_button('t');
    expect_screen(PAUSE);
    select_row(4);
    tap_button('a');
    expect_screen(MAP);
    render();
    require(footer_key_color(KEY_R, UI_GOLD), "R was dimmed despite a known down exit");
    tap_button('r');
    require(map_room == 33, "R did not load the known unvisited room");
    render();
    require(footer_key_color(KEY_L, UI_GOLD), "return shortcut was dimmed in the unvisited room");
    require(!footer_key_color(KEY_R, UI_GOLD) && footer_key_color(KEY_R, UI_DIM),
            "unavailable down shortcut was not dimmed in the unvisited room");
    unsigned index = world_node_index(33);
    require(index < world_count && world_nodes[index].frontier,
            "a known unvisited room was not shown as ?");
    require(footer_key_color(KEY_A, UI_DIM), "A was enabled for an unvisited room");
    tap_button('a');
    require(map_room == 33 && !route_destination, "A marked or left an unvisited room");
    tap_button('r');
    require(map_room == 33, "a ? room offered another vertical move");
    tap_button('l');
    require(map_room == 75, "L did not return by the inverse direction");
    tap_button('r');
    require(map_room == 33, "R did not reopen the unvisited room");
    tap_button('s');
    require(map_room == 75, "Select did not return from the ? room");
    tap_button('b');
    expect_screen(PAUSE);
    tap_button('t');
    send_command("move rug"); finish_turn();
    send_command("open trap door"); finish_turn();
    send_command("take lamp"); finish_turn();
    send_command("turn on lamp"); finish_turn();
    open_map();
    render();
    tap_button('r');
    render();
    require(world_selected == 33 && !room_seen(33) && footer_key_color(KEY_A, UI_GOLD),
            "opening the trap door did not enable marking the unexplored Cellar");
    tap_button('a');
    require(route_destination == 33 && world_route_len == 1 && world_route_direction == 9,
            "the unexplored Cellar did not become the final destination");
    tap_button('b'); tap_button('t');
    send_command("close trap door"); finish_turn();
    require(route_destination == 33 && !world_route_len,
            "closing the hatch cleared the mark or left a route through it");
    send_command("open trap door"); finish_turn();
    require(world_route_len == 1 && displayed_route_direction() == 9,
            "reopening the hatch did not resume the route");
    walk_to(9, 33);
    require(room_seen(33) && !route_destination, "entering the Cellar did not clear the frontier mark");
}

static void check_map_frontier_route(void) {
    fixture = "mark and follow a route to an unexplored room";
    fixture_line = 0;
    start_story(0, 7);
    enum { WEST = 64, SOUTH = 209, BEHIND = 85, CLEARING = 160 };
    walk_to(2, SOUTH);
    walk_to(3, WEST);
    route_destination = CLEARING;
    refresh_route_guidance();
    require(!world_route_len, "guidance used unexplored Behind House as a shortcut to the Clearing");
    route_destination = 0;
    open_map();
    render();
    for (unsigned i = 0; i < 3; i++) tap_button('>');
    render();
    require(world_selected == BEHIND && !room_seen(BEHIND) && footer_key_color(KEY_A, UI_GOLD),
            "the Map did not offer to mark the frontier beyond a visited room");
    tap_button('a');
    render();
    int right = 233 - label_width("Story") - 6 - 5;
    require(route_destination == BEHIND && world_route_len == 2 &&
            world_route_rooms[0] == SOUTH && world_route_rooms[1] == BEHIND &&
            frame_has_label(right - label_width("?"), 4, "?", UI_BACK),
            "the Map did not route via the visited room while concealing the destination name");
    tap_button('a');
    require(!route_destination && !world_route_len, "A did not clear the frontier mark");
    tap_button('a');

    tap_button('b'); tap_button('t');
    require(write_progress(), "could not save a mark for an unvisited room");
    route_destination = 0;
    restore_saved_game(); finish_turn();
    require(route_destination == BEHIND && world_route_len == 2 && !room_seen(BEHIND),
            "restoring the save lost the frontier mark");
    walk_to(world_route_direction, SOUTH);
    tap_button('u');
    expect_screen(PATHS);
    unsigned direction = displayed_route_direction();
    unsigned row = 0;
    while (row < path_count && path_options[row] != direction) row++;
    require(row < path_count, "the route did not show the final direction");
    select_row(row);
    render();
    require(frame_has_label(48, TEXT_Y + 3, "?", UI_PAPER),
            "Paths did not show the marked final destination as ?");
    tap_button('a'); finish_turn();
    require(here.room_object == BEHIND && room_seen(BEHIND) && !route_destination,
            "following the final step did not discover the marked room and clear the mark");
}

static void check_map_static_vertical_return(void) {
    fixture = "map static vertical return";
    start_story(0, 7);
    send_command("south"); finish_turn();
    send_command("east"); finish_turn();
    send_command("open window"); finish_turn();
    send_command("enter window"); finish_turn();
    send_command("west"); finish_turn();
    send_command("east"); finish_turn();
    require(here.room_object == 27, "did not reach the Kitchen");
    tap_button('t');
    expect_screen(PAUSE);
    select_row(4);
    tap_button('a');
    expect_screen(MAP);
    render();
    unsigned up = 0;
    const uint8_t *exit;
    if (z_property(here.room_object, path_properties[8], &exit) == 1) up = exit[0];
    require(up != 0 && !room_seen(up), "Kitchen did not expose an unvisited static up exit");
    tap_button('l');
    require(map_room == up, "L did not load the static up destination");
    render();
    unsigned index = world_node_index(up);
    require(index < world_count && world_nodes[index].frontier,
            "the static up destination was not shown as ?");
    tap_button('r');
    require(map_room == here.room_object, "R did not return to the Kitchen");
    tap_button('b');
    expect_screen(PAUSE);
}

static void open_pause_row(unsigned row);

static void check_great_door_cleft_guidance(void) {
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

static bool path_labeled(unsigned direction, const char *text) {
    unsigned row = 0;
    while (row < path_count && path_options[row] != direction) row++;
    require(row < path_count, "a labeled exit was missing from Paths");
    select_row(row);
    render();
    return frame_has_label(165, TEXT_Y + 15 + (int)(row - view_start(path_count)) * 10, text, UI_DIM);
}

static void check_cliff_climb_and_map(void) {
    fixture = "Zork III one-way cliff descent and rope lift";
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-109-lit.sav");
    require(story_cliff_rope_lowered() &&
            known_travel_destination(here.chapter, ZORK3_CLIFF_TOP, 9) == ZORK3_CLIFF_LEDGE,
            "the lowered rope did not enable the descent");
    walk_to(9, ZORK3_CLIFF_LEDGE);
    open_pause_row(4);
    expect_screen(MAP);
    render();
    require(footer_has("Above", UI_PAPER), "the cliff map did not label L Above");
    tap_button('l');
    require(world_selected == ZORK3_CLIFF_TOP, "L did not browse to the cliff top");
    tap_button('b');
    tap_button('t');
    tap_button('u');
    require(path_labeled(8, "No way"), "the climb back up was not marked No way");
    tap_button('b');
    send_command("up"); finish_turn();
    require(here.room_object == ZORK3_CLIFF_LEDGE && text_has(response, "slide back down"),
            "the story allowed climbing back up");

    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/cliff-man.sav");
    send_command("tie rope to chest"); finish_turn();
    for (unsigned i = 0; i < 3; i++) {
        send_command("wait"); finish_turn();
    }
    send_command("grab rope"); finish_turn();
    require(here.room_object == ZORK3_CLIFF_TOP &&
            has_recorded_transfer(ZORK3_CLIFF_LEDGE, ZORK3_CLIFF_TOP) &&
            !known_travel_destination(here.chapter, ZORK3_CLIFF_LEDGE, 8),
            "the rope lift was not kept separate from Up");
    GraphEdge older_lift = {ZORK3_CLIFF_LEDGE, GRAPH_DIR_OTHER, ZORK3_CLIFF_TOP};
    require(map_edge_direction(&older_lift) == WORLD_MAP_TRANSFER_LINK,
            "an older rope lift was not shown as a transfer");
    open_pause_row(4);
    expect_screen(MAP);
    tap_button('r');
    const char *hint = map_transfer_hint();
    require(world_selected == ZORK3_CLIFF_LEDGE && hint && !strcmp(hint, "Past rope lift"),
            "the cliff map omitted the observed rope lift");
}

static void check_prison_door_and_rotation_guidance(void) {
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
    GraphEdge older_rotation = {ZORK3_PRISON_CELL, GRAPH_DIR_OTHER, (uint8_t)here.room_object};
    require(map_edge_direction(&older_rotation) == WORLD_MAP_TRANSFER_LINK,
            "an older cell rotation was not shown as a transfer");
    route_destination = ZORK3_PRISON_CELL;
    refresh_route_guidance();
    require(!world_route_len, "guidance treated the rotation as a walkable route");
}

static void check_dome_rope_guidance(void) {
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

static void check_altar_descent_guidance(void) {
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

static void check_ghost_altar_guidance(void) {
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
    require(here.room_object == ZORK1_HADES_GATE && z_zork1_player_is_ghost() &&
            !here.dark && !z_child(chapters[0].player) && !z_global(ZORK1_DOME_ROPE_TIED),
            "jumping from the Dome Room did not make the player a ghost");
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
    require(!z_zork1_player_is_ghost() && text_has(response, "deep in the woods"),
            "praying at the Altar did not revive the player");
    puts("Hades to Altar ghost guidance passed.");
}

static void check_one_way_map_above(void) {
    static const struct {
        unsigned game, top, bottom;
        const char *save, *refusal;
    } cases[] = {
        {0, 11, 18, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/dome-tied.sav",
         "cannot reach the rope"},
        {0, ZORK1_ALTAR, ZORK1_CAVE_BELOW_ALTAR,
         "qa/mgba-room-gallery/route-data/zork-i-mine-audit/route-129-lit.sav",
         "can't go that way"},
        {2, 39, ZORK3_AQUEDUCT, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-39-lit.sav",
         "too far above your head"},
    };
    fixture = "one-way descents on the map";
    for (unsigned i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        restore_checkpoint(cases[i].game, cases[i].save);
        if (cases[i].game == 2) {
            send_command("open manhole");
            finish_turn();
        }
        walk_to(9, cases[i].bottom);
        open_pause_row(4);
        expect_screen(MAP);
        render();
        require(footer_has("Above", UI_PAPER), "one-way descent did not show Above in the footer");
        tap_button('l');
        require(world_selected == cases[i].top, "L did not browse to the upper room");
        tap_button('b');
        tap_button('t');
        expect_screen(EXPLORE);
        send_command("up");
        finish_turn();
        require(here.room_object == cases[i].bottom && text_has(response, cases[i].refusal),
                "the story allowed an upward return");
    }
}

static void check_engraving_door_guidance(void) {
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

static void check_dungeon_entrance_guidance(void) {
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
    GraphEdge older_admission = {ZORK3_DUNGEON_ENTRANCE, GRAPH_DIR_OTHER, ZORK3_NARROW_CORRIDOR};
    require(map_edge_direction(&older_admission) == WORLD_MAP_TRANSFER_LINK,
            "an older admission was not shown as a transfer");
    world_selected = ZORK3_DUNGEON_ENTRANCE;
    const char *hint = map_transfer_hint();
    require(hint && !strcmp(hint, "Past admission"), "the map omitted the admission label");
    walk_to(2, ZORK3_NARROW_CORRIDOR);
    require(text_has(response, "wooden door is closed"), "the story allowed walking back through the door");
}

static void check_museum_doors_by_era(void) {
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

static void check_low_room_and_crypt_guidance(void) {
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

static void check_squeeze_bank_and_arch_routes(void) {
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
    require(story_carried_weight(0) > 4 && story_drafty_squeeze_fits(),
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

static void check_mirror_volcano_and_cage_routes(void) {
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
    GraphEdge legacy_mirror = {ZORK1_MIRROR_SOUTH, GRAPH_DIR_OTHER, ZORK1_MIRROR_NORTH};
    require(map_edge_direction(&legacy_mirror) == WORLD_MAP_TRANSFER_LINK &&
            !verified_route_edge(&legacy_mirror), "legacy mirror history became a walking route");

    fixture = "Zork II paid volcano escape";
    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/volcano-gnome-offer.sav");
    require(!known_travel_destination(here.chapter, ZORK2_NARROW_LEDGE, 3) && !path_movement_cue(3),
            "Paths offered the unpaid volcano escape");
    send_command("take zorkmid"); finish_turn();
    send_command("give zorkmid to gnome"); finish_turn();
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
    require(room_warning_visible("Gas - robot, lift cage"), "the room omitted the robot rescue cue");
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
            "the cage suggested a robot order when the robot was absent");
}

static void check_royal_puzzle_world_map(void) {
    static const struct {
        const char *save;
        uint8_t museum, entrance;
    } cases[] = {
        {"qa/mgba-room-gallery/route-data/zork-iii-audit/route-227-lit.sav",
         ZORK3_MUSEUM_ENTRANCE_PRESENT, ZORK3_PUZZLE_ENTRANCE_ALT},
        {"qa/mgba-room-gallery/route-data/zork-iii-audit/route-173-lit.sav",
         ZORK3_MUSEUM_ENTRANCE_ALT, ZORK3_PUZZLE_ENTRANCE},
    };
    fixture = "Royal Puzzle world map layers";
    for (unsigned i = 0; i < sizeof(cases) / sizeof(*cases); i++) {
        unsigned museum = cases[i].museum, entrance = cases[i].entrance;
        enter_gallery_room(2, cases[i].save, museum, museum, "\n");
        open_pause_row(4);
        expect_screen(MAP);
        render();
        require(world_node_index(entrance) == world_count, "the entrance was duplicated on the museum floor");
        tap_button('r');
        render();
        require(world_selected == entrance && map_room == entrance, "R did not browse to the entrance");
        tap_button('l');
        require(map_room == museum, "L did not return from the unvisited entrance");
        tap_button('b'); tap_button('t');
        walk_to(9, entrance);

        // Old saves and typed commands can record the compass aliases.
        world_graph_record(&graph, museum, 2, entrance);
        world_graph_record(&graph, entrance, 0, museum);
        open_pause_row(4);
        render();
        require(world_node_index(museum) == world_count, "a recorded compass alias joined the two floors");
        tap_button('l');
        render();
        require(world_selected == museum && world_node_index(entrance) == world_count,
                "the recorded aliases displaced the museum's separate floor");
        tap_button('b'); tap_button('t');
    }

    enter_gallery_room(2, cases[0].save, cases[0].museum, cases[0].museum, "\n");
    walk_to(9, cases[0].entrance);
    char name[Z_NAME_MAX];
    world_label(here.room_object, name);
    require(!strcmp(name, "Puzzle Entrance 948"), "the entrance tile did not identify its museum era");
    walk_to(9, ZORK3_ROYAL_PUZZLE_ROOM);
    world_label(here.room_object, name);
    require(!strcmp(name, "Royal Puzzle"), "the interior tile did not identify the puzzle");
    open_pause_row(4);
    render();
    require(world_node_index(cases[0].entrance) == world_count, "the interior shares the entrance floor");
    tap_button('l');
    render();
    require(world_selected == cases[0].entrance, "L did not browse back to the entrance");
    tap_button('a');
    require(route_destination == cases[0].entrance && !world_route_len,
            "map browsing inferred an escape from the initial puzzle position");
    z_set_difficulty(0);

    // A route can cross floors even if both nodes are visible via another connection.
    WorldGraph empty;
    world_graph_reset(&empty);
    WorldNode nodes[] = {
        {.room = ZORK3_MUSEUM_ENTRANCE_PRESENT},
        {.x = 1, .room = ZORK3_PUZZLE_ENTRANCE_ALT},
    };
    uint8_t steps[] = {ZORK3_PUZZLE_ENTRANCE_ALT}, directions[] = {2};
    draw_world_map(&empty, nodes, 2, 0, 0, 0, 0,
                   world_label, map_edge_direction, map_connection_style, nodes[0].room,
                   steps, directions, 1);
    require(visual_qa_pixel(80, 33) != UI_GOLD, "a projected stair drew a route across the floor");
    nodes[1].room = steps[0] = ZORK3_JEWEL_PRESENT;
    directions[0] = 1;
    draw_world_map(&empty, nodes, 2, 0, 0, 0, 0,
                   world_label, map_edge_direction, map_connection_style, nodes[0].room,
                   steps, directions, 1);
    require(visual_qa_pixel(80, 33) == UI_GOLD, "a route on the same floor lost its highlight");
    WorldNode detour[] = {nodes[0], {.x = 1, .room = 176}, nodes[1]};
    detour[2].x = 2;
    draw_world_map(&empty, detour, 3, 0, 0, 0, 0,
                   world_label, map_edge_direction, map_connection_style, detour[0].room,
                   steps, directions, 1);
    require(visual_qa_pixel(80, 33) != UI_GOLD && visual_qa_pixel(120, 53) == UI_GOLD,
            "a long route did not go around the intervening room tile");
}

static void check_zork1_maze_descents(void) {
    static const struct {
        const char *save;
        uint8_t from, to;
    } cases[] = {
        {"qa/mgba-room-gallery/checkpoints/zork-1-room-19.sav", 19, 193},
        {"qa/mgba-room-gallery/checkpoints/zork-1-room-42.sav", 42, 218},
        {"qa/mgba-room-gallery/checkpoints/zork-1-room-81.sav", 81, 152},
        {"qa/mgba-room-gallery/route-data/zork-i-mine-audit/route-158-lit.sav", 158, 147},
    };
    fixture = "Zork I one-way maze descents";
    fixture_line = 0;
    for (unsigned i = 0; i < sizeof(cases) / sizeof(*cases); i++) {
        restore_checkpoint(0, cases[i].save);
        unsigned from = cases[i].from, to = cases[i].to;
        require(here.room_object == from && available_travel_destination(from, 9) == to &&
                available_travel_destination(to, 8) != from,
                "the maze descent did not predict the story destination or invented a return");
        walk_to(9, to);
        require(text_has(response, "You won't be able to get back up") &&
                world_graph_destination(&graph, from, 9) == to,
                "the descent did not record the story's one-way move");
    }

    // Return to Maze 11 after seeing Dead End 3 through the descent.
    walk_to(2, 193);
    walk_to(3, 54);
    walk_to(8, 218);
    walk_to(6, 134);
    walk_to(1, 158);
    route_destination = 147;
    refresh_route_guidance();
    require(world_route_len == 1 && displayed_route_direction() == 9,
            "guidance omitted the observed descent from Maze 11");
    tap_button('u');
    expect_screen(PATHS);
    unsigned row = 0;
    while (row < path_count && path_options[row] != 9) row++;
    require(row < path_count, "Down missing from Maze 11 Paths");
    select_row(row);
    render();
    require(frame_has_label(48, TEXT_Y + 3, "Dead End 3", UI_PAPER) &&
            frame_has_label(165, TEXT_Y + 15 + (row - view_start(path_count)) * 10,
                            "One-way descent", UI_DIM),
            "Paths omitted the descent destination or one-way cue");
    puts("Zork I maze descents passed.");
}

static void check_zork1_loopback_paths(void) {
    fixture = "Zork I loopback paths";
    fixture_line = 0;
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/route-134-lit.sav");
    require(here.room_object == 134 && fixed_exit_destination(134, 3) == 134,
            "Maze 9 did not have the expected West loop");
    tap_button('u');
    expect_screen(PATHS);
    for (unsigned i = 0; i < path_count; i++)
        require(path_options[i] != 3, "Maze 9 advertised West as a path");
    require(!available_travel_destination(134, 3), "the West loop remained routable");
    tap_button('b');
    send_command("west"); finish_turn();
    require(here.room_object == 134, "typed West stopped following the original story");
    walk_to(1, 158);

    unsigned current_room = here.room_object;
    for (unsigned room = 1; room <= z_object_count(); room++) {
        here.room_object = room;
        collect_paths();
        for (unsigned i = 0; i < path_count; i++)
            require(fixed_exit_destination(room, path_options[i]) != room,
                    "a fixed loopback appeared in Zork I Paths");
    }
    here.room_object = current_room;
    collect_paths();
    puts("Zork I loopback paths passed.");
}

static void check_maze_map_labels_and_exits(void) {
    char name[Z_NAME_MAX];
    fixture = "maze map navigation";
    enter_gallery_room(0, "qa/mgba-room-gallery/checkpoints/zork-1-room-51.sav", 51, 51, "\n");
    world_label(51, name);
    require(!strcmp(name, "Maze 5"), "the first Zork I maze tile has the wrong label");
    walk_to(2, 158);
    world_label(158, name);
    require(!strcmp(name, "Maze 11"), "a different Zork I maze room has the wrong label");
    world_label(51, name);
    require(!strcmp(name, "Maze 5"), "exploring changed a previously labeled maze room");
    walk_to(1, 50);
    world_selected = 158;
    char cue[32];
    require(map_maze_directions(cue) && !strcmp(cue, "Go NE  Back E"),
            "Maze 4 did not show the Northeast move and East return");
    walk_to(4, 158);
    world_selected = 50;
    require(map_maze_directions(cue) && !strcmp(cue, "Go E  Back NE"),
            "Maze 11 did not show the East move and Northeast return");

    fixture = "Oddly-angled Room map connections";
    const char *maze_save = "qa/mgba-room-gallery/route-data/zork-ii-finish/re-audit/route-19-lit.sav";
    enter_gallery_room(1, maze_save, 19, 19, "\n");
    require(!vertical_exit(19, 9), "the angular maze exposed an unwalked Down exit");
    walk_to(0, 202);
    walk_to(8, 19);
    map_select_room(19);
    build_world_view();
    unsigned first = world_node_index(19), second = world_node_index(202);
    require(first < world_count && second < world_count, "walked maze rooms were not on the same layer");
    require(world_nodes[first].x == 0 && world_nodes[first].y == 0 &&
            world_nodes[second].x == 0 && world_nodes[second].y == 2,
            "the angular maze tiles did not use their numbered slots");
    require(world_node_index(121) == world_count, "an unwalked maze connection appeared on the map");
    require(!vertical_exit(202, 8), "the map treated a move inside the maze as a layer change");
    world_label(19, name);
    require(!strcmp(name, "Angled 1"), "the first angular maze tile has the wrong label");
    world_label(202, name);
    require(!strcmp(name, "Angled 7"), "a different angular maze room has the wrong label");
    require(label_width(name) < 51, "the compact angled maze label does not fit a map tile");
    walk_to(8, 240);
    walk_to(9, 19);
    require(vertical_exit(19, 8) == 240, "the map lost the walked Stairway link");

    enter_gallery_room(1, maze_save, 19, 19, "\n");
    walk_to(1, 202);
    map_select_room(202);
    build_world_view();
    first = world_node_index(19);
    second = world_node_index(202);
    require(first < world_count && second < world_count &&
            world_nodes[first].x == 0 && world_nodes[first].y == 0 &&
            world_nodes[second].x == 0 && world_nodes[second].y == 2,
            "using East and recentering changed the same angular maze slots");

    enter_gallery_room(1, maze_save, 19, 19, "\n");
    walk_to(0, 202);
    walk_to(5, 121);
    route_destination = 19;
    refresh_route_guidance();
    require(!world_route_len, "routing inferred an unwalked angular maze exit");
    walk_to(2, 19);
    require(!route_destination, "the angular maze route did not clear on arrival");
    uint8_t direction;
    require(world_graph_path(&graph, 121, 19, &direction, NULL, 1,
                             false, NULL, route_path_destination, 0) == 1 && direction == 2,
            "routing ignored the walked angular maze exit");
    route_destination = 202;
    refresh_route_guidance();
    require(route_destination == 202 && !world_route_len,
            "guidance treated a past maze movement as repeatable");
    GraphEdge observation = {19, 0, 202};
    require(map_connection_style(&observation) == MAP_STYLE_CONDITIONAL,
            "the maze rendered a variable movement as a confirmed passage");
}

static void check_menhir_and_revealed_stairs_guidance(void) {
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

static void check_carousel_map_spokes(void) {
    fixture = "Carousel map bearings";
    enter_gallery_room(1, "qa/mgba-room-gallery/route-data/zork-ii-finish/re-audit/route-144-lit.sav",
                       ZORK2_CAROUSEL, ZORK2_CAROUSEL, "\n");
    walk_to(11, 238);
    walk_to(7, ZORK2_CAROUSEL);
    walk_to(11, 30);
    walk_to(2, ZORK2_CAROUSEL);
    walk_to(11, 218);
    map_select_room(218);
    build_world_view();
    unsigned hub = world_node_index(ZORK2_CAROUSEL);
    unsigned riddle = world_node_index(238), marble = world_node_index(30), topiary = world_node_index(218);
    require(hub < world_count && riddle < world_count && marble < world_count && topiary < world_count,
            "a visited Carousel spoke is absent");
    require(world_nodes[riddle].x == world_nodes[hub].x + 1 &&
            world_nodes[riddle].y == world_nodes[hub].y + 1 &&
            world_nodes[marble].x == world_nodes[hub].x &&
            world_nodes[marble].y == world_nodes[hub].y - 1 &&
            world_nodes[topiary].x == world_nodes[hub].x + 1 &&
            world_nodes[topiary].y == world_nodes[hub].y,
            "random Out moves placed rooms away from their story bearings");
    require(world_graph_destination(&graph, ZORK2_CAROUSEL, 11) == 218 &&
            !world_graph_destination(&graph, ZORK2_CAROUSEL, 1),
            "the graph confused an Out outcome with an East command");
    GraphEdge alternate = {ZORK2_CAROUSEL, 0, 238};
    require(map_edge_direction(&alternate) == 5 && map_connection_style(&alternate) == MAP_STYLE_CONDITIONAL,
            "a different attempted command changed the spoke or made it safe for guidance");

    enter_gallery_room(1, "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/machine-before.sav",
                       87, 87, "\n");
    require(!carousel_stopped(here.chapter) && !known_travel_destination(here.chapter, ZORK2_CAROUSEL, 1),
            "the spinning Carousel promised a compass destination");
    send_command("robot, push triangular button"); finish_turn();
    require(carousel_stopped(here.chapter) && known_travel_destination(here.chapter, ZORK2_CAROUSEL, 1) == 218 &&
            !known_travel_destination(here.chapter, ZORK2_CAROUSEL, 11),
            "stopping the Carousel did not enable just the predictable routes");
    send_command("robot, push triangular button"); finish_turn();
    require(!carousel_stopped(here.chapter) && !known_travel_destination(here.chapter, ZORK2_CAROUSEL, 1),
            "restarting the Carousel left a predictable compass route active");
}

// Whichever explored room is viewed, the map keeps one arrangement, unconnected
// areas stay off each other's screens, and the D-pad can still reach every room.
static void require_steady_map(void) {
    static int16_t x[256], y[256];
    static bool placed[256], reached[256];
    memset(placed, 0, sizeof placed);
    nav.screen = MAP;
    unsigned largest = 0;
    for (unsigned view = 1; view < 256; view++) {
        if (!room_seen(view)) continue;
        map_select_room(view);
        render();
        require(world_selected == view, "the map did not open on the requested room");
        if (world_count < 2 || angled_room_number(here.chapter, view)) continue;
        if (world_count > largest) largest = world_count;
        for (unsigned i = 0; i < world_count; i++) {
            const WorldNode *a = &world_nodes[i];
            require(!placed[a->room] || (x[a->room] == a->x && y[a->room] == a->y),
                    "viewing another room rearranged the map");
            placed[a->room] = true; x[a->room] = a->x; y[a->room] = a->y;
            for (unsigned j = 0; j < i; j++) {
                int gap = a->x - world_nodes[j].x;
                require(a->area == world_nodes[j].area || gap > WORLD_AREA_GAP || -gap > WORLD_AREA_GAP,
                        "two unconnected areas share a screen");
            }
        }
    }
    require(largest > 1, "no connected rooms were mapped");

    // Try every cursor position the D-pad can lead to from the current room.
    enum { SPAN = 256, HALF = SPAN / 2 };
    static bool been[SPAN][SPAN];
    static struct { int16_t x, y; uint8_t selected; } queue[SPAN * SPAN];
    memset(been, 0, sizeof been);
    memset(reached, 0, sizeof reached);
    unsigned head = 0, tail = 0;
    for (unsigned i = 0; i < 256 && !tail; i++) {
        if (!placed[i] || !room_seen(i)) continue;
        map_select_room(i);
        render();
        queue[tail].x = world_cx; queue[tail].y = world_cy; queue[tail++].selected = world_selected;
        been[world_cy + HALF][world_cx + HALF] = true;
    }
    while (head < tail) {
        unsigned at = head++;
        reached[queue[at].selected] = true;
        for (unsigned d = 0; d < 4; d++) {
            static const int8_t steps[4][2] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
            world_cx = queue[at].x; world_cy = queue[at].y; world_selected = queue[at].selected;
            map_move_cursor(steps[d][0], steps[d][1]);
            require(world_cx >= -HALF && world_cx < HALF && world_cy >= -HALF && world_cy < HALF,
                    "the map cursor ran off into empty space");
            if (been[world_cy + HALF][world_cx + HALF]) continue;
            been[world_cy + HALF][world_cx + HALF] = true;
            queue[tail].x = world_cx; queue[tail].y = world_cy; queue[tail++].selected = world_selected;
        }
    }
    for (unsigned i = 0; i < world_count; i++)
        require(reached[world_nodes[i].room], "the D-pad could not reach a room on the map");
}

static void replay_route_commands(unsigned game, const char *route, unsigned seed, const char *stop,
                                  unsigned occurrence);

// Every room of a pattern on the map keeps its place beside the others.
static void require_map_patterns(unsigned least) {
    WorldPatterns patterns = map_patterns();
    unsigned pairs = 0;
    open_map();
    render();
    for (unsigned a = 0; a < patterns.count; a++)
        for (unsigned b = 0; b < a; b++) {
            const WorldPatternRoom *one = &patterns.rooms[a], *two = &patterns.rooms[b];
            unsigned i = world_node_index(one->room), j = world_node_index(two->room);
            if (one->group != two->group || i == world_count || j == world_count ||
                world_nodes[i].area != world_nodes[j].area) continue;
            pairs++;
            require(world_nodes[i].x - world_nodes[j].x == one->x - two->x &&
                    world_nodes[i].y - world_nodes[j].y == one->y - two->y,
                    "a room left its place in a map pattern");
        }
    require(pairs >= least, "the map was missing rooms from a pattern");
}

// A map with every fixed exit in the story already walked, and Zork I's window.
static void check_fully_walked_map(unsigned game, unsigned least) {
    start_story(game, 7);
    unsigned rooms = z_parent(here.room_object);
    for (unsigned room = 1; room < 256; room++) {
        if (z_parent(room) != rooms) continue;
        world.visited[room >> 3] |= 1u << (room & 7);
        for (unsigned direction = 0; direction < GRAPH_DIR_OTHER; direction++) {
            unsigned to = fixed_exit_destination(room, direction);
            if (to && to != room && z_parent(to) == rooms) world_graph_record(&graph, room, direction, to);
        }
    }
    if (game == 0) {
        world_graph_record(&graph, 85, 10, 27);
        world_graph_record(&graph, 27, 11, 85);
    }
    require_map_patterns(least);
    require_steady_map();
}

static void check_map_areas_stay_apart(void) {
    fixture = "unconnected areas on the map";
    fixture_line = 0;
    start_story(0, 7);
    enum { HOUSE_SOUTH = 209, BEHIND = 85, CANYON_VIEW = 22, LEDGE = 21, BOTTOM = 74, RAINBOW_END = 125 };
    static const char *const walk[] = {
        "north", "north", "up", "down", "north", "east", "west", "west", "south", "north",
        "west", "south", "south", "south", "north", "east", "down", "down", "north"
    };
    for (unsigned i = 0; i < sizeof walk / sizeof *walk; i++) { send_command(walk[i]); finish_turn(); }
    require(here.room_object == RAINBOW_END, "the walk did not end at End of Rainbow");
    open_map();
    render();
    tap_button('d');
    render();
    require(world_selected == BOTTOM, "Down did not reach Canyon Bottom");
    int16_t x = world_cx, y = world_cy;
    require(visual_qa_pixel(84, 70) == UI_DIM, "Canyon Bottom had no mark for the room above");
    tap_button('d');
    render();
    require(world_cx == x && world_cy == y && world_selected == BOTTOM &&
            visual_qa_pixel(84, 70) == UI_DIM,
            "Down scrolled past Canyon Bottom and hid the room above it");
    tap_button('l'); render(); tap_button('l'); render();
    require(map_room == CANYON_VIEW, "L, L did not reach Canyon View");
    tap_button('r'); render(); tap_button('r'); render();
    require(world_selected == BOTTOM && world_cx == x && world_cy == y,
            "Canyon Bottom moved after visiting the level above");
    require_steady_map();
    require_map_patterns(60); // The house and the forest.
    replay_route_commands(0, "tests/fixtures/zork1-button-route.tsv", 7, "enter stone barrow", 1);
    require_steady_map();
    require_map_patterns(15);
    replay_route_commands(1, "tests/fixtures/zork2-button-route.tsv", 4372, "open secret door", 1);
    require_steady_map();
    require_map_patterns(15);
    replay_route_commands(2, "tests/fixtures/zork3-button-route.tsv", 15, "open bronze door", 1);
    require_steady_map();
    require_map_patterns(15);
    fixture = "fully walked maps";
    check_fully_walked_map(0, 91); // All 14 rooms.
    check_fully_walked_map(1, 21);
    check_fully_walked_map(2, 120);
    puts("Unconnected map areas stayed apart.");
}

static void check_path_labels(void) {
    fixture = "Paths labels";
    fixture_line = 0;
    enum { FLAG_RAINBOW = 108 };
    for (unsigned game = 0; game < CHAPTERS; game++) {
        start_story(game, 7);
        static const uint8_t worth_reading[CHAPTERS] = {10, 6, 8};
        unsigned rooms = z_parent(here.room_object), start = here.room_object, refused = 0;
        for (unsigned room = 1; room < 256; room++) {
            if (z_parent(room) != rooms || (game == 1 && angled_room_number(here.chapter, room))) continue;
            here.room_object = room;
            collect_paths();
            for (unsigned i = 0; i < path_count; i++) {
                if (!always_refused(here.chapter, room, path_options[i])) continue;
                refused++;
                require(refusal_worth_reading(here.chapter, room, path_options[i]),
                        "Paths offered an exit the story always refuses");
            }
        }
        require(refused == worth_reading[game], "Paths lost a refusal worth reading");
        here.room_object = start;
        collect_paths();
    }

    start_story(0, 7);
    tap_button('u');
    expect_screen(PATHS);
    require(path_labeled(1, "No way"), "the boarded front door was not marked No way");
    require(path_labeled(6, "Conditional") && !path_labeled(4, "Conditional"),
            "only the sealed barrow path should be Conditional");
    tap_button('b');
    static const char *const walk[] = {"south", "east", "east", "east", "down", "down", "north"};
    for (unsigned i = 0; i < sizeof walk / sizeof *walk; i++) { send_command(walk[i]); finish_turn(); }
    require(here.room_object == ZORK1_RAINBOW_END && !z_global(FLAG_RAINBOW), "did not reach the rainbow");
    tap_button('u');
    require(path_labeled(8, "Conditional"), "the insubstantial rainbow was not Conditional");
    tap_button('b');
    replay_route_commands(0, "tests/fixtures/zork1-button-route.tsv", 7, "move carpet", 1);
    send_command("move carpet");
    finish_turn();
    send_command("open trap door");
    finish_turn();
    send_command("down");
    finish_turn();
    tap_button('u');
    require(here.room_object == ZORK1_CELLAR && path_labeled(3, "No way"), "the Cellar ramp was not marked No way");
    tap_button('b');
    replay_route_commands(0, "tests/fixtures/zork1-button-route.tsv", 7, "sw", 10);
    tap_button('u');
    require(here.room_object == 64 && !path_labeled(6, "Conditional"), "the open barrow path stayed Conditional");
    tap_button('b');
    puts("Paths labels passed.");
}

static void check_window_map_routes(void) {
    fixture = "map routes through the kitchen window";
    start_story(0, 7);
    walk_to(5, 209);
    walk_to(4, 85);
    open_pause_row(4);
    render();
    require(!world_node_present(27), "the closed window showed a way into the Kitchen");
    tap_button('b'); tap_button('t');
    send_command("open window"); finish_turn();
    open_pause_row(4);
    render();
    unsigned behind = world_node_index(85), inside = world_node_index(27);
    require(inside < world_count && world_nodes[inside].frontier,
            "the open window did not show the unvisited Kitchen as ?");
    require(world_nodes[inside].x == world_nodes[behind].x - 1 &&
            world_nodes[inside].y == world_nodes[behind].y,
            "the Kitchen's ? was not directly left of Behind House");
    tap_button('<');
    require(world_selected == 27, "the Kitchen's ? was not selectable to the left");
    tap_button('a');
    require(route_destination == 27 && world_route_len == 1 && world_route_direction == 10,
            "the Kitchen's ? did not offer a guided In route");
    tap_button('b'); tap_button('t');
    walk_to(10, 27);
    require(!route_destination, "entering the Kitchen did not clear its mark");
    require(!world_graph_destination(&graph, 27, 11), "the test had already walked Out");

    open_pause_row(4);
    expect_screen(MAP);
    render();
    unsigned kitchen = world_node_index(27), outside = world_node_index(85);
    require(kitchen < world_count && outside < world_count &&
            world_nodes[outside].x == world_nodes[kitchen].x + 1 &&
            world_nodes[outside].y == world_nodes[kitchen].y,
            "the kitchen window did not connect the map rooms on one layer");
    require(!(world_node_ports(kitchen) & (1 << 3)) && !(world_node_ports(outside) & (1 << 2)),
            "the window still appeared as a layer change");
    tap_button('l');
    require(map_room == 187, "L stopped opening the Attic layer");
    render();
    tap_button('r');
    require(map_room == 27, "R stopped returning from the Attic layer");
    render();
    tap_button('>');
    require(world_selected == 85, "Behind House was not selectable to the right of the Kitchen");
    tap_button('a');
    require(route_destination == 85 && world_route_len == 1 && world_route_direction == 11,
            "the open window did not offer a guided Out route");
    tap_button('b'); tap_button('t');
    walk_to(11, 85);
    require(!route_destination && !world_route_len, "the Out route did not clear on arrival");

    open_pause_row(4);
    render();
    tap_button('<');
    require(world_selected == 27, "Kitchen was not selectable to the left of Behind House");
    tap_button('a');
    require(route_destination == 27 && world_route_len == 1 && world_route_direction == 10,
            "the window did not offer a guided In route");
    tap_button('b'); tap_button('t');
    send_command("close window"); finish_turn();
    require(route_destination == 27 && !world_route_len &&
            !available_travel_destination(85, 10),
            "closing the window left a route or preview through it");
    walk_to(10, 85);
    send_command("open window"); finish_turn();
    require(world_route_len == 1 && world_route_direction == 10,
            "reopening the window did not reconnect the marked route");
    walk_to(10, 27);
    require(!route_destination && !world_route_len, "the In route did not clear on arrival");
    z_set_difficulty(0);
}

static void walk_same_layer_route(unsigned destination, char pan, char shoulder,
                                  unsigned other_layer, unsigned direction) {
    unsigned origin = here.room_object;
    open_pause_row(4);
    expect_screen(MAP);
    render();
    if (other_layer) {
        tap_button(shoulder);
        require(map_room == other_layer, "the shoulder button selected the wrong layer");
        render();
        tap_button('s');
        require(map_room == origin, "Select did not return to the current room");
        render();
    }
    tap_button(pan);
    require(world_selected == destination, "the doorway destination was not selectable on the same layer");
    tap_button('a');
    require(route_destination == destination && world_route_len == 1 && world_route_direction == direction,
            "the map did not provide a route through the doorway");
    tap_button('b'); tap_button('t');
    walk_to(direction, destination);
    require(!route_destination && !world_route_len, "the doorway route did not clear on arrival");
    z_set_difficulty(0);
}

static void check_shared_layer_routes(void) {
    fixture = "map routes through Strange Passage";
    enter_gallery_room(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/strange-east.sav", 117, 117, "\n");
    walk_to(10, 78);
    walk_to(8, 82);
    walk_to(9, 78);
    walk_same_layer_route(117, '>', 'l', 82, 1);

    fixture = "map routes through the Tiny Room door";
    enter_gallery_room(1, "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/wooden-door-open.sav", 46, 46, "\n");
    walk_to(10, 59);
    walk_same_layer_route(46, 'd', 0, 0, 11);
    walk_same_layer_route(59, 'u', 'r', 124, 10);

    fixture = "map routes through the Lava Tube";
    enter_gallery_room(1, "qa/mgba-room-gallery/route-data/zork-ii-finish/re-audit/route-206-lit.sav", 206, 206, "\n");
    walk_to(10, 184);
    walk_same_layer_route(206, 'd', 'l', 117, 2);

    fixture = "map routes through the museum doors";
    enter_gallery_room(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-103-lit.sav", 103, 103, "\n");
    walk_to(11, 227);
    walk_same_layer_route(103, '>', 'r', 143, 1);
    enter_gallery_room(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-176-lit.sav", 176, 176, "\n");
    walk_to(11, 227);
    walk_same_layer_route(176, 'u', 'r', 143, 0);
}

static void check_world_graph_capture(void) {
    fixture = "world graph capture";
    start_story(0, 7);
    send_command("south");
    finish_turn();
    require(world_graph_destination(&graph, 64, 5) == 209, "South did not record the Southeast alias");
    bool unreturned = false;
    for (unsigned i = 0; i < graph.count; i++)
        if (graph.edges[i].from == 64 && graph.edges[i].to == 209)
            unreturned = (graph.edges[i].dir_flags & GRAPH_UNRETURNED) != 0;
    require(unreturned, "first traversal was not marked unreturned");
    send_command("east");
    finish_turn();
    send_command("open window");
    finish_turn();
    send_command("enter window");
    finish_turn();
    send_command("west");
    finish_turn();
    send_command("east");
    finish_turn();
    require(world_graph_destination(&graph, 27, 3) == 75, "west did not graph the return");
    require(world_graph_destination(&graph, 75, 1) == 27, "east did not graph the return");
    for (unsigned i = 0; i < graph.count; i++)
        if ((graph.edges[i].from == 75 && graph.edges[i].to == 27) ||
            (graph.edges[i].from == 27 && graph.edges[i].to == 75))
            require(!(graph.edges[i].dir_flags & GRAPH_UNRETURNED),
                    "two-way edge stayed unreturned");

    start_story(0, 7);
    send_command("south");
    finish_turn();
    send_command("east");
    finish_turn();
    send_command("open window");
    finish_turn();
    send_command("enter window");
    finish_turn();
    require(world_graph_destination(&graph, 85, 10) == 27 ||
            world_graph_destination(&graph, 85, GRAPH_DIR_OTHER) == 27,
            "enter window did not graph a portal or inferred direction");

    start_story(0, 7);
    send_command("south");
    finish_turn();
    send_command("north");
    finish_turn();
    bool marker = false, one_way = false;
    for (unsigned i = 0; i < graph.count; i++) {
        if (graph.edges[i].from == 209 && graph.edges[i].to == 0) marker = true;
        if (graph.edges[i].from == 64 && graph.edges[i].to == 209)
            one_way = (graph.edges[i].dir_flags & GRAPH_ONE_WAY) != 0;
    }
    require(marker && !one_way, "blocked North incorrectly made the Southeast passage one-way");
    send_command("northwest");
    finish_turn();
    require(here.room_object == 64 && world_graph_destination(&graph, 209, 7) == 64,
            "Northwest did not record the matching return");

    start_story(0, 7); // lamp is off: the cellar is dark
    send_command("south"); finish_turn();
    send_command("east"); finish_turn();
    send_command("open window"); finish_turn();
    send_command("enter window"); finish_turn();
    send_command("west"); finish_turn();
    require(!path_movement_cue(9), "Paths revealed the covered trap door");
    send_command("move rug"); finish_turn();
    require(path_movement_cue(9) && !strcmp(path_movement_cue(9), "Trap door"),
            "Paths did not name the uncovered trap door");
    send_command("open trap door"); finish_turn();
    send_command("down"); finish_turn();
    require(world_graph_destination(&graph, 75, 9) == 33,
            "a move into a dark room was not graphed");
}

static void check_six_word_command(void) {
    fixture = "six-word command picker";
    fixture_line = 0;
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/route-129-lit.sav");
    read_cyclops_clue();
    open_room_actions();
    room_option("Choose command words...");
    audio_take_ui_cue();
    tap_button('t');
    require(!status.busy && audio_take_ui_cue() == AUDIO_CUE_NONE, "empty command played the send cue");
    tap_button('s');
    require(audio_take_ui_cue() == AUDIO_CUE_NONE, "erasing an empty word picker played a cue");
    tap_button('>');
    require(audio_take_ui_cue() == AUDIO_CUE_MOVE, "moving the letter cursor did not play its tick");
    tap_button('<');
    for (unsigned i = 0; i < WORDS_PER_COMMAND; i++) append_picker_word("odysseus");
    render();
    require(frame_has_label(12, 36, "odysseus", UI_PAPER), "the command preview did not wrap");

    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/spheres-stacked.sav");
    send_command("take clear sphere");
    finish_turn();
    require(z_parent(31) == chapters[here.chapter].player, "could not take the clear sphere");
    open_room_actions();
    room_option("Choose command words...");
    static const char *const phrase[] = {"put", "clear", "sphere", "on", "diamon", "stand"};
    for (unsigned i = 0; i < sizeof(phrase) / sizeof(*phrase); i++) append_picker_word(phrase[i]);
    tap_button('a');
    expect_screen(LETTERS);
    require(speech.spoken_count == 6, "a full command should keep all six words");
    audio_take_ui_cue();
    tap_button('s');
    require(speech.spoken_count == 5, "could not erase the last word");
    require(audio_take_ui_cue() == AUDIO_CUE_MOVE, "erasing a word did not play its tick");
    append_picker_word("stand");
    audio_take_ui_cue();
    tap_button('t');
    require(audio_take_ui_cue() == AUDIO_CUE_SEND, "word picker submission did not cue Send");
    finish_command("put clear sphere on diamon stand");
    require(z_parent(31) != chapters[here.chapter].player, "the command did not put the sphere on the stand");
}

static void check_command_keyboard(void) {
    fixture = "command keyboard";
    start_story(0, 7);
    audio_take_ui_cue();
    tap_button('t');
    expect_screen(PAUSE);
    require(audio_take_ui_cue() == AUDIO_CUE_PANEL, "Pause did not play its opening cue");
    select_row(6);
    require(audio_take_ui_cue() == AUDIO_CUE_PAGE, "switching pause tabs did not play its cue");
    update(KEY_A);
    require(nav.screen == COMMAND, "Enter command did not open the keyboard");
    update(KEY_UP);
    require(audio_take_ui_cue() == AUDIO_CUE_NONE, "a blocked keyboard move played a cue");
    update(KEY_A);
    require(!strcmp(keyboard.text, "a"), "A did not type the selected key");
    update(KEY_SELECT);
    require(!keyboard.text[0], "Select did not clear the last key");
    require(audio_take_ui_cue() == AUDIO_CUE_MOVE, "clearing a character did not play its tick");
    update(KEY_SELECT);
    require(nav.screen == COMMAND, "Select on an empty keyboard left the keyboard");
    require(audio_take_ui_cue() == AUDIO_CUE_NONE, "clearing an empty keyboard played a cue");
    update(KEY_A);
    update(KEY_RIGHT);
    require(audio_take_ui_cue() == AUDIO_CUE_MOVE, "moving the keyboard cursor did not play its tick");
    update(KEY_A);
    require(!strcmp(keyboard.text, "ab"), "cursor movement typed the wrong key");
    update(KEY_R);
    require(!strcmp(keyboard.text, "ab "), "R did not insert a space");
    update(KEY_START);
    require(status.busy && nav.screen == EXPLORE, "Start did not send the typed command");
    require(audio_take_ui_cue() == AUDIO_CUE_SEND, "keyboard submission did not cue Send");
    finish_turn();
    tap_button('t');
    expect_screen(PAUSE);
    select_row(6);
    update(KEY_A);
    require(nav.screen == COMMAND, "keyboard did not reopen");
    update(KEY_B);
    expect_screen(PAUSE);
    update(KEY_A);
    expect_screen(COMMAND);
    audio_take_ui_cue();
    update(KEY_START);
    expect_screen(EXPLORE);
    require(!status.busy && audio_take_ui_cue() == AUDIO_CUE_ERROR,
            "the rejected keyboard submission did not play the error cue");
}

static void check_audio_settings(void) {
    fixture = "pause audio controls";
    start_story(0, 7);
    qa_sram[SRAM_SIZE - 1] = 0xff; // Erased preference byte in legacy saves.
    init_audio();
    open_room_actions();
    audio_take_ui_cue();
    room_option("Nearby objects");
    expect_screen(NEARBY);
    require(audio_take_ui_cue() == AUDIO_CUE_PANEL, "Nearby did not play its opening cue");
    tap_button('b');
    expect_screen(ROOM_ACTIONS);
    require(audio_take_ui_cue() == AUDIO_CUE_BACK, "returning from Nearby did not play the Back cue");
    room_option("Paths");
    expect_screen(PATHS);
    require(audio_take_ui_cue() == AUDIO_CUE_PANEL, "Paths did not play its opening cue");
    tap_button('b');
    expect_screen(ROOM_ACTIONS);
    tap_button('b');
    expect_screen(EXPLORE);
    require(current_audio_track() == AUDIO_FOREST, "West of House lacks the forest bed");
    send_command("south");
    finish_turn();
    require(here.room_object == 209 && current_audio_track() == AUDIO_FOREST,
            "South of House changed the White House music zone");
    tap_button('t');
    select_row(2);
    tap_button('a');
    expect_screen(EXPLORE);
    require(save_exists(qa_sram, 0), "could not create the pre-preferences story save");
    tap_button('t');
    expect_screen(PAUSE);
    require(current_audio_track() == AUDIO_FOREST, "pausing changed the room's music zone");
    select_row(PAUSE_AUDIO_ROW);
    tap_button('a');
    expect_screen(AUDIO_SETTINGS);
    require(audio_music_level() == AUDIO_LOW && audio_effect_level() == AUDIO_LOW,
            "audio defaults did not start at Low");
    audio_take_ui_cue();
    tap_button('>');
    require(audio_take_ui_cue() == AUDIO_CUE_MOVE, "changing music level did not acknowledge the change");
    tap_button('>');
    require(audio_take_ui_cue() == AUDIO_CUE_NONE, "the music volume boundary played a cue");
    tap_button('d');
    tap_button('<');
    tap_button('<');
    require(audio_music_level() == AUDIO_HIGH && audio_effect_level() == AUDIO_OFF,
            "volume changes did not clamp independently");
    tap_button('b');
    expect_screen(PAUSE);
    require(nav.selected == PAUSE_AUDIO_ROW, "Back did not return to the Audio row");
    tap_button('b');
    expect_screen(EXPLORE);
    require(audio_music_level() == AUDIO_HIGH && audio_effect_level() == AUDIO_OFF,
            "returning from the pause menu lost volume settings");
    init_audio();
    require(audio_music_level() == AUDIO_HIGH && audio_effect_level() == AUDIO_OFF,
            "volume settings did not survive audio initialization");
    restore_saved_game();
    require(status.busy, "volume settings invalidated the earlier story save");
    finish_turn();
    require(here.room_object == 209 && audio_music_level() == AUDIO_HIGH && audio_effect_level() == AUDIO_OFF,
            "restoring an earlier story save changed the persisted volume settings");
    uint8_t valid_preferences = qa_sram[SRAM_SIZE - 1];
    qa_sram[SRAM_SIZE - 1] ^= 1;
    init_audio();
    require(audio_music_level() == AUDIO_LOW && audio_effect_level() == AUDIO_LOW,
            "corrupt volume settings did not fall back to Low");
    qa_sram[SRAM_SIZE - 1] = valid_preferences;

    fixture = "music follows the room's light";
    send_command("east"); finish_turn();
    send_command("open window"); finish_turn();
    send_command("enter window"); finish_turn();
    send_command("west"); finish_turn();
    send_command("take lamp"); finish_turn();
    send_command("move rug"); finish_turn();
    send_command("open trap door"); finish_turn();
    send_command("down"); finish_turn();
    require(here.room_object == 33 && here.dark && current_audio_track() == AUDIO_OMINOUS,
            "the dark cellar did not use the ominous track");
    send_command("turn on lamp"); finish_turn();
    require(here.room_object == 33 && !here.dark && current_audio_track() == AUDIO_CAVE,
            "lighting the cellar did not restore its regular track");
    require(audio_take_story_cue() == AUDIO_CUE_LAMP, "switching on the lamp did not cue its click");
    send_command("turn on lamp"); finish_turn();
    require(audio_take_story_cue() == AUDIO_CUE_NONE, "switching on an already lit lamp played a cue");
}

static void check_scene_music(void) {
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/route-27-lit.sav");
    require(current_audio_track() == AUDIO_HOUSE, "the Kitchen lacks the house music");
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/route-122-lit.sav");
    require(current_audio_track() == AUDIO_HOUSE, "the Gallery lacks the furnished-room music");
    restore_checkpoint(0, "qa/mgba-room-gallery/checkpoints/zork-1-room-220.sav");
    require(current_audio_track() == AUDIO_HOUSE, "the Studio lacks the furnished-room music");
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/route-95-lit.sav");
    require(current_audio_track() == AUDIO_CAVE, "the drained reservoir played water ambience");
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/route-47-lit.sav");
    require(current_audio_track() == AUDIO_FALLS, "Aragain Falls lacks the waterfall bed");
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/route-22-lit.sav");
    require(current_audio_track() == AUDIO_CANYON_WIND, "Canyon View lacks canyon wind");
    send_command("down"); finish_turn();
    require(here.room_object == 21 && current_audio_track() == AUDIO_CANYON_WIND,
            "the ledge did not retain the canyon wind");
    send_command("down"); finish_turn();
    require(here.room_object == 74 && current_audio_track() == AUDIO_WATER,
            "the canyon bottom lacks the running-water bed");
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/route-106-lit.sav");
    require(current_audio_track() == AUDIO_CANYON_WIND, "the Chasm lacks canyon wind");
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/route-245-lit.sav");
    require(current_audio_track() == AUDIO_MINE, "the shaft lacks the mine bed");
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/route-31-lit.sav");
    require(current_audio_track() == AUDIO_MINE, "the old mine slide lacks the mine ambience");
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/route-120-lit.sav");
    require(current_audio_track() == AUDIO_MACHINERY, "the Dam Lobby lacks the dam interior ambience");
    restore_checkpoint(0, "qa/mgba-room-gallery/checkpoints/zork-1-room-19.sav");
    require(current_audio_track() == AUDIO_MAZE, "the Zork I maze lacks the maze bed");

    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-finish/re-audit/route-92-lit.sav");
    require(current_audio_track() == AUDIO_BANK, "the Bank Entrance lacks the bank theme");
    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-finish/re-audit/route-2-lit.sav");
    require(current_audio_track() == AUDIO_BANK, "the Vault lacks the bank theme");
    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-finish/re-audit/route-152-lit.sav");
    require(current_audio_track() == AUDIO_BANK, "the West Teller's Room lacks the bank theme");
    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-finish/re-audit/route-19-lit.sav");
    require(current_audio_track() == AUDIO_ANGLED, "the Oddly-angled Rooms lack their own theme");
    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-finish/re-audit/route-87-lit.sav");
    require(current_audio_track() == AUDIO_MACHINERY, "the Machine Room lacks machinery ambience");
    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-finish/re-audit/route-8-lit.sav");
    require(current_audio_track() == AUDIO_WATER, "the well lacks running water");
    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-finish/re-audit/route-233-lit.sav");
    require(current_audio_track() == AUDIO_STILL_WATER, "the intact aquarium lacks water ambience");
    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-finish/re-audit/route-15-lit.sav");
    require(current_audio_track() == AUDIO_ICE_CAVERNS, "the Lava Room lacks the ice and lava route ambience");
    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-finish/re-audit/route-69-lit.sav");
    require(current_audio_track() == AUDIO_WIZARD, "the Wizard's Quarters lack the wizard theme");
    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-finish/re-audit/route-94-lit.sav");
    require(current_audio_track() == AUDIO_WIZARD, "the Wizard's Workroom lacks the wizard theme");
    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-finish/re-audit/route-136-lit.sav");
    require(current_audio_track() == AUDIO_HOUSE, "the Library lacks the furnished-room music");
    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-finish/re-audit/route-190-lit.sav");
    require(current_audio_track() == AUDIO_HOUSE, "the Tea Room lacks the furnished-room music");
    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-finish/re-audit/route-30-lit.sav");
    require(current_audio_track() == AUDIO_WATER, "the Marble Hall ford lacks running water");
    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-finish/re-audit/route-141-lit.sav");
    require(current_audio_track() == AUDIO_MIRROR, "the Fresco Room lacks its ambient track");
    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-finish/re-audit/route-51-lit.sav");
    require(current_audio_track() == AUDIO_ROYAL, "the Barrow lacks the royal theme");

    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/balloon-inflated.sav");
    require(current_audio_track() == AUDIO_VOLCANO, "the grounded balloon played flight ambience");
    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/balloon-air.sav");
    require(current_audio_track() == AUDIO_BALLOON, "the airborne basket lacks flight ambience");
    send_command("land"); finish_turn();
    require(here.room_object == 13 && current_audio_track() == AUDIO_VOLCANO,
            "landing on the ledge did not restore the volcano ambience");
    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/balloon-exit-air.sav");
    require(current_audio_track() == AUDIO_BALLOON, "the rejected airborne exit stopped the flight ambience");

    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-5-lit.sav");
    require(current_audio_track() == AUDIO_MUSEUM, "the Technology Museum lacks its own music");
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-66-lit.sav");
    require(current_audio_track() == AUDIO_MUSEUM, "the past museum lacks the museum music");
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-102-lit.sav");
    require(current_audio_track() == AUDIO_STILL_WATER, "the lake shore lacks the still-water bed");
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-12-lit.sav");
    require(current_audio_track() == AUDIO_UNDERWATER, "the lake dive lacks underwater ambience");
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-181-lit.sav");
    require(current_audio_track() == AUDIO_OCEAN, "the Flathead Ocean lacks surf ambience");
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-6-lit.sav");
    require(current_audio_track() == AUDIO_MIRROR, "the Beam Room lacks the mirror bed");
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-136-lit.sav");
    require(current_audio_track() == AUDIO_MIRROR, "the Great Door lacks the mirror bed");
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-172-lit.sav");
    require(current_audio_track() == AUDIO_MIRROR, "the Engravings Room lacks the mirror bed");
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-182-lit.sav");
    require(current_audio_track() == AUDIO_WATER, "High Arch lacks running water");
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-64-lit.sav");
    require(current_audio_track() == AUDIO_OMINOUS, "the Foggy Room lacks shadowed ambience");
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-192-lit.sav");
    require(current_audio_track() == AUDIO_MACHINERY, "Room 8 lacks machinery ambience");
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-155-dark.sav");
    require(current_audio_track() == AUDIO_OMINOUS, "the dark slope played its lit cave track");
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-177-dark.sav");
    require(current_audio_track() == AUDIO_OMINOUS, "the dark lake passage played its lit cave track");
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-drafty-228.sav");
    require(current_audio_track() == AUDIO_OMINOUS, "the unlit Drafty Room played its mine track");
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-203-lit.sav");
    require(current_audio_track() == AUDIO_WATER, "the aqueduct lacks running water");
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/puzzle-initial.sav");
    require(current_audio_track() == AUDIO_PUZZLE, "the Royal Puzzle lacks its own ambience");
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-81-lit.sav");
    require(current_audio_track() == AUDIO_ROYAL, "the Crystal Grotto lacks the royal theme");
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-179-lit.sav");
    require(current_audio_track() == AUDIO_ROYAL, "the past Jewel Room lacks the royal theme");
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-211-lit.sav");
    require(current_audio_track() == AUDIO_STAIR, "the Endless Stair lacks its motif");
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-36-lit.sav");
    require(current_audio_track() == AUDIO_PIT_FIRE, "the Parapet lacks fire ambience");
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-45-lit.sav");
    require(current_audio_track() == AUDIO_PIT_FIRE, "the open prison overlook lacks fire ambience");
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-204-lit.sav");
    require(current_audio_track() == AUDIO_PIT_FIRE, "the alternate prison overlook lacks fire ambience");
}

static void check_loud_room_audio(void) {
    fixture = "Loud Room audio";
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/route-205-lit.sav");
    require(here.room_object == ZORK1_LOUD_ROOM && current_audio_track() == AUDIO_LOUD_ROOM_ROAR,
            "restoring the unsolved Loud Room did not choose the roar");
    send_command("echo"); finish_turn();
    require(text_has(response, "The acoustics of the room change subtly.") &&
            current_audio_track() == AUDIO_SILENCE, "accepted ECHO did not quiet the room");
    unsigned echo_entry = room_entry;
    require(echo_entry == transcript_count && !strncmp(room_entry_text(), "Loud Room", sizeof("Loud Room") - 1) &&
            !text_has(room_entry_text(), "deafeningly loud") && !text_has(room_entry_text(), "acoustics"),
            "the echo did not pin the quieter room description");
    send_command("take bar"); finish_turn();
    unsigned moves = z_global(2);
    tap_button('b');
    require(room_entry == echo_entry && show_room_text && z_global(2) == moves &&
            text_has(room_entry_text(), "platinum bar"),
            "B lost the pinned echo description after an ordinary command");
    send_command("west"); finish_turn();
    require(current_audio_track() == AUDIO_CAVE, "the roar interrupted music outside the Loud Room");
    send_command("east"); finish_turn();
    require(here.room_object == ZORK1_LOUD_ROOM && current_audio_track() == AUDIO_SILENCE,
            "the roar returned after solving the Loud Room");
}

static void expect_cue_for_command(const char *command, AudioCue expected) {
    send_command(command);
    finish_turn();
    if (audio_take_story_cue() != expected) {
        fprintf(stderr, "unexpected cue for %s: %s\n", command, response);
        require(false, "story cue did not match the outcome");
    }
}

static void check_story_audio(void) {
    fixture = "confirmed story sound effects";
    audio_take_story_cue();
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-36-lit.sav");
    expect_cue_for_command("look", AUDIO_CUE_NONE);
    expect_cue_for_command("turn dial to 4", AUDIO_CUE_PARAPET_DIAL);
    expect_cue_for_command("turn dial to 4", AUDIO_CUE_NONE);
    expect_cue_for_command("press button", AUDIO_CUE_PARAPET_BUTTON);

    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/rainbow-immaterial.sav");
    expect_cue_for_command("look", AUDIO_CUE_NONE);
    expect_cue_for_command("wave sceptre", AUDIO_CUE_RAINBOW);
    expect_cue_for_command("look", AUDIO_CUE_NONE);

    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-finish/re-audit/route-171-lit.sav");
    expect_cue_for_command("north", AUDIO_CUE_SWORD_GLOW);
    expect_cue_for_command("look", AUDIO_CUE_NONE);

    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/route-89-lit.sav");
    send_command("open lid"); finish_turn();
    audio_take_story_cue();
    expect_cue_for_command("turn switch with screwdriver", AUDIO_CUE_NONE);
    send_command("put coal in machine"); finish_turn();
    send_command("close lid"); finish_turn();
    audio_take_story_cue();
    expect_cue_for_command("turn switch with screwdriver", AUDIO_CUE_DIAMOND_MACHINE);
    send_command("open lid"); finish_turn();
    require(text_has(response, "revealing a huge diamond"), "the test cycle did not produce a diamond");

    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-184-lit.sav");
    expect_cue_for_command("down", AUDIO_CUE_DIVE);
    expect_cue_for_command("up", AUDIO_CUE_SURFACE);

    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/route-245-lit.sav");
    expect_cue_for_command("lower basket", AUDIO_CUE_MINE_BASKET);
    expect_cue_for_command("lower basket", AUDIO_CUE_NONE);
    expect_cue_for_command("raise basket", AUDIO_CUE_MINE_BASKET);

    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-177-dark.sav");
    expect_cue_for_command("spray can on me", AUDIO_CUE_REPELLENT);

    restore_checkpoint(0, "qa/mgba-room-gallery/checkpoints/zork-1-room-220.sav");
    expect_cue_for_command("read manual", AUDIO_CUE_MANUAL);
    expect_cue_for_command("read manual", AUDIO_CUE_NONE);
    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-finish/re-audit/route-136-lit.sav");
    static const char *const books[] = {"green", "blue", "purple", "white"};
    for (unsigned i = 0; i < 4; i++) {
        char line[32];
        snprintf(line, sizeof(line), "read %s book", books[i]);
        expect_cue_for_command(line, AUDIO_CUE_COLORED_BOOK);
        expect_cue_for_command(line, AUDIO_CUE_NONE);
    }
    require(write_progress(), "could not save the library reads");
    restore_saved_game(); finish_turn();
    expect_cue_for_command("read blue book", AUDIO_CUE_NONE);
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-105-lit.sav");
    expect_cue_for_command("read book", AUDIO_CUE_ANCIENT_BOOK);
    expect_cue_for_command("read book", AUDIO_CUE_NONE);
    audio_take_story_cue();
    start_story(0, 7);
    expect_cue_for_command("take mailbox", AUDIO_CUE_NONE);
    expect_cue_for_command("open mailbox", AUDIO_CUE_MAILBOX);
    expect_cue_for_command("open mailbox", AUDIO_CUE_NONE);
    expect_cue_for_command("take leaflet", AUDIO_CUE_PICKUP);
    expect_cue_for_command("take leaflet", AUDIO_CUE_NONE);
    expect_cue_for_command("drop leaflet", AUDIO_CUE_DROP);
    expect_cue_for_command("drop leaflet", AUDIO_CUE_NONE);
    expect_cue_for_command("close mailbox", AUDIO_CUE_MAILBOX);

    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/pool-full.sav");
    require(current_audio_track() == AUDIO_STILL_WATER, "the full pool lacks still-water ambience");
    expect_cue_for_command("look", AUDIO_CUE_NONE);
    expect_cue_for_command("throw red cake in pool", AUDIO_CUE_POOL_HISS);
    require(current_audio_track() == AUDIO_CAVE, "the evaporated pool kept its water ambience");
    expect_cue_for_command("look", AUDIO_CUE_NONE);

    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/guardians-before-potion.sav");
    expect_cue_for_command("drink from vial", AUDIO_CUE_DRINK);
    expect_cue_for_command("drink from vial", AUDIO_CUE_NONE);

    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/route-27-lit.sav");
    expect_cue_for_command("take bottle", AUDIO_CUE_CONTAINER);
    expect_cue_for_command("take bottle", AUDIO_CUE_NONE);

    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/route-11-lit.sav");
    expect_cue_for_command("tie rope to railing", AUDIO_CUE_ROPE);
    expect_cue_for_command("tie rope to railing", AUDIO_CUE_NONE);

    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/machine-before.sav");
    expect_cue_for_command("robot, push round button", AUDIO_CUE_NONE);
    expect_cue_for_command("robot, push triangular button", AUDIO_CUE_ROBOT_MACHINE);
    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/machine-before.sav");
    expect_cue_for_command("robot, push square button", AUDIO_CUE_ROBOT_MACHINE);


    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/hatch-closed.sav");
    expect_cue_for_command("open trap door", AUDIO_CUE_TRAP_DOOR);
    expect_cue_for_command("open trap door", AUDIO_CUE_NONE);
    expect_cue_for_command("close trap door", AUDIO_CUE_TRAP_DOOR);

    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-45-lit.sav");
    expect_cue_for_command("master, close door", AUDIO_CUE_CELL_DOOR);
    expect_cue_for_command("master, close door", AUDIO_CUE_NONE);

    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-136-lit.sav");
    expect_cue_for_command("wait", AUDIO_CUE_QUAKE);
    expect_cue_for_command("wait", AUDIO_CUE_NONE);

    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/cliff-man.sav");
    expect_cue_for_command("tie rope to sword", AUDIO_CUE_ROCKFALL);
    expect_cue_for_command("tie rope to chest", AUDIO_CUE_CHEST);
    expect_cue_for_command("look", AUDIO_CUE_NONE);
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/cliff-man.sav");
    expect_cue_for_command("take chest", AUDIO_CUE_ROCKFALL);

    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/machine-entered.sav");
    expect_cue_for_command("set dial to 776", AUDIO_CUE_NONE);
    expect_cue_for_command("push button", AUDIO_CUE_TIME_TRAVEL);

    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-105-lit.sav");
    expect_cue_for_command("knock on door", AUDIO_CUE_KNOCK);

    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/route-218-lit.sav");
    expect_cue_for_command("take coins", AUDIO_CUE_COINS);
    expect_cue_for_command("take coins", AUDIO_CUE_NONE);

    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/route-5-lit.sav");
    expect_cue_for_command("take egg", AUDIO_CUE_EGG);
    send_command("down"); finish_turn();
    send_command("south"); finish_turn();
    send_command("east"); finish_turn();
    send_command("open window"); finish_turn();
    send_command("west"); finish_turn();
    send_command("west"); finish_turn();
    send_command("open case"); finish_turn();
    audio_take_story_cue();
    expect_cue_for_command("put egg in case", AUDIO_CUE_TROPHY);
    expect_cue_for_command("put egg in case", AUDIO_CUE_NONE);

    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-179-lit.sav");
    expect_cue_for_command("take ring", AUDIO_CUE_JEWEL);

    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/hades-warded.sav");
    expect_cue_for_command("ring bell", AUDIO_CUE_HADES_BELL);
    expect_cue_for_command("take candles", AUDIO_CUE_PICKUP);
    expect_cue_for_command("light match", AUDIO_CUE_MATCH);
    expect_cue_for_command("light candles with match", AUDIO_CUE_CANDLES);
    expect_cue_for_command("look", AUDIO_CUE_NONE);

    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/bomb-ready.sav");
    expect_cue_for_command("burn string with match", AUDIO_CUE_FUSE);

    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/cage-before.sav");
    expect_cue_for_command("take red sphere", AUDIO_CUE_CAGE);
    expect_cue_for_command("robot, lift cage", AUDIO_CUE_CAGE);
    expect_cue_for_command("take red sphere", AUDIO_CUE_GEM);

    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/volcano-gnome-offer.sav");
    expect_cue_for_command("take zorkmid", AUDIO_CUE_COINS);
    expect_cue_for_command("give zorkmid to gnome", AUDIO_CUE_GNOME);
    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/banker-appeared.sav");
    expect_cue_for_command("give portrait to gnome", AUDIO_CUE_NONE);
    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/banker-timeout.sav");
    expect_cue_for_command("give portrait to gnome", AUDIO_CUE_GNOME);
    require(here.room_object == 92, "the banker did not return the player to the entrance");
    expect_cue_for_command("look", AUDIO_CUE_NONE);

    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-102-lit.sav");
    expect_cue_for_command("look", AUDIO_CUE_NONE);
    expect_cue_for_command("enter lake", AUDIO_CUE_LAKE);
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-163-lit.sav");
    expect_cue_for_command("look", AUDIO_CUE_NONE);
    expect_cue_for_command("down", AUDIO_CUE_SLIDE);

    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/hood-wounded.sav");
    expect_cue_for_command("take hood", AUDIO_CUE_HOOD_REVEAL);
    expect_cue_for_command("look", AUDIO_CUE_NONE);
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/hood-wounded.sav");
    expect_cue_for_command("attack figure with sword", AUDIO_CUE_HOOD_HIT);
    expect_cue_for_command("attack figure with sword", AUDIO_CUE_NONE);

    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/balloon-landed.sav");
    expect_cue_for_command("untie wire", AUDIO_CUE_NONE);
    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/balloon-landed.sav");
    expect_cue_for_command("tie wire to hook", AUDIO_CUE_TETHER);
    expect_cue_for_command("untie wire", AUDIO_CUE_TETHER);

    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/cerberus-guarding.sav");
    expect_cue_for_command("look", AUDIO_CUE_NONE);
    expect_cue_for_command("put collar on cerberus", AUDIO_CUE_COLLAR);
    expect_cue_for_command("look", AUDIO_CUE_NONE);

    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/stands-empty.sav");
    expect_cue_for_command("put clear sphere on diamond stand", AUDIO_CUE_STAND);
    expect_cue_for_command("put red sphere on ruby stand", AUDIO_CUE_STAND);
    expect_cue_for_command("put blue sphere on sapphire stand", AUDIO_CUE_FUSION);
    expect_cue_for_command("look", AUDIO_CUE_NONE);

    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/hades-ritual.sav");
    expect_cue_for_command("read book", AUDIO_CUE_BANISH);
    expect_cue_for_command("look", AUDIO_CUE_NONE);

    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/demon-before.sav");
    expect_cue_for_command("put black sphere in pentagram", AUDIO_CUE_DEMON);
    expect_cue_for_command("look", AUDIO_CUE_NONE);
    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/demon-present.sav");
    require(audio_take_story_cue() == AUDIO_CUE_NONE, "restoring the demon replayed its arrival");
    expect_cue_for_command("demon, move menhir", AUDIO_CUE_NONE);
    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/demon-paid.sav");
    expect_cue_for_command("demon, move menhir", AUDIO_CUE_MENHIR);

    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/dam-before.sav");
    expect_cue_for_command("turn bolt with knife", AUDIO_CUE_NONE);
    expect_cue_for_command("turn bolt with wrench", AUDIO_CUE_DAM);
    expect_cue_for_command("look", AUDIO_CUE_NONE);
    expect_cue_for_command("turn bolt with wrench", AUDIO_CUE_DAM);

    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/route-224-lit.sav");
    expect_cue_for_command("press blue button", AUDIO_CUE_LEAK);
    expect_cue_for_command("wait", AUDIO_CUE_NONE);

    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/menhir-unprepared.sav");
    expect_cue_for_command("say \"float\"", AUDIO_CUE_NONE);
    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/menhir-before-float.sav");
    expect_cue_for_command("say \"float\"", AUDIO_CUE_SPELL);

    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/troll-armed.sav");
    require(audio_take_story_cue() == AUDIO_CUE_NONE, "restoring the troll triggered a cue");
    require(current_audio_track() == AUDIO_ENCOUNTER, "the armed Troll lacks encounter music");
    expect_cue_for_command("kill troll with sword", AUDIO_CUE_TROLL_HIT);
    expect_cue_for_command("kill troll with sword", AUDIO_CUE_TROLL_HIT);
    require(current_audio_track() == AUDIO_CAVE, "the unconscious Troll kept encounter music");
    expect_cue_for_command("kill troll with sword", AUDIO_CUE_TROLL_DEFEAT);
    require(current_audio_track() == AUDIO_CAVE, "the defeated Troll kept encounter music");
    expect_cue_for_command("kill troll with sword", AUDIO_CUE_NONE);

    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/route-33-lit.sav");
    expect_cue_for_command("north", AUDIO_CUE_TROLL_ARRIVAL);
    expect_cue_for_command("look", AUDIO_CUE_NONE);

    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/cyclops-awake.sav");
    require(current_audio_track() == AUDIO_ENCOUNTER, "the awake Cyclops lacks encounter music");
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/cyclops-sleep.sav");
    require(current_audio_track() == AUDIO_CAVE, "the sleeping Cyclops kept encounter music");
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/cyclops-ran.sav");
    require(current_audio_track() == AUDIO_CAVE, "the absent Cyclops kept encounter music");
    expect_cue_for_command("up", AUDIO_CUE_THIEF_INJURY);
    require(current_audio_track() == AUDIO_ENCOUNTER, "the visible Thief lacks encounter music");
    expect_cue_for_command("give egg to thief", AUDIO_CUE_NONE);
    expect_cue_for_command("down", AUDIO_CUE_NONE);
    require(current_audio_track() == AUDIO_CAVE, "leaving the Thief kept encounter music");
    expect_cue_for_command("east", AUDIO_CUE_THIEF_ARRIVAL);

    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/balloon-inflated.sav");
    expect_cue_for_command("read label", AUDIO_CUE_PICKUP);
    expect_cue_for_command("drop label", AUDIO_CUE_BALLOON_LIFT);
    expect_cue_for_command("wait", AUDIO_CUE_NONE);
    expect_cue_for_command("land", AUDIO_CUE_BALLOON_LAND);
    expect_cue_for_command("look", AUDIO_CUE_NONE);

    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-finish/re-audit/route-212-lit.sav");
    expect_cue_for_command("sw", AUDIO_CUE_CAROUSEL);
    expect_cue_for_command("look", AUDIO_CUE_NONE);
    expect_cue_for_command("southeast", AUDIO_CUE_CAROUSEL);

    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/balloon-air.sav");
    bool wrecked = false;
    for (unsigned i = 0; i < 12 && !wrecked; i++) {
        send_command("wait"); finish_turn();
        AudioCue cue = audio_take_story_cue();
        require(cue == AUDIO_CUE_NONE || cue == AUDIO_CUE_WRECK,
                "ordinary balloon travel played an unexpected cue");
        wrecked = cue == AUDIO_CUE_WRECK;
    }
    require(wrecked, "uncontrolled balloon flight did not play the wreck cue");

    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/dragon-provoked.sav");
    expect_cue_for_command("south", AUDIO_CUE_DRAGON_PURSUIT);
    expect_cue_for_command("attack dragon with sword", AUDIO_CUE_NONE);
    expect_cue_for_command("south", AUDIO_CUE_NONE);

    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/dragon-following.sav");
    require(audio_take_story_cue() == AUDIO_CUE_NONE, "restoring the dragon triggered a cue");
    expect_cue_for_command("west", AUDIO_CUE_DRAGON);

    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/balloon-unlit.sav");
    require(audio_take_story_cue() == AUDIO_CUE_NONE, "restoring the balloon triggered a cue");
    expect_cue_for_command("burn newspaper with match", AUDIO_CUE_IGNITION);

    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/barrow-outside.sav");
    require(audio_take_story_cue() == AUDIO_CUE_NONE, "restoring outside the Barrow triggered a cue");
    expect_cue_for_command("enter barrow", AUDIO_CUE_VICTORY);
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/barrow-complete.sav");
    require(audio_take_story_cue() == AUDIO_CUE_NONE, "restoring a completed chapter replayed victory");

    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-finish/re-audit/route-125-lit.sav");
    expect_cue_for_command("apply repellent to me", AUDIO_CUE_REPELLENT);
    send_command("turn off lamp"); finish_turn();
    send_command("open secret door"); finish_turn();
    audio_take_story_cue();
    expect_cue_for_command("south", AUDIO_CUE_VICTORY);

    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-204-lit.sav");
    expect_cue_for_command("unlock bronze door with key", AUDIO_CUE_LATCH);
    send_command("open bronze door"); finish_turn();
    audio_take_story_cue();
    expect_cue_for_command("south", AUDIO_CUE_VICTORY);
    require(current_audio_track() == AUDIO_SILENCE, "the Treasury ending kept background music");
}

static void check_pause_restore_continues(void) {
    fixture = "pause restore";
    start_story(0, 7);
    send_command("south");
    finish_turn();
    unsigned room = here.room_object, moves = z_global(2);
    tap_button('t');
    expect_screen(PAUSE);
    select_row(2);
    tap_button('a');
    expect_screen(EXPLORE);
    require(text_has(response, "Game saved."), "pause menu did not save");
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

static void check_saved_route_destination(void) {
    fixture = "save and restore a marked map destination";
    start_story(0, 7);
    walk_to(2, 209);
    walk_to(1, 85);
    route_destination = 64;
    refresh_route_guidance();
    require(world_route_len == 2, "expected a two-step route back to West of House");
    open_pause_row(2);
    require(text_has(response, "Game saved."), "the save with a mark failed");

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
    route_destination = 209;
    refresh_route_guidance();
    restore_saved_game();
    finish_turn();
    require(!route_destination && !world_route_len, "an unmarked save kept the session's mark");

    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/hatch-open.sav");
    route_destination = 64;
    restore_saved_game();
    finish_turn();
    require(!route_destination && !world_route_len, "an older save kept an unsaved mark");
}

static void check_pause_restore_root_frame(void) {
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

static void check_hint_word_fingerprints(void) {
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

static void check_story_restart_resets_port_state(void) {
    fixture = "in-story restart";
    start_story(2, 15);
    unsigned start_room = here.room_object;
    world.visited[8] |= 1u; // A room that is not the Zork III start room.
    world_graph_record(&graph, 211, 0, 212);
    world.puzzle_map.valid = true;
    visual_state_observe(2, 160, "The pine wall swings open.", 26);
    require(visual_state_mirror_pine_open(), "pine door did not open during setup");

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
            graph.count == saved_edges && world.puzzle_map.valid && visual_state_mirror_pine_open() &&
            transcript_count == saved_turns, "restart probe changed live port state");
    send_command("y");
    finish_turn();
    require(io.restarted == story_restarted, "the production platform does not reset on restart");
    require(text_has(response, "Restarting."), "restart discarded the current response");

    require(here.room_object == start_room, "restart did not return to the start room");
    require(!room_seen(64), "restart kept an old visited room");
    require(graph.count == 0, "restart kept the trail");
    require(!world.puzzle_map.valid, "restart kept the puzzle map");
    require(!visual_state_mirror_pine_open(), "restart kept the mirror door state");
    require(transcript_count == 1, "restart kept the old transcript");

    require(write_progress(), "save after restart failed");
    memset(world.visited, 0, sizeof(world.visited));
    require(restore_progress(), "restore after restart failed");
    require(!room_seen(64), "restart save kept an old visited room");
}

static void check_content_clipping(void) {
    extern void visual_qa_draw_contents_at(int x, int y);
    extern void visual_qa_draw_boat_at(int x, int y);
    fixture = "content clipping";
    visual_qa_draw_contents_at(120, 255);
    visual_qa_draw_contents_at(-1, 80);
    visual_qa_draw_contents_at(240, 80);
    visual_qa_draw_contents_at(120, -1);
    visual_qa_draw_boat_at(120, 255);
    visual_qa_draw_boat_at(-1, 80);
    visual_qa_draw_boat_at(240, 80);
    visual_qa_draw_boat_at(120, -1);
}

static void set_fixture_parent(uint8_t *dynamic, unsigned object, unsigned parent) {
    unsigned table = ((unsigned)dynamic[10] << 8) | dynamic[11];
    dynamic[table + 62 + 9 * (object - 1) + 4] = parent;
}

static void relocate_fixture_item(unsigned item, unsigned destination) {
    unsigned source = z_parent(item);
    uint8_t *dynamic, *stack;
    z_scratch(&dynamic, &stack);
    ZResume state = z_resume();
    memcpy(dynamic, z_dynamic(), z_dynamic_size());
    memcpy(stack, z_stack_bytes(), state.sp * 2);
    uint8_t *objects = dynamic + ((unsigned)dynamic[10] << 8 | dynamic[11]) + 62;
    uint8_t *link = objects + 9 * (source - 1) + 6;
    while (*link && *link != item) link = objects + 9 * (*link - 1) + 5;
    require(*link == item, "fixture item was missing from its source room");
    uint8_t *entry = objects + 9 * (item - 1);
    uint8_t *first = objects + 9 * (destination - 1) + 6;
    *link = entry[5];
    entry[5] = *first;
    *first = item;
    set_fixture_parent(dynamic, item, destination);
    z_load(&state, dynamic, stack);
}

static void check_last_seen_map_items(void) {
    fixture = "last-seen items on the map";
    fixture_line = 0;
    start_story(0, 7);
    enum { WEST = 64, SOUTH = 209, BEHIND = 85 };
    open_map();
    render();
    unsigned west = world_node_index(WEST);
    require(west < world_count && !(world_nodes[west].flags & WORLD_NODE_ITEMS),
            "a closed mailbox or scenery revealed an item marker");
    tap_button('b'); tap_button('t');
    send_command("open mailbox"); finish_turn();
    unsigned leaflet = 0;
    for (unsigned i = 0; i < here.nearby.count; i++) {
        char name[Z_NAME_MAX];
        story_name(0, here.nearby.id[i], name);
        if (text_has(name, "leaflet")) leaflet = here.nearby.id[i];
    }
    require(leaflet && world.last_seen_item_room[leaflet] == WEST, "opening the mailbox did not record the leaflet");
    open_map();
    render();
    west = world_node_index(WEST);
    require(west < world_count && (world_nodes[west].flags & WORLD_NODE_ITEMS),
            "the observed leaflet did not put a bag on the map");
    tap_button('b'); tap_button('t');
    send_command("close mailbox"); finish_turn();
    require(!world.last_seen_item_room[leaflet], "a closed container kept its contents marked");
    send_command("open mailbox"); finish_turn();
    send_command("take leaflet"); finish_turn();
    require(!world.last_seen_item_room[leaflet], "taking the leaflet did not remove its map location");
    walk_to(2, SOUTH);
    send_command("drop leaflet"); finish_turn();
    require(world.last_seen_item_room[leaflet] == SOUTH, "dropping the leaflet did not mark its new location");
    walk_to(3, WEST);

    // Simulate the thief relocating an item while the player is elsewhere.
    relocate_fixture_item(leaflet, BEHIND);
    send_command("look"); finish_turn();
    require(world.last_seen_item_room[leaflet] == SOUTH, "an unseen relocation leaked its destination");
    require(write_progress(), "could not save the last-seen location");
    world.last_seen_item_room[leaflet] = 0;
    restore_saved_game(); finish_turn();
    require(world.last_seen_item_room[leaflet] == SOUTH, "Restore lost the saved item location");
    open_map();
    render();
    unsigned south = world_node_index(SOUTH), behind = world_node_index(BEHIND);
    require(south < world_count && behind < world_count && world_nodes[behind].frontier &&
            (world_nodes[south].flags & WORLD_NODE_ITEMS) && !(world_nodes[behind].flags & WORLD_NODE_ITEMS),
            "the Map revealed an item's new location before discovery");
    tap_button('b'); tap_button('t');
    walk_to(2, SOUTH);
    require(!world.last_seen_item_room[leaflet], "returning to the empty room left its last-seen marker");
    walk_to(1, BEHIND);
    require(world.last_seen_item_room[leaflet] == BEHIND, "finding the relocated item did not mark its new room");
    puts("Last-seen item map markers passed.");
}

static void check_crowded_contents(void) {
    static Color before[SCREEN_H][SCREEN_W];
    static const struct {
        unsigned room, container, slots, left, top, right, bottom;
    } cases[] = {
        {75, 197, 40, 154, 18, 204, 44},
        {40, 208, 18, 89, 68, 151, 90},
    };
    fixture = "crowded trophy case and boat";
    for (unsigned i = 0; i < sizeof(cases) / sizeof(*cases); i++) {
        start_story(0, 7);
        unsigned room = cases[i].room, container = cases[i].container, slots = cases[i].slots;
        uint8_t *dynamic, *stack;
        z_scratch(&dynamic, &stack);
        memcpy(dynamic, z_dynamic(), z_dynamic_size());
        ZResume state = z_resume();
        memcpy(stack, z_stack_bytes(), state.sp * 2);
        set_fixture_parent(dynamic, container, room);
        if (container == 208) set_fixture_parent(dynamic, chapters[0].player, container);
        set_fixture_parent(dynamic, 91, container);
        z_load(&state, dynamic, stack);
        const Color *art = story_scene(0, "West of House");
        Targets targets = {.id = {container}, .count = slots};
        // Repeat a real drawable item to exercise layout independently of game inventory limits.
        for (unsigned j = 1; j <= slots + 1; j++) targets.id[j] = 91;
        fill(0, 0, SCREEN_W, SCREEN_H, UI_BLACK);
        draw_room_details(0, room, art, &targets, 0);
        for (int y = 0; y < SCREEN_H; y++)
            for (int x = 0; x < SCREEN_W; x++) before[y][x] = visual_qa_pixel(x, y);
        targets.count++;
        fill(0, 0, SCREEN_W, SCREEN_H, UI_BLACK);
        draw_room_details(0, room, art, &targets, 0);
        bool last_slot_drawn = false;
        for (unsigned y = 0; y < SCREEN_H; y++)
            for (unsigned x = 0; x < SCREEN_W; x++) {
                if (before[y][x] == visual_qa_pixel(x, y)) continue;
                require(x >= cases[i].left && x < cases[i].right &&
                        y >= cases[i].top && y < cases[i].bottom, "last slot escaped its container");
                last_slot_drawn = true;
            }
        require(last_slot_drawn, "last supported slot drew no pixels");
        for (int y = 0; y < SCREEN_H; y++)
            for (int x = 0; x < SCREEN_W; x++) before[y][x] = visual_qa_pixel(x, y);
        targets.count++;
        fill(0, 0, SCREEN_W, SCREEN_H, UI_BLACK);
        draw_room_details(0, room, art, &targets, 0);
        for (int y = 0; y < SCREEN_H; y++)
            for (int x = 0; x < SCREEN_W; x++)
                require(before[y][x] == visual_qa_pixel(x, y), "overflow slot changed the screen");
    }
}

static void open_pause_row(unsigned row) {
    if (nav.screen != PAUSE) tap_button('t');
    expect_screen(PAUSE);
    select_row(row);
    tap_button('a');
}

static void check_carrying_capacity_setting(void) {
    fixture = "carrying capacity";
    static const unsigned load_globals[] = {70, 67, 83};
    save_write_difficulty(SRAM, 0);
    for (unsigned game = 0; game < CHAPTERS; game++) {
        start_story(game, 7);
        require(story_carrying_capacity(game) == 95, "standard carrying limit was not applied");
        if (game == 0) {
            send_command("open mailbox");
            finish_turn();
        }
        // Set a small story allowance so the same pickup crosses the
        // standard threshold in each chapter's opening room.
        unsigned address = (z_original()[12] << 8 | z_original()[13]) + 2 * load_globals[game];
        uint8_t *dynamic, *stack;
        z_scratch(&dynamic, &stack);
        ZResume state = z_resume();
        memcpy(dynamic, z_dynamic(), z_dynamic_size());
        memcpy(stack, z_stack_bytes(), state.sp * 2);
        dynamic[address] = 0;
        dynamic[address + 1] = 5;
        z_load(&state, dynamic, stack);
        const char *pickup = game == 0 ? "take leaflet" : "take lamp";
        send_command(pickup);
        finish_turn();
        require(text_has(response, "Your load is too heavy") && !story_carried_weight(game),
                "standard capacity did not refuse the pickup");
        require(write_progress(), "could not save before applying the capacity preference");

        unsigned moves = z_global(2);
        open_pause_row(PAUSE_DIFFICULTY_ROW);
        expect_screen(DIFFICULTY_SETTINGS);
        tap_button('a');
        require(save_read_difficulty(SRAM) == DIFFICULTY_CAPACITY && z_global(2) == moves &&
                z_global(load_globals[game]) == 5 && story_carrying_capacity(game) == 25,
                "increased capacity changed the story allowance or used a turn");
        tap_button('t');
        send_command(pickup);
        finish_turn();
        require(text_has(response, "Taken.") && story_carried_weight(game) > 0,
                "increased capacity did not allow the pickup");
        open_pause_row(PAUSE_DIFFICULTY_ROW);
        tap_button('a');
        tap_button('t');
        tap_button('s');
        expect_screen(BAG);
        render();
        char load[24];
        snprintf(load, sizeof(load), "Load %u/0", story_carried_weight(game));
        require(frame_has_label(209 - label_width(load), TEXT_Y + 3, load, UI_WARNING),
                "the Bag did not warn about the over-capacity load");
        tap_button('b');
        open_pause_row(PAUSE_DIFFICULTY_ROW);
        tap_button('a');
        tap_button('t');
        restore_saved_game();
        finish_turn();
        require(story_carrying_capacity(game) == 25 && !story_carried_weight(game),
                "restoring a standard save discarded the capacity preference");
        start_story(game, 7);
        require(story_carrying_capacity(game) == 120,
                "starting another game discarded the capacity preference");
        send_command("restart");
        finish_turn();
        send_command("yes");
        finish_turn();
        require(story_carrying_capacity(game) == 120,
                "the story restart discarded the capacity preference");
        open_pause_row(PAUSE_DIFFICULTY_ROW);
        expect_screen(DIFFICULTY_SETTINGS);
        tap_button('a');
        require(!save_read_difficulty(SRAM) && story_carrying_capacity(game) == 95,
                "switching back did not restore standard capacity");
    }
    puts("Carrying capacity settings and pickups passed for all three chapters.");
}

static void check_header_compass_triangles(void) {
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

static void check_typed_travel_forms(void) {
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

static void check_compass_aliases(void) {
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
    GraphEdge legacy_alias = {85, 0, 137};
    require(map_edge_direction(&legacy_alias) == 7, "a saved North alias did not draw as Northwest");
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

static void check_lake_return_paths(void) {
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

static void check_default_route_guidance(void) {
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
    require(list_count() == DIFFICULTY_COUNT && DIFFICULTY_COUNT == 8, "Difficulty did not show all eight options");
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
    SRAM[SRAM_SIZE - 2] |= 1 << 5; // A preference byte written with the old Route guidance checkbox.
    require(save_read_difficulty(SRAM) == DIFFICULTY_ALL,
            "the old route preference invalidated the remaining difficulty options");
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

static unsigned lantern_first_warning(unsigned game, unsigned options) {
    save_write_difficulty(SRAM, options);
    start_story(game, 7);
    if (game == 0) {
        walk_to(2, 209);
        walk_to(1, 85);
        send_command("open window"); finish_turn();
        send_command("enter window"); finish_turn();
        walk_to(3, 75);
    }
    send_command("take lamp"); finish_turn();
    send_command("turn on lamp"); finish_turn();
    for (unsigned i = 0; i < 160; i++) {
        send_command("wait"); finish_turn();
        if (text_has(response, "lamp appears a bit dimmer")) return z_global(2);
    }
    fail("the lamp's first warning never appeared");
}

static void check_longer_lantern_life(void) {
    fixture = "longer lantern life";
    for (unsigned game = 0; game < CHAPTERS; game++) {
        unsigned standard = lantern_first_warning(game, 0);
        unsigned longer = lantern_first_warning(game, DIFFICULTY_LIGHT);
        require(longer >= standard + 190, "the brass lantern did not last longer");
    }
    save_write_difficulty(SRAM, 0);
    z_set_difficulty(0);
}

static void check_pause_from_room_menus(void) {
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

static void check_interaction_consistency(void) {
    fixture = "shared interaction rules";
    fixture_line = 0;
    start_story(0, 7);
    unsigned room = here.room_object, turn = z_global(2), score = z_global(1);

    // Start resumes the game from every screen opened from the pause menu.
    static const struct { unsigned row; Screen screen; } subscreens[] = {
        {1, STORY_LOG}, {4, MAP}, {5, TEXT_REVIEW}, {7, CONTROLS},
        {PAUSE_AUDIO_ROW, AUDIO_SETTINGS}, {PAUSE_HINTS_ROW, HINT_HOME},
    };
    for (unsigned i = 0; i < sizeof(subscreens) / sizeof(subscreens[0]); i++) {
        open_pause_row(subscreens[i].row);
        expect_screen(subscreens[i].screen);
        render();
        tap_button('t');
        require(nav.screen == EXPLORE, "Start did not resume the game from a pause screen");
    }
    open_pause_row(PAUSE_HINTS_ROW);
    select_row(ALL_HINTS);
    tap_button('a');
    expect_screen(HINT_BROWSER);
    require(hint_browser_count() > HINT_BROWSER_ROWS, "the guide fits on one hint page");
    render();
    require(footer_has("Page", UI_PAPER), "a long hint list did not show L/R Page");
    tap_button('r');
    require(nav.selected == HINT_BROWSER_ROWS, "R did not page the hint list");
    tap_button('l');
    require(nav.selected == 0, "L did not page back through the hint list");
    tap_button('t');
    require(nav.screen == EXPLORE, "Start did not resume from the hint browser");

    // Disabled pause rows stay visible, but the cursor skips them.
    tap_button('t');
    expect_screen(PAUSE);
    pause_has_save = false;
    require(!pause_option_enabled(3), "Restore game was enabled without a save");
    tap_button('d');
    require(nav.selected != 3, "the cursor landed on Restore game without a save");
    tap_button('t');
    require(nav.screen == EXPLORE && here.room_object == room && z_global(2) == turn && z_global(1) == score,
            "resuming from pause screens changed the story");

    // Room actions divides its free options from the commands that take a turn.
    open_room_actions();
    select_row(ROOM_ACTION_FIRST_TURN);
    render();
    unsigned first = view_start(list_count());
    require(first < ROOM_ACTION_FIRST_TURN, "the divider row scrolled out of view");
    for (int x = 14; x < 226; x++)
        require(visual_qa_pixel(x, TEXT_Y + 13 + (int)(ROOM_ACTION_FIRST_TURN - first) * 10) == UI_LINE ||
                visual_qa_pixel(x, TEXT_Y + 13 + (int)(ROOM_ACTION_FIRST_TURN - first) * 10) == UI_GOLD,
                "Room actions did not divide menus from commands");
    require(footer_has("Page", UI_PAPER), "a long drawer list did not show L/R Page");

    // The word picker: Select clears the last word, B goes back, and long lists show L/R Page.
    select_row(2);
    tap_button('a');
    expect_screen(LETTERS);
    tap_button('a');
    expect_screen(WORDS);
    require(speech.word_count > WORD_PAGE, "the A words fit on one page");
    render();
    require(footer_has("Page", UI_PAPER) && footer_has("Delete", UI_DIM),
            "the word list footer did not show Page and a dimmed Delete");
    tap_button('a');
    expect_screen(LETTERS);
    require(speech.spoken_count == 1, "A did not add a word");
    tap_button('s');
    require(speech.spoken_count == 0 && nav.screen == LETTERS, "Select did not clear the last word");
    tap_button('b');
    expect_screen(ROOM_ACTIONS);
    tap_button('b');
    expect_screen(EXPLORE);

    // A chapter without a save never puts the cursor on Continue.
    unsigned saved_chapter = here.chapter;
    for (here.chapter = 0; here.chapter < CHAPTERS && save_exists(qa_sram, here.chapter); here.chapter++) {}
    if (here.chapter < CHAPTERS) {
        nav.screen = LAUNCHER;
        update(KEY_A);
        expect_screen(SLOT);
        require(nav.selected == 1, "a chapter without a save did not start on New game");
        update(KEY_UP);
        require(nav.selected == 1, "the cursor landed on Continue without a save");
        update(KEY_DOWN);
        require(nav.selected == 1, "the cursor landed on Continue without a save");
    }
    here.chapter = saved_chapter;
    puts("Shared interaction rules passed: Start resumes, disabled rows skip, Select clears, lists page.");
}

static void check_layout_pixels(void) {
    fixture = "Pause drawer pixels";
    fixture_line = 0;
    start_story(0, 7);
    tap_button('t');
    expect_screen(PAUSE);
    for (unsigned tab = 0; tab < PAUSE_TAB_COUNT; tab++) {
        unsigned last = pause_counts[tab] - 2;
        select_row(pause_rows[tab][0]);
        render();
        require(visual_qa_pixel(0, TEXT_Y) == UI_LINE &&
                visual_qa_pixel(110, 109) == UI_CURSOR_FILL &&
                visual_qa_pixel(110, 118) == UI_CURSOR_FILL &&
                visual_qa_pixel(110, 119) == UI_INK,
                "Pause did not match the Paths drawer top and ten-pixel highlight");
        select_row(pause_rows[tab][last]);
        render();
        require(visual_qa_pixel(110, 109 + last / 2 * 10) == UI_CURSOR_FILL &&
                footer_has("Resume", UI_PAPER) && !footer_overflowed,
                "the compact Pause rows did not fit above the footer");
    }

    fixture = "controls and hint footer pixels";
    nav.screen = CONTROLS;
    controls_tab = 0;
    render();
    require(frame_has_label(70, 109, "Pause the game", UI_PAPER),
            "last controls row was clipped");
    require(footer_has("Back", UI_PAPER) && footer_has("Tabs", UI_PAPER),
            "controls text displaced the footer");

    static const char *const clues[] = {"First clue.",
        ("First line.\nSecond line.\nThird line.\nFourth line.\nFifth line.\n"
         "Sixth line.\nSeventh line.\nEighth line.\nNinth line."), "Third clue."};
    static const HintEntry topic = {.title = "Long clue", .clues = clues, .count = 3};
    hint_topic = &topic;
    hint_context_label = NULL;
    hint_step = 2;
    hint_offset = next_hint_page(clues[1], 0);
    require(hint_offset > 0, "test clue did not paginate");
    for (unsigned next = next_hint_page(clues[1], hint_offset); next != hint_offset;
         next = next_hint_page(clues[1], hint_offset))
        hint_offset = next;
    nav.screen = HINTS;
    render();
    require(footer_has("Text", UI_PAPER) && footer_has("Prev", UI_PAPER) &&
            footer_has("Next hint", UI_PAPER) && footer_has("Back", UI_PAPER),
            "a hint footer label was clipped or overpainted");
    hint_topic = NULL;
}

static void check_jewel_cage_pixels(void) {
    fixture = "jewel cage layers";
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-16-lit.sav");
    require(here.room_object == ZORK3_JEWEL_947, "wrong jewel room checkpoint");
    const Color *art = story_scene(2, here.room_name);
    Targets jewels = {.id = {61, 111, 174, 180}, .count = 4};
    scene_rows(ART_Y, art + 10 * SCREEN_W, ART_HEIGHT);
    draw_room_details(2, here.room_object, art, &jewels, 0);
    bool visible_jewel = false;
    for (int y = 61; y <= 71; y++)
        for (int x = 91; x <= 124; x++) {
            Color original = art[(y - 5) * SCREEN_W + x];
            Color actual = visual_qa_pixel(x, y);
            if ((x >= 98 && x <= 100) || (x >= 111 && x <= 113) || x >= 122)
                require(actual == original, "jewel painted over a foreground cage bar");
            else if (actual != original) visible_jewel = true;
        }
    require(visible_jewel, "cage test showed no jewel pixels");
}

static void check_verified_primary_menu(void) {
    fixture = "verified primary menu";
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/route-75-lit.sav");
    pick_object(100);
    require(nav.screen == VERBS && !menu_filter_running && !story_menu_filter_active(),
            "verified wooden door menu started a probe");
    require(action_count == 6 && action_list[5].kind == SHOW_CATEGORIES,
            "verified wooden door menu did not include all rows");

    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-finish/re-audit/route-16-lit.sav");
    char reply[256];
    unsigned parent = 0;
    require(z_probe_with_room_and_parent("take table", reply, sizeof(reply), 20000, 178, NULL, &parent) &&
            parent == 16, "Gazebo table changed parent after Take");
    pick_object(178);
    require(nav.screen == VERBS && !menu_filter_running && !story_menu_filter_active(),
            "fixed Gazebo table started an unnecessary probe");
    require(action_count == 4 && action_list[3].kind == SHOW_CATEGORIES,
            "Gazebo table did not keep its four verified rows");
    back_out();
}

extern void visual_qa_menu_timer_set_ticks_per_poll(uint16_t ticks);

static unsigned prepare_every_menu(void) {
    unsigned batches = 0;
    menu_prefill_before_input(KEY_B);
    for (; !menu_prefill_finished && batches < 20000; batches++) {
        prefill_menus();
        require(!z_probe_menu_is_live() && z_probe_menu_state_is_base(),
                "preparing a menu left speculative story state");
        require(nav.screen == EXPLORE && !primary_menu_refresh_needed, "preparing a menu changed the screen state");
    }
    require(menu_prefill_finished && !menu_prefill && !story_menu_filter_active(),
            "menus did not finish preparing");
    return batches;
}

// Menus worked out while the player reads must match the ones worked out on
// demand, leave the story untouched, and never outlive a command.
static void check_prepared_menus(void) {
    fixture = "prepared menus";
    static const struct { unsigned game; const char *save; } rooms[] = {
        {0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/route-75-lit.sav"},
        {0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/route-82-lit.sav"},
        {1, "qa/mgba-room-gallery/route-data/zork-ii-finish/re-audit/route-16-lit.sav"},
        {2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-36-lit.sav"},
        {2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-173-lit.sav"},
    };
    static uint8_t before[Z_DYNAMIC_MAX];
    unsigned compared = 0;
    for (unsigned r = 0; r < sizeof rooms / sizeof *rooms; r++) {
        restore_checkpoint(rooms[r].game, rooms[r].save);
        nav.screen = EXPLORE;
        focus = 0;
        invalidate_primary_menu_cache();
        for (unsigned i = 0; i < MENU_PREFILL_DELAY; i++)
            require(!prefill_menus(), "menus did not wait for a pause");
        memcpy(before, z_dynamic(), z_dynamic_size());
        ZResume state = z_resume();
        prepare_every_menu();
        ZResume after = z_resume();
        require(!memcmp(before, z_dynamic(), z_dynamic_size()) && state.pc == after.pc &&
                state.sp == after.sp && state.random == after.random,
                "preparing menus changed the story");
        for (unsigned i = 0; i < here.nearby.count + carried.count; i++) {
            unsigned object = i < here.nearby.count ? here.nearby.id[i] : carried.id[i - here.nearby.count];
            PrimaryMenuCache *entry = cached_primary_menu(object, object_is_carried(object));
            if (!entry) continue;
            PrimaryMenuCache prepared = *entry;
            invalidate_primary_menu_cache();
            pick_object(object);
            for (unsigned n = 0; menu_filter_running && n < 2048; n++) step_primary_menu_filter();
            require(prepared.count == action_count, "a prepared menu has a different length");
            for (unsigned row = 0; row < action_count; row++)
                require(action_equal(prepared.actions[row], action_list[row]),
                        "a prepared menu has different actions");
            compared++;
            nav.screen = EXPLORE;
            invalidate_primary_menu_cache();
            prepare_every_menu();
        }
    }
    require(compared >= 12, "too few prepared menus were compared");

    // Opening the prepared object shows its finished menu at once.
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-173-lit.sav");
    nav.screen = EXPLORE;
    invalidate_primary_menu_cache();
    for (focus = 0; focus < here.nearby.count && skip_menu_prefill(here.nearby.id[focus]); focus++) {}
    require(focus < here.nearby.count, "room has no menu to prepare");
    unsigned object = here.nearby.id[focus];
    prepare_every_menu();
    menu_prefill_before_input(KEY_A);
    explore_pressed(KEY_A);
    require(nav.screen == VERBS && action_object == object && !menu_filter_running,
            "a prepared menu was checked again");
    back_out();

    // A half-finished check carries on when its menu opens.
    invalidate_primary_menu_cache();
    visual_qa_menu_timer_set_ticks_per_poll(MENU_PREFILL_BUDGET_TICKS);
    for (unsigned i = 0; i < MENU_PREFILL_DELAY + 6; i++) prefill_menus();
    require(menu_prefill && menu_filter_key.id == object, "the highlighted object was not prepared first");
    unsigned probes = story_menu_probes_used();
    require(probes != 0, "preparing a menu had not started probing");
    menu_prefill_before_input(KEY_A);
    explore_pressed(KEY_A);
    require(menu_filter_running && !menu_prefill && story_menu_probes_used() == probes,
            "opening a half-prepared menu started again");
    visual_qa_menu_timer_set_ticks_per_poll(0);
    back_out();

    // Any other press drops it, and a command retires every prepared menu.
    menu_prefill_before_input(KEY_B);
    visual_qa_menu_timer_set_ticks_per_poll(MENU_PREFILL_BUDGET_TICKS);
    for (unsigned i = 0; i < MENU_PREFILL_DELAY + 6; i++) prefill_menus();
    require(menu_prefill, "menu preparation did not restart");
    menu_prefill_before_input(KEY_START);
    require(!menu_prefill && !story_menu_filter_active() && z_probe_menu_state_is_base(),
            "another button did not stop menu preparation");
    visual_qa_menu_timer_set_ticks_per_poll(0);
    prepare_every_menu();
    require(cached_primary_menu(object, object_is_carried(object)), "menu was not prepared");
    send_command("wait");
    require(!cached_primary_menu(object, object_is_carried(object)), "a command kept an old menu");
    require(!prefill_menus(), "menus were prepared during a turn");
    finish_turn();
}

static void check_filter_finishes_while_picker_open(void) {
    fixture = "filter under picker";
    start_story(0, 7);
    send_command("open mailbox");
    finish_turn();
    send_command("take leaflet");
    finish_turn();
    pick_object(76);
    require(nav.screen == VERBS && menu_filter_running, "leaflet menu did not start filtering");
    unsigned early_count = action_count, put_in = action_count;
    for (unsigned i = 0; i < action_count; i++)
        if (action_list[i].name && text_equal(action_list[i].name, "Put in...")) put_in = i;
    require(put_in < action_count, "Put in... was not offered");
    nav.selected = put_in;
    handle_verb();
    require(nav.screen == SECOND_OBJECT, "Put in... did not open the picker");
    if (!menu_filter_armed) step_primary_menu_filter();
    // Two equal slices should exhaust the frame budget. Reading the timer
    // must not stop it after the first slice, and stopping freezes it.
    visual_qa_menu_timer_set_ticks_per_poll(MENU_FILTER_BUDGET_TICKS / 2);
    step_primary_menu_filter();
    require(menu_filter_running && story_menu_filter_active(), "budgeted batch did not yield");
    require(menu_budget_timer_read() == MENU_FILTER_BUDGET_TICKS, "batch timer did not accumulate and stop");
    require(!z_probe_menu_is_live() && z_probe_menu_state_is_base(), "budget yield leaked probe state");
    visual_qa_menu_timer_set_ticks_per_poll(0);
    unsigned frames = 0;
    for (; menu_filter_running && story_menu_filter_active() && frames < 2048; frames++) {
        step_primary_menu_filter();
        require(!z_probe_menu_is_live(), "leaflet filter left live probe state");
        require(z_probe_menu_state_is_base(), "leaflet filter left speculative story state");
        render();
        require(z_probe_menu_state_is_base(), "render exposed speculative story state");
    }
    require(frames < 32, "primary filter processed only one step per frame");
    require(!menu_filter_running && !story_menu_filter_active(), "filter did not finish under the picker");
    back_out();
    require(nav.screen == VERBS, "picker did not return to the action menu");
    require(action_count > early_count, "returned menu kept the early progressive list");
    require(action_count == 8, "returned menu is not the full filtered list");
    bool light = false;
    unsigned put_in_final = action_count;
    for (unsigned i = 0; i < action_count; i++) {
        if (action_list[i].name && text_equal(action_list[i].name, "Light")) light = true;
        if (action_list[i].name && text_equal(action_list[i].name, "Put in...")) put_in_final = i;
    }
    require(light, "returned menu is missing an action the filter accepted");
    require(put_in_final < action_count && nav.selected == put_in_final,
            "returned menu lost the selected action row");
}

static void check_vertical_route_capacity(void) {
    extern unsigned visual_qa_vertical_routes(unsigned chapter, unsigned id, unsigned count);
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

static void award_command(const char *command) {
    send_command(command);
    require(status.busy, "award replay did not submit a command");
    finish_turn();
}

// Submits a button route's recorded commands as text, stopping before the
// `occurrence`th (1-based) use of `stop`.
static void replay_route_commands(unsigned game, const char *route, unsigned seed, const char *stop,
                                  unsigned occurrence) {
    fixture = route;
    fixture_line = 0;
    memset(award_ledger, 0, sizeof award_ledger); // Start from no awards, as run_route does.
    start_story(game, seed);
    FILE *file = fopen(route, "r");
    require(file != NULL, "could not open button fixture");
    char line[512];
    while (fgets(line, sizeof line, file)) {
        fixture_line++;
        if (line[0] == '#' || line[0] == '\n') continue;
        char *command = line;
        for (unsigned tabs = 0; tabs < 3 && command; tabs++) {
            command = strchr(command, '\t');
            if (command) command++;
        }
        require(command != NULL, "malformed button fixture line");
        command[strcspn(command, "\r\n")] = 0;
        if (!strcmp(command, stop) && !--occurrence) break;
        award_command(command);
    }
    fclose(file);
}

// Suggestions for the room the player is standing in come first, ahead of
// earlier puzzles elsewhere that are still open.
static void check_next_steps_room_first(void) {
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
    open_hint_home();
    require(open_next_steps(), "Next steps was not available with open suggestions");
    require(nav.selected == 0, "Next steps did not start on its first suggestion");
    render();
    require(footer_key_color(KEY_A, UI_GOLD), "Select was dimmed for a suggestion with a guide question");
    tap_button('a');
    expect_screen(HINTS);
    require(hint_topic && !strcmp(hint_topic->title, "How is the control panel operated?") && !hint_step,
            "Select did not open the suggestion's guide question");
    render();
    require(frame_has_label(12, 4, "Next steps", UI_PAPER), "the linked hint did not keep the Next steps header");
    tap_button('a');
    require(hint_step == 1, "the linked question did not reveal its first clue");
    tap_button('b');
    expect_screen(NEXT_STEPS);
    require(nav.selected == 0, "Back from the hint did not return to the same suggestion");

    tap_button('b');
    expect_screen(HINT_HOME);
    require(nav.selected == NEXT_STEP_HINTS, "Back from Next steps lost its row");
    close_hint_home();
    require(z_global(2) == turn, "browsing Next steps used a turn");

    award_command("turn bolt with wrench");
    count = story_next_steps(steps);
    for (unsigned i = 0; i < count; i++)
        require(strcmp(steps[i].text, dam), "opening the gates left its suggestion");

    // Back in the Living Room with treasures, the trophy case suggestion leads
    // and has no guide question, so A stays dimmed and does nothing.
    replay_route_commands(0, "tests/fixtures/zork1-button-route.tsv", 7, "put trunk of jewels in trophy case", 1);
    count = story_next_steps(steps);
    require(count >= 2 && !next_step_topic(&steps[0]) && next_step_topic(&steps[1]),
            "the Living Room did not lead with its unlinked trophy case suggestion");
    open_hint_home();
    require(open_next_steps(), "Next steps was not available in the Living Room");
    render();
    require(footer_key_color(KEY_A, UI_DIM), "Select was not dimmed for a suggestion without a guide question");
    tap_button('a');
    expect_screen(NEXT_STEPS);
    tap_button('d');
    render();
    require(nav.selected == 1 && footer_key_color(KEY_A, UI_GOLD), "Select did not light up for a linked suggestion");
    tap_button('b');
    close_hint_home();
    puts("Next steps listed the current room first, opened linked hints, and cleared the dam suggestion once solved.");
}

// The Bag shows how much light the lantern and candles have left and how many
// matches remain. Fresh stories must match the meter's full amounts, and the
// drawn bars must track the story's clocks.
static Color light_segment(unsigned row, unsigned segment) {
    int y = TEXT_Y + 15 + (int)(row - view_start(list_count())) * DRAWER_ROW_HEIGHT;
    return visual_qa_pixel(LIGHT_METER_RIGHT - LIGHT_METER_SEGMENTS * 4 + 2 + (int)segment * 4, y + 3);
}

static unsigned bag_row(unsigned id) {
    for (unsigned i = 0; i < carried.count; i++)
        if (carried.id[i] == id) return i;
    fail("the light source is not in the Bag");
    return 0;
}

static void check_light_meters(void) {
    fixture = "Bag light meters";
    fixture_line = 0;
    for (unsigned game = 0; game < 3; game++) {
        start_story(game, 7);
        require(z_lantern_turns_remaining() == chapter_rules[game].lantern_turns, "a fresh lantern did not start full");
        require(z_matches_remaining() == (game < 2 ? 5u : 0u), "a fresh matchbook did not hold five matches");
        require(z_candle_turns_remaining() == (game ? 0u : (unsigned)ZORK1_CANDLE_TURNS),
                "fresh candles did not start full");
    }
    require(light_meter_segments(0, 385) == 0 && light_meter_segments(1, 385) == 1 &&
            light_meter_segments(385, 385) == 5 && light_meter_segments(154, 385) == 2 &&
            light_meter_segments(155, 385) == 3, "light meter segments did not round up");

    // At the Entrance to Hades the candles burn, the lantern is off, and one match is used.
    replay_route_commands(0, "tests/fixtures/zork1-button-route.tsv", 7, "read black book", 2);
    unsigned lantern = z_lantern_turns_remaining(), candles = z_candle_turns_remaining();
    require(lantern && lantern < 385 && candles && candles < 75 && z_matches_remaining() == 4,
            "the route did not burn the lantern, candles, and a match");
    tap_button('s');
    expect_screen(BAG);
    unsigned row = bag_row(ZORK1_CANDLES);
    while (nav.selected != row) tap_button('d');
    render();
    for (unsigned i = 0; i < LIGHT_METER_SEGMENTS; i++)
        require(light_segment(row, i) == (i < light_meter_segments(candles, 75) ? UI_GOLD : UI_LINE),
                "the burning candles did not show a gold meter");
    row = bag_row(chapter_rules[0].lantern);
    while (nav.selected != row) tap_button('d');
    render();
    unsigned filled = light_meter_segments(lantern, 385);
    require(filled > 0 && filled < LIGHT_METER_SEGMENTS, "the lantern meter was not partly full");
    for (unsigned i = 0; i < LIGHT_METER_SEGMENTS; i++)
        require(light_segment(row, i) == (i < filled ? UI_PAPER : UI_LINE), "the unlit lantern meter was wrong");
    row = bag_row(chapter_rules[0].matchbook);
    while (nav.selected != row) tap_button('d');
    render();
    int y = TEXT_Y + 15 + (int)(row - view_start(list_count())) * DRAWER_ROW_HEIGHT;
    require(frame_has_label(LIGHT_METER_RIGHT - label_width("4 left"), y, "4 left", UI_DIM),
            "the matchbook did not show its remaining matches");
    tap_button('b');
    puts("Bag light meters passed full amounts, burning and unlit bars, and the match count.");
}

// Longer-lasting light slows the candle and match clocks the same way it slows
// the lantern's.
static unsigned zork1_match_turns(unsigned options) {
    save_write_difficulty(SRAM, options);
    replay_route_commands(0, "tests/fixtures/zork1-button-route.tsv", 7, "read black book", 2);
    award_command("light match");
    require(z_attr(chapter_rules[0].matchbook, ATTR_LIT), "the match did not light");
    for (unsigned turns = 1; turns < 20; turns++) {
        award_command("look");
        if (!z_attr(chapter_rules[0].matchbook, ATTR_LIT)) return turns;
    }
    fail("the match never went out");
}

static unsigned zork1_candle_burn(unsigned options) {
    save_write_difficulty(SRAM, options);
    replay_route_commands(0, "tests/fixtures/zork1-button-route.tsv", 7, "read black book", 2);
    unsigned before = z_candle_turns_remaining();
    for (unsigned i = 0; i < 20; i++) award_command("wait"); // Each wait passes three turns.
    return before - z_candle_turns_remaining();
}

static void check_longer_light_sources(void) {
    fixture = "longer-lasting candles and matches";
    unsigned standard = zork1_candle_burn(0), longer = zork1_candle_burn(DIFFICULTY_LIGHT);
    require(standard >= 50 && longer * 2 + 2 >= standard && longer * 2 <= standard + 2,
            "the candles did not burn at half speed");
    standard = zork1_match_turns(0);
    longer = zork1_match_turns(DIFFICULTY_LIGHT);
    require(longer > standard, "the match did not burn longer");
    save_write_difficulty(SRAM, 0);
    printf("Longer-lasting light passed candles at half speed and a match lasting %u turns instead of %u.\n",
           longer, standard);
}

// The thief wanders the caves and pockets junk left in rooms you have seen.
// Leave the lantern in the Strange Passage and wait in the Living Room, which
// he never enters.
static unsigned thief_turns_to_take_lantern(unsigned options, unsigned limit, bool *visited) {
    enum { THIEF = 164, STRANGE_PASSAGE = 117 };
    save_write_difficulty(SRAM, options);
    replay_route_commands(0, "tests/fixtures/zork1-button-route.tsv", 7,
                          "put leather bag of coins in trophy case", 1);
    award_command("west");
    require(here.room_object == STRANGE_PASSAGE, "the route did not reach the Strange Passage");
    award_command("drop brass lantern");
    award_command("east");
    for (unsigned turn = 1; turn <= limit; turn++) {
        award_command("wait");
        if (z_parent(THIEF) == STRANGE_PASSAGE) *visited = true;
        if (z_parent(chapter_rules[0].lantern) != STRANGE_PASSAGE) return turn;
    }
    return 0;
}

static void check_gentler_thief(void) {
    fixture = "gentler thief";
    bool visited = false;
    unsigned taken = thief_turns_to_take_lantern(0, 3000, &visited);
    require(taken && z_parent(chapter_rules[0].lantern) == 164, "the thief never took the lantern");
    visited = false;
    require(!thief_turns_to_take_lantern(DIFFICULTY_THIEF, 3000, &visited) && visited,
            "the gentler thief took the lantern or never passed by it");
    save_write_difficulty(SRAM, 0);
    printf("Gentler thief passed: the lantern stayed put (taken after %u turns without it).\n", taken);
}

// Dying normally strews your belongings around the map. With the option on,
// you keep them, including through a Zork I spirit's resurrection.
static bool carried_after_death(unsigned game, unsigned options) {
    static const uint8_t players[] = {44, 40, 35};
    save_write_difficulty(SRAM, options);
    if (game == 0) {
        replay_route_commands(0, "tests/fixtures/zork1-button-route.tsv", 7, "read black book", 1);
        static const char *const die[] = {"down", "turn off brass lantern", "north", "north", "north"};
        for (unsigned i = 0; i < sizeof die / sizeof *die; i++) award_command(die[i]);
        require(z_zork1_player_is_ghost(), "the grue did not leave the player a spirit");
    } else {
        start_story(game, 7);
        award_command("take lamp");
        static const char *const walk[] = {"north", "south", "east", "west", "up", "down"};
        bool died = false;
        for (unsigned i = 0; i < 400 && !died; i++) {
            if (i == 2) award_command("turn off lamp");
            send_command(walk[i % 6]);
            finish_turn();
            died = text_has(response, "You have died");
        }
        require(died, "wandering in the dark never ended in death");
    }
    return z_parent(chapter_rules[game].lantern) == players[game];
}

static void check_keep_belongings(void) {
    fixture = "keep belongings on death";
    for (unsigned game = 0; game < CHAPTERS; game++) {
        require(!carried_after_death(game, 0), "dying did not scatter the lantern");
        require(carried_after_death(game, DIFFICULTY_BELONGINGS), "dying took the lantern despite the option");
        if (game) continue;
        static const char *const walk[] = {"up", "north", "north", "north", "southeast", "east", "down",
                                           "south", "south", "pray"};
        for (unsigned i = 0; i < sizeof walk / sizeof *walk; i++) award_command(walk[i]);
        require(!z_zork1_player_is_ghost() && z_parent(chapter_rules[0].lantern) == 44,
                "the resurrected player lost the lantern");
    }
    save_write_difficulty(SRAM, 0);
    puts("Keep belongings on death passed for all three chapters and a Zork I resurrection.");
}

static bool shows_hint_nudge(void) {
    render();
    for (int x = 60; x + label_width("Hint available") <= SCREEN_W; x++)
        if (frame_has_label(x, TEXT_Y + 3, "Hint available", UI_BACK)) return true;
    return false;
}

// Hint nudges flag a room once it has had three steps of attention: one per
// arrival and one per five turns spent there, while a hinted goal is open.
static void check_hint_nudges(void) {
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
static void check_next_steps_spirit(void) {
    fixture = "Zork I next steps as a spirit";
    fixture_line = 0;
    const char *revive = "Find a way to resurrect yourself.";
    replay_route_commands(0, "tests/fixtures/zork1-button-route.tsv", 7, "read black book", 1);
    static const char *const die[] = {"down", "turn off brass lantern", "north", "north", "north"};
    for (unsigned i = 0; i < sizeof die / sizeof *die; i++) award_command(die[i]);
    require(z_zork1_player_is_ghost(), "the grue did not leave the player a spirit");
    NextStep steps[NEXT_STEP_LIMIT];
    require(story_next_steps(steps) == 1 && !strcmp(steps[0].text, revive) && next_step_topic(&steps[0]),
            "a spirit was not told only to come back to life");
    static const char *const walk[] = {"up", "north", "north", "north", "southeast", "east", "down", "south", "south"};
    for (unsigned i = 0; i < sizeof walk / sizeof *walk; i++) award_command(walk[i]);
    require(here.room_object == 129, "the spirit did not reach the Altar");
    require(story_next_steps(steps) == 1, "the spirit's suggestion changed before praying");
    award_command("pray");
    require(!z_zork1_player_is_ghost(), "praying at the Altar did not restore the player");
    unsigned count = story_next_steps(steps);
    for (unsigned i = 0; i < count; i++)
        require(strcmp(steps[i].text, revive), "the spirit suggestion outlasted coming back to life");
    puts("Zork I next steps guided a spirit back to life and cleared once revived.");
}

// Zork I's Maze 11 (room 158) has a one-way Up exit to Maze 5 (room 51). On the
// map, L from Maze 11 follows that exit; Maze 5 must then show the lower level
// and R must lead back, whether or not the player has walked the exit.
static void check_map_one_way_vertical(void) {
    enum { MAZE_11 = 158, MAZE_5 = 51 };
    for (unsigned walked = 0; walked < 2; walked++) {
        replay_route_commands(0, "tests/fixtures/zork1-button-route.tsv", 7, "south", 5);
        fixture = walked ? "map one-way vertical (walked)" : "map one-way vertical (unwalked)";
        require(here.room_object == MAZE_11 && available_travel_destination(MAZE_11, 8) == MAZE_5 &&
                !available_travel_destination(MAZE_5, 9), "the maze no longer has a one-way Up exit");
        if (walked) {
            award_command("up");
            require(here.room_object == MAZE_5, "going up from Maze 11 did not reach Maze 5");
        } else {
            // Reached some other way: explored, but the Up exit was never taken.
            world.visited[MAZE_5 >> 3] |= 1u << (MAZE_5 & 7);
        }
        open_map();
        render();
        map_select_room(MAZE_11);
        render();
        require(map_vertical_destination(KEY_L) == MAZE_5, "L from Maze 11 did not lead to Maze 5");
        update(KEY_L);
        render();
        require(map_room == MAZE_5, "L did not load Maze 5");
        require(world_node_ports(world_node_index(MAZE_5)) & (1u << 1),
                "Maze 5 did not show the lower level it was reached from");
        require(map_vertical_destination(KEY_R) == MAZE_11, "R from Maze 5 did not lead back to Maze 11");
        update(KEY_R);
        render();
        require(map_room == MAZE_11, "R did not return to Maze 11");
    }
    puts("Map one-way vertical links passed walked and unwalked Maze 11 to Maze 5.");
}

// Zork I keeps the bundled story's shared name for both cliff landings.
static void check_map_white_cliffs_labels(void) {
    fixture = "White Cliffs map labels";
    fixture_line = 0;
    start_story(0, 7);
    char label[Z_NAME_MAX];
    world_label(ZORK1_WHITE_CLIFFS_BEACH, label);
    require(!strcmp(label, "White Cliffs North"), "the northern landing was not labeled North");
    world_label(ZORK1_WHITE_CLIFFS_SHORE, label);
    require(!strcmp(label, "White Cliffs South"), "the southern landing was not labeled South");
    z_name(ZORK1_WHITE_CLIFFS_SHORE, label, sizeof(label));
    require(!strcmp(label, "White Cliffs Beach"), "the story's name for the landing changed");
    puts("White Cliffs map labels passed.");
}

static void check_distinct_map_labels(void) {
    fixture = "Distinct map labels";
    fixture_line = 0;
    static const struct {
        uint8_t chapter, room;
        const char *label, *raw_name;
    } cases[] = {
        {0, 221, "Forest 4", "Forest"}, {0, 87, "Forest 2", "Forest"},
        {0, 32, "Forest 1", "Forest"}, {0, 167, "Forest 3", "Forest"},
        {0, 238, "Forest Path", "Forest Path"},
        {0, 3, "Coal Mine 1", "Coal Mine"}, {0, 173, "Coal Mine 4", "Coal Mine"},
        {0, 37, "Frigid River 1", "Frigid River"}, {0, 182, "Frigid River 5", "Frigid River"},
        {0, 52, "Mirror North", "Mirror Room"}, {0, 110, "Mirror South", "Mirror Room"},
        {0, 62, "Cave 1", "Cave"}, {0, 176, "Cave 2", "Cave"},
        {0, 128, "Clearing 1", "Clearing"}, {0, 160, "Clearing 2", "Clearing"},
        {0, 141, "Dead End 1", "Dead End"}, {0, 156, "Dead End 5", "Dead End"},
        {2, 44, "Hallway 1", "Hallway"}, {2, 224, "Hallway 5", "Hallway"},
        {2, 8, "Narrow Room 1", "Narrow Room"}, {2, 221, "Narrow Room 10", "Narrow Room"},
        {2, 23, "Land of Shadow 1", "Land of Shadow"}, {2, 186, "Land of Shadow 8", "Land of Shadow"},
        {2, 45, "Prison Cell 1", "Prison Cell"}, {2, 204, "Prison Cell 2", "Prison Cell"},
        {2, 225, "Prison Cell 3", "Prison Cell"},
        {2, 86, "Dead End 1", "Dead End"}, {2, 138, "Dead End 2", "Dead End"},
        {2, 155, "Dark Place 1", "Dark Place"}, {2, 177, "Dark Place 2", "Dark Place"},
        {2, 28, "Museum Entrance 776", "Museum Entrance"},
        {2, 173, "Museum Entrance 947", "Museum Entrance"},
        {2, 227, "Museum Entrance 948", "Museum Entrance"},
        {2, 84, "Puzzle Entrance 947", "Royal Puzzle Entrance"},
        {2, 143, "Puzzle Entrance 948", "Royal Puzzle Entrance"},
        {2, 130, "Side Room 947", "Side Room"}, {2, 188, "Side Room 948", "Side Room"},
        {2, 66, "Museum 776", "Technology Museum"}, {2, 103, "Jewel 948", "Jewel Room"},
    };
    char label[Z_NAME_MAX];
    start_story(0, 7);
    for (unsigned i = 0; i < sizeof(cases) / sizeof(*cases); i++) {
        if (cases[i].chapter != here.chapter) start_story(cases[i].chapter, 15);
        world_label(cases[i].room, label);
        require(!strcmp(label, cases[i].label), "room label did not match its stable name");
        z_name(cases[i].room, label, sizeof(label));
        require(!strcmp(label, cases[i].raw_name), "the bundled room name changed");
    }

    for (unsigned game = 0; game < CHAPTERS; game++) {
        start_story(game, 7);
        unsigned rooms = z_parent(here.room_object);
        char labels[256][Z_NAME_MAX] = {{0}};
        for (unsigned room = 1; room <= z_object_count(); room++) {
            if (z_parent(room) != rooms) continue;
            world_label((uint8_t)room, labels[room]);
            require(labels[room][0], "a room has an empty map label");
            for (unsigned earlier = 1; earlier < room; earlier++) {
                if (strcmp(labels[earlier], labels[room])) continue;
                fprintf(stderr, "Zork %u rooms %u and %u share map label %s\n",
                        game + 1, earlier, room, labels[room]);
                require(false, "two rooms share a map label");
            }
        }
    }
    puts("Distinct map labels passed for all story rooms.");
}

static void check_gameplay_room_labels(void) {
    fixture = "Room labels in gameplay";
    fixture_line = 0;
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/route-238-lit.sav");
    walk_to(3, 87);
    render();
    require(frame_has_label(12, 4, "Forest 2", UI_PAPER) && !strcmp(here.room_name, "Forest"),
            "the gameplay header did not show Forest 2 alongside the original story name");
    walk_to(1, 238);
    tap_button('u');
    expect_screen(PATHS);
    unsigned row = 0;
    while (row < path_count && path_options[row] != 3) row++;
    require(row < path_count, "West missing from Forest Path");
    select_row(row);
    render();
    require(frame_has_label(48, TEXT_Y + 3, "Forest 2", UI_PAPER),
            "the Paths destination did not match the gameplay header");

    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-227-lit.sav");
    render();
    require(frame_has_label(12, 4, "Museum Entrance 948", UI_PAPER),
            "the room header clipped or omitted the museum year");
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-177-dark.sav");
    render();
    require(frame_has_label(12, 4, "Darkness", UI_PAPER) &&
            !frame_has_label(12, 4, "Dark Place 2", UI_PAPER),
            "the game exposed a distinct room label in darkness");
    puts("Gameplay room labels passed.");
}

static void check_achievement_routes(void) {
    fixture = "targeted achievement routes";
    fixture_line = 0;
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/mailbox-open-with-leaflet.sav");
    award_command("read leaflet");
    require(award_earned(Z1_A_NOTE_FROM_HOME), "reading the leaflet did not award it");

    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/rainbow-solid.sav");
    award_command("cross rainbow");
    require(award_earned(Z1_THE_RAINBOW_ROAD), "crossing the solid rainbow did not award it");

    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-143-lit.sav");
    award_command("west");
    require(here.room_object == ZORK3_SIDE_ROOM_ALT && award_earned(Z3_SIDE_ROOM_TOURIST),
            "the side room did not award its discovery");

    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-160-lit.sav");
    const char *const mirror_route[] = {
        "lift short pole", "push red panel", "push red panel", "lower short pole",
        "push mahogany panel", "push pine panel", "out", "northeast", "south"
    };
    for (unsigned i = 0; i < sizeof mirror_route / sizeof *mirror_route; i++)
        award_command(mirror_route[i]);
    require(here.room_object == 113 && award_earned(Z3_A_NARROW_ESCAPE),
            "returning from Narrow Room 161 did not award it");
    require(!award_earned(Z3_SHORT_POLE_LONG_WAY),
            "leaving the mirror box for a Narrow Room awarded Short Pole, Long Way");

    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-176-lit.sav");
    const char *const era_route[] = {
        "enter gold machine", "set dial to 947", "push button",
        "set dial to 776", "push button", "set dial to 948", "push button"
    };
    for (unsigned i = 0; i < sizeof era_route / sizeof *era_route; i++)
        award_command(era_route[i]);
    require(award_earned(Z3_THREE_TIMES_THE_VIEW), "visiting all three eras did not award it");

    const char *menhir = "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/menhir-before-float.sav";
    restore_checkpoint(1, menhir);
    award_command("say \"float\"");
    require(text_has(response, "The menhir floats majestically") &&
            !award_earned(Z2_SPELLBOOK_IN_PRACTICE), "an unlearned spell unlocked the award");

    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-finish/re-audit/route-136-lit.sav");
    award_command("read white book");
    unsigned clue = 232;
    uint8_t clue_bit = world.visited[clue / 8] & (1u << (clue % 8));
    require(clue_bit, "reading the white book did not record the clue");
    restore_checkpoint(1, menhir);
    // Carry the clue from the real reading turn into the distant casting checkpoint.
    world.visited[clue / 8] |= clue_bit;
    award_command("say \"float\"");
    require(award_earned(Z2_SPELLBOOK_IN_PRACTICE), "the learned spell did not award it");

    // Riverwise counts every safe landing, not only Sandy Beach.
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/route-182-lit.sav");
    require(here.room_object == 182 && z_parent(chapters[0].player) == ZORK1_MAGIC_BOAT,
            "the river checkpoint did not start in the boat");
    award_command("west");
    require(here.room_object == ZORK1_WHITE_CLIFFS_SHORE && award_earned(Z1_RIVERWISE),
            "landing at White Cliffs Beach did not award Riverwise");

    // The Thief's Cache counts any treasure taken in the lair, not only the chalice.
    // Replay the winning route by command text until the thief is dead, then take
    // the egg he left behind before touching the chalice.
    replay_route_commands(0, "tests/fixtures/zork1-button-route.tsv", 7, "take chalice", 1);
    const unsigned egg = 105, chalice = 242;
    require(here.room_object == ZORK1_TREASURE_ROOM && !z_parent(ZORK1_THIEF) && z_parent(egg) == here.room_object &&
            z_parent(chalice) == here.room_object && !award_earned(Z1_THE_THIEF_S_CACHE),
            "the route did not reach the lair with the thief's loot on the floor");
    require(award_zork1_treasure(egg) && !award_zork1_treasure(227), "the treasure test did not match the story");
    award_command("take egg");
    require(z_parent(egg) == chapters[0].player && award_earned(Z1_THE_THIEF_S_CACHE),
            "taking the egg from the lair did not award The Thief's Cache");

    // Out of the Maze needs five different maze rooms; stepping in and back out does not count.
    replay_route_commands(0, "tests/fixtures/zork1-button-route.tsv", 7, "west", 6);
    require(here.room_object == ZORK1_TROLL_ROOM && !award_earned(Z1_OUT_OF_THE_MAZE),
            "the route did not reach the Troll Room before the maze");
    award_command("west");
    require(award_maze(here.room_object), "west from the Troll Room did not enter the maze");
    award_command("east");
    require(here.room_object == ZORK1_TROLL_ROOM && award_maze_rooms_seen(world.visited) < MAZE_ROOMS_TO_ESCAPE &&
            !award_earned(Z1_OUT_OF_THE_MAZE), "leaving after one maze room awarded Out of the Maze");

    // Sound Investment also accepts the dam solution: drain the reservoir, close the
    // gates, and the Loud Room falls quiet without ECHO.
    replay_route_commands(0, "tests/fixtures/zork1-button-route.tsv", 7, "take trunk of jewels", 1);
    require(z_global(14) && z_global(56), "the route did not drain the reservoir with the gates open");
    const char *const quiet_route[] = {
        "south", "east", "take wrench", "turn bolt with wrench", "west", "sw", "south", "south", "east"
    };
    for (unsigned i = 0; i < sizeof quiet_route / sizeof *quiet_route; i++) award_command(quiet_route[i]);
    require(here.room_object == ZORK1_LOUD_ROOM && !z_global(93) && !z_global(56) && z_global(14) &&
            !award_earned(Z1_SOUND_INVESTMENT), "the dam route did not reach a quiet Loud Room without ECHO");
    award_command("take platinum bar");
    require(z_parent(ZORK1_PLATINUM_BAR) == chapters[0].player && award_earned(Z1_SOUND_INVESTMENT),
            "taking the bar in the drained, quiet Loud Room did not award Sound Investment");

    // A Helping Hand stays revealed after the player walks away from the old man.
    replay_route_commands(2, "tests/fixtures/zork3-button-route.tsv", 15, "give piece of waybread to old man", 1);
    require(here.room_object == ZORK3_ENGRAVINGS_ROOM && z_parent(ZORK3_OLD_MAN) == here.room_object &&
            !award_earned(Z3_A_HELPING_HAND), "the route did not reach the old man before feeding him");
    award_command("sw");
    award_chapter = here.chapter;
    award_from_launcher = false;
    require(here.room_object != ZORK3_ENGRAVINGS_ROOM && award_revealed(Z3_A_HELPING_HAND),
            "A Helping Hand hid again after leaving the old man");
}

// Restores a checkpoint and forgets any awards saved with it, so each check
// starts from the story state alone.
static void restore_without_awards(unsigned game, const char *save) {
    restore_checkpoint(game, save);
    memset(award_ledger, 0, sizeof award_ledger);
}

static void check_achievement_alternatives(void) {
    fixture = "alternate achievement solutions";
    fixture_line = 0;
    const char *const z1 = "qa/mgba-room-gallery/route-data/zork-i-mine-audit/";
    const char *const z2 = "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/";
    const char *const z3 = "qa/mgba-room-gallery/route-data/zork-iii-audit/";
    char path[160];
#define CHECKPOINT(dir, name) (snprintf(path, sizeof path, "%s%s", dir, name), path)

    // A Toll Paid: a knocked-out troll lets the player pass as well as a dead one.
    restore_without_awards(0, CHECKPOINT(z1, "troll-after-attack.sav"));
    award_command("kill troll with sword");
    require(z_parent(ZORK1_TROLL) == ZORK1_TROLL_ROOM && zork1_villain_unconscious(ZORK1_TROLL),
            "the troll checkpoint did not knock the troll out");
    award_command("east");
    // He comes round during this move; passing while he was down still counts.
    require(here.room_object == ZORK1_EAST_WEST_PASSAGE && award_earned(Z1_A_TOLL_PAID),
            "passing the unconscious troll did not award A Toll Paid");

    // The Secret Door: the routes open the Marble Hall passage (via the princess), so
    // check the Crypt's door: with the lamp off, its outline appears and can be opened.
    restore_without_awards(1, "qa/mgba-room-gallery/route-data/zork-ii-finish/re-audit/route-125-lit.sav");
    const char *const crypt[] = {"apply repellent to me", "turn off lamp", "open secret door"};
    for (unsigned i = 0; i < sizeof crypt / sizeof *crypt; i++) award_command(crypt[i]);
    require(here.room_object == ZORK2_CRYPT && text_has(response, "The secret door opens noiselessly") &&
            award_earned(Z2_THE_SECRET_DOOR), "the Crypt's secret door did not award The Secret Door");

    // Hot Air: the balloon can also take off from the Narrow Ledge, where it is tied up.
    restore_without_awards(1, "qa/mgba-room-gallery/route-data/zork-ii-finish/re-audit/route-136-lit.sav");
    const char *const ledge[] = {"north", "enter basket", "untie wire", "wait"};
    for (unsigned i = 0; i < sizeof ledge / sizeof *ledge; i++) award_command(ledge[i]);
    require(text_has(response, "The balloon leaves the ledge.") && award_earned(Z2_HOT_AIR),
            "leaving the ledge in the balloon did not award Hot Air");

    // The Dragon Outwitted also fires on reaching the lair once the dragon is gone.
    restore_without_awards(1, CHECKPOINT(z2, "ice-melted.sav"));
    const char *const lair[] = {"east", "north", "north", "north"};
    for (unsigned i = 0; i < sizeof lair / sizeof *lair; i++) award_command(lair[i]);
    require(here.room_object == ZORK2_DRAGONS_LAIR && award_earned(Z2_THE_DRAGON_OUTWITTED),
            "reaching the lair after the dragon left did not award The Dragon Outwitted");

    // Museum's Message: the Technology Museum's plaque counts, not only the Crown Jewels plaque.
    restore_without_awards(2, CHECKPOINT(z3, "route-176-lit.sav"));
    const char *const past[] = {"enter gold machine", "set dial to 776", "push button", "read plaque"};
    for (unsigned i = 0; i < sizeof past / sizeof *past; i++) award_command(past[i]);
    require(here.room_object == ZORK3_TECHNOLOGY_PAST && award_earned(Z3_MUSEUM_S_MESSAGE),
            "reading the Technology Museum's plaque did not award Museum's Message");
#undef CHECKPOINT
    puts("Alternate achievement solutions passed for five awards.");
}

static void check_achievement_wrong_moves(void) {
    fixture = "achievement wrong moves";
    fixture_line = 0;
    const char *const z1 = "qa/mgba-room-gallery/route-data/zork-i-mine-audit/";
    const char *const z2 = "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/";
    char path[160];
#define CHECKPOINT(dir, name) (snprintf(path, sizeof path, "%s%s", dir, name), path)

    // Riverwise: rowing back to the Dam Base is not a crossing.
    restore_without_awards(0, CHECKPOINT(z1, "river-launched.sav"));
    award_command("west");
    require(here.room_object == ZORK1_DAM_BASE && !award_earned(Z1_RIVERWISE),
            "returning to the Dam Base awarded Riverwise");

    // The Altar's Lesson: the name only counts after reading the altar's clue.
    restore_without_awards(0, CHECKPOINT(z1, "cyclops-awake.sav"));
    require(!visual_state_cyclops_clue_read(), "the Cyclops checkpoint had already read the clue");
    award_command("ulysses");
    require(!award_earned(Z1_THE_ALTARS_LESSON), "the Cyclops name awarded the lesson without the clue");

    // A Safe Landing: leaving the basket before any flight does not count.
    restore_without_awards(1, CHECKPOINT(z2, "balloon-boarded.sav"));
    award_command("stand");
    require(z_parent(chapters[1].player) != ZORK2_BALLOON && !award_earned(Z2_A_SAFE_LANDING),
            "stepping out of a grounded balloon awarded A Safe Landing");

    // A Demon's Bargain: an offering the demon refuses does not count.
    restore_without_awards(1, CHECKPOINT(z2, "demon-present.sav"));
    award_command("give lamp to demon");
    require(!award_earned(Z2_A_DEMON_S_BARGAIN), "a refused offering awarded A Demon's Bargain");

    // Friend of the Watchdog: fighting Cerberus is not calming him.
    restore_without_awards(1, CHECKPOINT(z2, "cerberus-guarding.sav"));
    award_command("attack cerberus with sword");
    require(!award_earned(Z2_FRIEND_OF_THE_WATCHDOG), "attacking Cerberus awarded Friend of the Watchdog");
#undef CHECKPOINT
    puts("Achievement wrong moves passed for five awards.");
}

static void check_achievement_reveals(void) {
    fixture = "achievement reveal rules";
    fixture_line = 0;
    award_from_launcher = false;
    memset(award_ledger, 0, sizeof award_ledger); // Earlier checks leave awards earned.
    start_story(0, 7);
    award_chapter = here.chapter;
    require(!award_revealed(Z1_BELL_BOOK_AND_CANDLE) && !award_revealed(Z1_THE_FULL_COLLECTION) &&
            !award_revealed(Z1_SOUND_INVESTMENT), "Zork I awards were revealed before their puzzles");
    world.visited[ZORK1_LOUD_ROOM >> 3] |= 1u << (ZORK1_LOUD_ROOM & 7);
    require(award_revealed(Z1_SOUND_INVESTMENT), "reaching the Loud Room did not reveal Sound Investment");
    world.visited[ZORK1_HADES_GATE >> 3] |= 1u << (ZORK1_HADES_GATE & 7);
    require(award_revealed(Z1_BELL_BOOK_AND_CANDLE), "reaching Hades did not reveal Bell, Book, and Candle");
    require(award_revealed(Z1_THE_FULL_COLLECTION) == (award_case_treasures() >= ZORK1_FULL_COLLECTION_HINT),
            "The Full Collection ignored the trophy case count");

    start_story(1, 4372);
    award_chapter = here.chapter;
    require(!award_revealed(Z2_THE_SECRET_DOOR), "The Secret Door was revealed at the start");
    world.visited[ZORK2_CRYPT >> 3] |= 1u << (ZORK2_CRYPT & 7);
    require(award_revealed(Z2_THE_SECRET_DOOR), "reaching the Crypt did not reveal The Secret Door");

    start_story(2, 15);
    award_chapter = here.chapter;
    require(!award_revealed(Z3_A_RING_THROUGH_TIME), "A Ring Through Time was revealed at the start");
    award_unlock(Z3_MUSEUM_MEMBER);
    require(award_revealed(Z3_A_RING_THROUGH_TIME), "finding the museum did not reveal A Ring Through Time");
    puts("Achievement reveal rules passed for the hidden Zork I, II, and III awards.");
}

static void check_achievement_persistence(void) {
    fixture = "achievement save and menu";
    fixture_line = 0;
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/mailbox-open-with-leaflet.sav");
    require(write_progress(), "could not save before earning the award");
    award_command("read leaflet");
    require(award_earned(Z1_A_NOTE_FROM_HOME), "leaflet award was not earned");
    restore_saved_game();
    finish_turn();
    require(award_earned(Z1_A_NOTE_FROM_HOME) && !award_notice_frames,
            "Restore erased or replayed the leaflet award");
    award_attempt = ATTEMPT_TYPED_COMMAND;
    reset_run_state(true); // Shared by New Game and the story's RESTART command.
    require(award_earned(Z1_A_NOTE_FROM_HOME) && !award_attempt,
            "starting a new run did not preserve the award and reset attempt flags");
    start_story(0, 7);

    update(KEY_START);
    expect_screen(PAUSE);
    update(KEY_RIGHT);
    require(nav.selected == PAUSE_AWARDS_ROW, "could not select Achievements from Game");
    update(KEY_A);
    expect_screen(ACHIEVEMENTS);
    require(award_chapter == 0, "Achievements did not open the active chapter");
    render();
    require(frame_has_label(12, 4, "Achievements", UI_PAPER) &&
            footer_drawn[0].keys == (KEY_UP | KEY_DOWN), "achievement list headers or movement hint are wrong");
    update(KEY_R);
    require(award_chapter == 1 && here.chapter == 0, "browsing achievements switched the active game");
    update(KEY_B);
    update(KEY_A);
    require(award_chapter == 0, "reopening Achievements did not return to the active chapter");
    update(KEY_START);
    expect_screen(EXPLORE);

    open_command(EXPLORE);
    update(KEY_B);
    require(!(award_attempt & ATTEMPT_TYPED_COMMAND), "opening the keyboard spoiled the attempt");
    open_command(EXPLORE);
    strcpy(keyboard.text, "look");
    update(KEY_START);
    finish_turn();
    require(award_attempt & ATTEMPT_TYPED_COMMAND, "keyboard submission did not mark the attempt");
    require(write_progress(), "could not save the typed-command flag");
    award_attempt = 0;
    restore_saved_game();
    finish_turn();
    require(award_attempt & ATTEMPT_TYPED_COMMAND, "Continue data lost the typed-command flag");

    // Interrupt the newer of the two ledger records, leaving the earlier copy intact.
    static uint8_t scratch_sram[SRAM_SIZE];
    uint8_t first[ACHIEVEMENT_LEDGER_BYTES] = {1}, second[ACHIEVEMENT_LEDGER_BYTES] = {3};
    uint8_t loaded[ACHIEVEMENT_LEDGER_BYTES];
    require(save_write_achievements(scratch_sram, first) && save_write_achievements(scratch_sram, second),
            "could not write alternating achievement ledgers");
    save_read_achievements(scratch_sram, loaded);
    require(!memcmp(second, loaded, sizeof loaded), "did not select the newest ledger");
    scratch_sram[0x7800 + 20 + 8] ^= 1;
    save_read_achievements(scratch_sram, loaded);
    require(!memcmp(first, loaded, sizeof loaded), "damaged newest ledger did not fall back");
}

static void check_trilogy_achievements(void) {
    fixture = "trilogy achievement browser and reset";
    memset(qa_sram, 0, sizeof qa_sram);
    memset(award_ledger, 0, sizeof award_ledger);
    for (unsigned game = 0; game < CHAPTERS; game++) {
        start_story(game, 7);
        require(write_progress(), "could not create a chapter save");
        award_unlock(game * AWARDS_PER_CHAPTER);
    }
    require(save_write_achievements(SRAM, award_ledger), "could not seed achievement ledger");
    save_write_audio(SRAM, AUDIO_LOW, AUDIO_HIGH);
    save_write_difficulty(SRAM, DIFFICULTY_CAPACITY);

    nav.screen = LAUNCHER;
    here.chapter = 2;
    render();
    require(footer_has("Achievements", UI_PAPER) && !footer_overflowed, "launcher did not show Select Achievements");
    tap_button('s');
    expect_screen(TRILOGY_ACHIEVEMENTS);
    require(nav.selected == 2 && current_audio_track() == AUDIO_TITLE,
            "browser did not open on the highlighted chapter");
    render();
    require(frame_has_label(28, 29, "3/57 Unlocked", UI_PAPER), "trilogy unlock total was wrong");
    tap_button('a');
    expect_screen(ACHIEVEMENTS);
    require(award_chapter == 2 && current_audio_track() == AUDIO_TITLE, "Zork III list lost its title context");
    uint16_t rows_visited = z_global(2);
    tap_button('t');
    expect_screen(ACHIEVEMENTS);
    tap_button('a');
    expect_screen(ACHIEVEMENT_DETAIL);
    require(z_global(2) == rows_visited, "the launcher browser advanced the story");
    tap_button('b');
    expect_screen(ACHIEVEMENTS);
    tap_button('b');
    expect_screen(TRILOGY_ACHIEVEMENTS);
    require(nav.selected == 2, "Back did not refocus Zork III");
    tap_button('u'); tap_button('a');
    expect_screen(ACHIEVEMENTS);
    require(award_chapter == 1 && here.chapter == 2, "browsing Zork II changed the launcher chapter");
    tap_button('b');
    tap_button('u'); tap_button('a');
    expect_screen(ACHIEVEMENTS);
    require(award_chapter == 0, "could not browse Zork I from the launcher");
    tap_button('b');

    tap_button('d'); tap_button('d'); tap_button('d'); tap_button('a');
    expect_screen(ACHIEVEMENT_RESET_CONFIRM);
    render();
    require(nav.selected == 0 && frame_has_label(20, 91, "Cancel", UI_FOCUS_TEXT) && !footer_overflowed,
            "reset confirmation did not initially highlight Cancel");
    tap_button('a');
    expect_screen(TRILOGY_ACHIEVEMENTS);
    require(nav.selected == CHAPTERS && award_total_unlocked() == 3, "Cancel changed the achievements");
    tap_button('a'); tap_button('d'); tap_button('b');
    expect_screen(TRILOGY_ACHIEVEMENTS);
    require(award_total_unlocked() == 3, "Back from Reset changed the achievements");

    // The two achievement records are between the chapter banks and preferences.
    enum { LEDGER_OFFSET = 0x7800, LEDGER_END = LEDGER_OFFSET + 40 };
    static uint8_t before[SRAM_SIZE];
    memcpy(before, qa_sram, sizeof before);
    tap_button('a'); tap_button('d'); tap_button('a');
    expect_screen(TRILOGY_ACHIEVEMENTS);
    require(award_reset_status == AWARD_RESET_DONE && !award_total_unlocked() &&
            award_new() == AWARD_COUNT && !award_notice_frames, "reset kept achievement state in memory");
    uint8_t reloaded[ACHIEVEMENT_LEDGER_BYTES];
    const uint8_t empty[ACHIEVEMENT_LEDGER_BYTES] = {0};
    save_read_achievements(SRAM, reloaded);
    require(!memcmp(reloaded, empty, sizeof empty), "the reset did not persist an empty ledger");
    require(!memcmp(before, qa_sram, LEDGER_OFFSET) &&
            !memcmp(before + LEDGER_END, qa_sram + LEDGER_END, SRAM_SIZE - LEDGER_END),
            "reset changed saved games or preferences");
    render();
    require(frame_has_label(28, 29, "0/57 Unlocked", UI_PAPER) &&
            frame_has_label(15, 103, "Reset all achievements", UI_DIM), "zero totals or disabled reset did not render");
    tap_button('d');
    require(nav.selected == 2, "empty ledger still allowed reset selection");
    tap_button('b');
    expect_screen(LAUNCHER);
    require(here.chapter == 2, "returning to the trilogy changed the highlighted chapter");
    tap_button('u'); tap_button('u'); tap_button('a');
    expect_screen(SLOT);
    require(here.chapter == 0 && nav.selected == 0, "Continue was unavailable after reset");
    // The host replay loads story files from disk instead of linking cartridge story symbols.
    start_story(0, 7);
    restore_saved_game();
    finish_turn();
    expect_screen(EXPLORE);
    require(here.chapter == 0 && !award_total_unlocked(), "Continue restored old unlocks or opened the wrong save");
    award_command("open mailbox");
    award_command("read leaflet");
    require(award_earned(Z1_A_NOTE_FROM_HOME), "an achievement could not be earned after reset");
}

static void check_dpad_repeat_across_screen(void) {
    fixture = "dpad repeat";
    repeat_dpad(0);
    nav.screen = LAUNCHER;
    repeat_dpad(KEY_DOWN);
    for (unsigned i = 0; i < DPAD_REPEAT_DELAY + 2; i++) repeat_dpad(KEY_DOWN);
    nav.screen = FINISHED_MENU;
    unsigned repeats = 0;
    for (unsigned i = 0; i < 40; i++)
        if (repeat_dpad(KEY_DOWN)) repeats++;
    require(repeats > 0, "held D-pad stopped repeating after a screen change");
    repeat_dpad(0);
}

// Times the explored-rooms map on a late-game story: full rebuilds (opening the
// map or changing level with L/R) and cursor moves. Run with --map-bench.
static double bench_now_ms(void) {
    // C11 timespec_get, unlike POSIX clock_gettime, is declared under -std=c11 on glibc too.
    struct timespec now;
    timespec_get(&now, TIME_UTC);
    return now.tv_sec * 1000.0 + now.tv_nsec / 1e6;
}

static void bench_map(unsigned game, const char *route, unsigned seed, const char *stop, const char *save_dir) {
    replay_route_commands(game, route, seed, stop, 1);
    if (save_dir) {
        // Save the late-game story (with its explored map) for timing on the GBA.
        require(write_progress(), "could not save the late-game story");
        char path[512];
        snprintf(path, sizeof path, "%s/zork%u-late.sav", save_dir, game + 1);
        FILE *file = fopen(path, "wb");
        require(file && fwrite(qa_sram, 1, sizeof qa_sram, file) == sizeof qa_sram && !fclose(file),
                "could not write the late-game save");
    }
    open_map();
    render();
    enum { REBUILDS = 40, MOVES = 200 };
    double start = bench_now_ms();
    for (unsigned i = 0; i < REBUILDS; i++) {
        world_ready = false;
        render();
    }
    double rebuild = (bench_now_ms() - start) / REBUILDS;
    static const uint16_t pan[] = {KEY_RIGHT, KEY_DOWN, KEY_LEFT, KEY_UP};
    start = bench_now_ms();
    for (unsigned i = 0; i < MOVES; i++) {
        update(pan[(i / 3) % 4]);
        render();
    }
    double move = (bench_now_ms() - start) / MOVES;
    start = bench_now_ms();
    for (unsigned i = 0; i < REBUILDS; i++) build_world_view();
    double build = (bench_now_ms() - start) / REBUILDS;
    start = bench_now_ms();
    for (unsigned i = 0; i < REBUILDS; i++)
        draw_world_map(&graph, world_nodes, world_count, (int16_t)(world_cx - 1), (int16_t)(world_cy - 1),
                       world_selected, (uint8_t)here.room_object, world_label, map_edge_direction,
                       map_connection_style, (uint8_t)here.room_object, world_route_rooms, world_route_directions, 0);
    double draw = (bench_now_ms() - start) / REBUILDS;
    start = bench_now_ms();
    for (unsigned i = 0; i < REBUILDS; i++) { map_vertical_destination(KEY_L); map_vertical_destination(KEY_R); }
    double vertical = (bench_now_ms() - start) / REBUILDS;
    unsigned root = map_room ? map_room : here.room_object;
    start = bench_now_ms();
    for (unsigned i = 0; i < REBUILDS; i++)
        world_count = world_map_layout(&graph, root, map_patterns(), world_nodes, WORLD_NODE_CAP, map_edge_direction);
    double layout = (bench_now_ms() - start) / REBUILDS;
    build_world_view();
    start = bench_now_ms();
    for (unsigned i = 0; i < REBUILDS; i++)
        for (unsigned n = 0; n < world_count; n++)
            for (unsigned bit = 0; bit < 4; bit++) vertical_exit(world_nodes[n].room, 8 + bit);
    double ports = (bench_now_ms() - start) / REBUILDS;
    printf("  build parts: layout %.3f ms, up/down ports %.3f ms\n", layout, ports);
    printf("  parts: build %.3f ms, draw %.3f ms, up/down hints %.3f ms\n", build, draw, vertical);
    require(nav.screen == MAP, "the map benchmark left the map");
    printf("Zork %u map: %u rooms placed, %u graph edges; rebuild %.3f ms, cursor move %.3f ms (host)\n",
           game + 1, world_count, graph.count, rebuild, move);
}

// Writes the map screen after opening it and after each of a fixed run of
// presses (pans in every direction, recenter, and L/R level changes) to
// DIR/zorkN-map.bin, so two builds can be compared byte for byte.
static void dump_map_frames(unsigned game, const char *route, unsigned seed, const char *stop,
                            const char *dir) {
    replay_route_commands(game, route, seed, stop, 1);
    char path[512];
    snprintf(path, sizeof path, "%s/zork%u-map.bin", dir, game + 1);
    FILE *file = fopen(path, "wb");
    require(file != NULL, "could not write the map dump");
    open_map();
    static const uint16_t presses[] = {
        0, KEY_RIGHT, KEY_RIGHT, KEY_RIGHT, KEY_DOWN, KEY_DOWN, KEY_LEFT, KEY_LEFT, KEY_LEFT, KEY_LEFT,
        KEY_UP, KEY_UP, KEY_UP, KEY_SELECT, KEY_L, KEY_RIGHT, KEY_R, KEY_R, KEY_DOWN, KEY_L, KEY_SELECT,
        KEY_DOWN, KEY_DOWN, KEY_DOWN, KEY_RIGHT, KEY_RIGHT, KEY_UP, KEY_SELECT
    };
    for (unsigned i = 0; i < sizeof presses / sizeof *presses; i++) {
        if (presses[i]) update(presses[i]);
        require(nav.screen == MAP, "the map dump left the map");
        render();
        for (int y = 0; y < SCREEN_H; y++)
            for (int x = 0; x < SCREEN_W; x++) {
                Color pixel = visual_qa_pixel(x, y);
                fwrite(&pixel, sizeof pixel, 1, file);
            }
    }
    require(!fclose(file), "could not finish the map dump");
}

static void run_map_dump(const char *dir) {
    dump_map_frames(0, "tests/fixtures/zork1-button-route.tsv", 7, "enter stone barrow", dir);
    dump_map_frames(1, "tests/fixtures/zork2-button-route.tsv", 4372, "open secret door", dir);
    dump_map_frames(2, "tests/fixtures/zork3-button-route.tsv", 15, "open bronze door", dir);
}

// With a directory, also writes zork1-late.sav ... zork3-late.sav there.
static void run_map_bench(const char *save_dir) {
    bench_map(0, "tests/fixtures/zork1-button-route.tsv", 7, "enter stone barrow", save_dir);
    bench_map(1, "tests/fixtures/zork2-button-route.tsv", 4372, "open secret door", save_dir);
    bench_map(2, "tests/fixtures/zork3-button-route.tsv", 15, "open bronze door", save_dir);
}

// Plays the six controller routes and writes one golden row per turn (see golden_row).
static void run_golden_trace(const char *path) {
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
static void run_memory_audit(void) {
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

int main(int argc, char **argv) {
    if (argc == 4) {
        run_gallery(argv[1], argv[2], argv[3]);
        return 0;
    }
    if (argc == 3 && !strcmp(argv[1], "--map-dump")) {
        run_map_dump(argv[2]);
        return 0;
    }
    if ((argc == 2 || argc == 3) && !strcmp(argv[1], "--map-bench")) {
        run_map_bench(argc == 3 ? argv[2] : NULL);
        return 0;
    }
    if (argc == 3 && !strcmp(argv[1], "--golden-trace")) {
        run_golden_trace(argv[2]);
        return 0;
    }
#ifdef Z_MEMORY_AUDIT
    if (argc == 2 && !strcmp(argv[1], "--memory-audit")) {
        run_memory_audit();
        return 0;
    }
#endif
    require(argc == 1, "expected optional gallery plan, Examine report, and action report paths");
    run_route(0, "tests/fixtures/zork1-button-route.tsv", 7, 244, 350, NULL, stdout);
    run_route(1, "tests/fixtures/zork2-button-route.tsv", 4372, 230, 400, NULL, stdout);
    run_route(2, "tests/fixtures/zork3-button-route.tsv", 15, ZORK3_TREASURY, 7, NULL, stdout);
    run_route(0, "tests/fixtures/zork1-alternate-button-route.tsv", 7, 244, 350,
              "unlock grating with skeleton key", stdout);
    run_route(1, "tests/fixtures/zork2-alternate-button-route.tsv", 4372, 230, 400,
              "kick dragon", stdout);
    run_route(2, "tests/fixtures/zork3-alternate-button-route.tsv", 15, ZORK3_TREASURY, 7,
              "drink from vial", stdout);
    check_grating_route();
    check_light_aware_guidance();
    check_fluoresce_route_guidance();
    check_dark_stretch_before_entry();
    check_hades_route_guidance();
    check_reservoir_route_guidance();
    check_maintenance_flood_guidance();
    check_underwater_route_guidance();
    check_route_hazard_restrictions();
    check_safe_blast();
    check_collapse_guidance_and_banker_escort();
    check_guardian_revival();
    check_guardian_route_guidance();
    check_other_conditional_passages();
    check_workshop_cerberus_and_marble_routes();
    check_menhir_and_revealed_stairs_guidance();
    check_scenic_vista_return_guidance();
    check_cyclops_offerings();
    check_cyclops_stair_guidance();
    check_zscii_decoding();
    check_tour_guidebook_text();
    check_cyclops_clue_visibility();
    check_learned_spells();
    check_riddle_retry();
    check_puzzle_wall();
    check_boat_launch();
    check_white_cliffs_footpaths();
    check_temporary_map_passages();
    check_place_mat_actions();
    check_bulk_story_commands();
    check_failed_story_turn_recovery();
    check_bat_routes();
    check_well_bucket();
    check_aquarium_sphere();
    check_beam_entry();
    check_mirror_rotation();
    check_hint_word_fingerprints();
    check_story_restart_resets_port_state();
    check_audio_settings();
    check_carrying_capacity_setting();
    check_header_compass_triangles();
    check_typed_travel_forms();
    check_compass_aliases();
    check_lake_return_paths();
    check_default_route_guidance();
    check_longer_lantern_life();
    check_scene_music();
    check_loud_room_audio();
    check_story_audio();
    check_pause_restore_continues();
    check_saved_route_destination();
    check_pause_restore_root_frame();
    check_command_keyboard();
    check_six_word_command();
    check_world_graph_capture();
    check_world_view();
    check_map_vertical_navigation();
    check_one_way_map_above();
    check_dome_rope_guidance();
    check_altar_descent_guidance();
    check_ghost_altar_guidance();
    check_engraving_door_guidance();
    check_dungeon_entrance_guidance();
    check_museum_doors_by_era();
    check_low_room_and_crypt_guidance();
    check_squeeze_bank_and_arch_routes();
    check_mirror_volcano_and_cage_routes();
    check_great_door_cleft_guidance();
    check_cliff_climb_and_map();
    check_prison_door_and_rotation_guidance();
    check_map_unvisited_vertical();
    check_map_frontier_route();
    check_map_static_vertical_return();
    check_map_one_way_vertical();
    check_map_white_cliffs_labels();
    check_distinct_map_labels();
    check_gameplay_room_labels();
    check_royal_puzzle_world_map();
    check_maze_map_labels_and_exits();
    check_zork1_loopback_paths();
    check_zork1_maze_descents();
    check_carousel_map_spokes();
    check_path_labels();
    check_window_map_routes();
    check_map_areas_stay_apart();
    check_shared_layer_routes();
    check_pinned_room_description();
    check_light_reveals_room_description();
    check_story_log_pagination();
    check_long_story_log_entry();
    check_last_response_paging();
    check_content_clipping();
    check_last_seen_map_items();
    check_crowded_contents();
    check_layout_pixels();
    check_jewel_cage_pixels();
    check_verified_primary_menu();
    check_prepared_menus();
    check_filter_finishes_while_picker_open();
    check_vertical_route_capacity();
    check_dpad_repeat_across_screen();
    check_full_hint_guides();
    check_context_ship_visibility();
    check_cross_room_next_steps();
    check_next_steps_room_first();
    check_light_meters();
    check_longer_light_sources();
    check_gentler_thief();
    check_keep_belongings();
    check_hint_nudges();
    check_next_steps_spirit();
    check_pause_from_room_menus();
    check_interaction_consistency();
    require(!footer_overflowed, "a footer needed more than the screen width");
    check_achievement_routes();
    check_achievement_reveals();
    check_achievement_alternatives();
    check_achievement_wrong_moves();
    check_achievement_persistence();
    check_trilogy_achievements();
    unsigned confirmed = 0;
    for (unsigned id = 0; id < AWARD_COUNT; id++) {
        if (award_coverage[id]) confirmed++;
        else printf("Missing achievement coverage: Zork %u / %s\n",
                    id / AWARDS_PER_CHAPTER + 1, awards[id].name);
    }
    printf("Achievement coverage: %u/%u\n", confirmed, AWARD_COUNT);
    require(confirmed == AWARD_COUNT, "some achievement triggers were not exercised");
    return 0;
}
