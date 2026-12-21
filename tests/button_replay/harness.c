// Shared replay helpers: starting a story, pressing buttons, choosing menu rows and checking frames.

#include "button_replay.h"
#include "ui/control_tips.h"
#include "story/zork3/ids.h"

static unsigned route_seed;

const char *fixture;

unsigned fixture_line;

bool award_coverage[AWARD_COUNT];

static bool footer_has_color(int x, int width, Color color) {
    for (int row = 148; row < 159; row++)
        for (int col = x; col < x + width; col++)
            if (visual_qa_pixel(col, row) == color) return true;
    return false;
}

// Checks the color drawn in one button's badge in the most recent footer.
bool footer_key_color(uint16_t key, Color color) {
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

_Noreturn void fail(const char *message) {
    fprintf(stderr, "%s:%u: %s\n", fixture, fixture_line, message);
    exit(EXIT_FAILURE);
}

void require(bool condition, const char *message) {
    if (!condition) fail(message);
}

bool frame_has_label(int x, int y, const char *text, Color color) {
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
bool footer_has(const char *text, Color color) {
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

unsigned rendered_box_object, rendered_box_position;

unsigned rendered_box_width, rendered_box_height;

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
FILE *golden;

uint32_t golden_taps = FNV_OFFSET; // Frames drawn after each button since the last row.

uint32_t fnv1a(uint32_t hash, const void *data, size_t size) {
    const uint8_t *bytes = data;
    for (size_t i = 0; i < size; i++) hash = (hash ^ bytes[i]) * 16777619u;
    return hash;
}

// Draws the current screen the way the cartridge's frame loop would, then hashes it.
uint32_t golden_frame(void) {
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

static void golden_tap(void) {
    if (!golden) return;
    uint32_t frame = golden_frame();
    golden_taps = fnv1a(golden_taps, &frame, sizeof frame);
}

void finish_turn(void) {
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

char *tap_record;
size_t tap_record_len, tap_record_cap;

void tap_button(char code) {
    require(!status.busy, "a command was submitted before the last button");
    if (tap_record && tap_record_len + 1 < tap_record_cap) {
        tap_record[tap_record_len++] = code;
        tap_record[tap_record_len] = 0;
    }
    update(decode_button(code));
    // Allow the action list to settle before choosing its next row.
    for (unsigned frames = 0; menu_filter_running && story_menu_filter_active() && frames < 2048; frames++) {
        step_primary_menu_filter();
        require(!z_probe_menu_is_live(), "filter batch left live probe state");
        require(z_probe_menu_state_is_base(), "filter batch left speculative story state");
    }
    require(!menu_filter_running || !story_menu_filter_active(), "action menu did not settle");
    golden_tap();
}

void start_story(unsigned game, unsigned seed) {
    control_tips_load(qa_sram);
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

const ReplayHintCheckpoint replay_hint_checkpoints[] = {
    {129, "read black book", NULL, "Read the black book at the Altar.", NULL},
    {238, "answer \"well\"", "Riddle from the door", "Try an answer to the riddle in the Riddle Room.", NULL},
    {ZORK3_BEAM_ROOM, "break red beam of light with sword", "Red beam of light",
     "Bring the sword to the Beam Room.", "Check the controls in the Button Room."}
};

bool has_recorded_transfer(unsigned from, unsigned to) {
    for (unsigned i = 0; i < graph.count; i++)
        if (graph.edges[i].from == from && graph.edges[i].to == to &&
            (graph.edges[i].dir_flags & GRAPH_TRANSFER))
            return true;
    return false;
}

// Moves object into destination in the story's object tree, for staging a
// state a route never reaches. Version 3 objects are 9 bytes after the 31
// default properties: attributes, then parent, sibling and child.
void stage_object(unsigned object, unsigned destination) {
    uint8_t *memory = (uint8_t *)z_dynamic();
    unsigned table = (unsigned)(memory[10] << 8 | memory[11]) + 62;
#define OBJECT(id) (memory + table + ((id) - 1) * 9)
    unsigned parent = OBJECT(object)[4];
    if (parent && OBJECT(parent)[6] == object) OBJECT(parent)[6] = OBJECT(object)[5];
    else if (parent)
        for (unsigned child = OBJECT(parent)[6]; child; child = OBJECT(child)[5])
            if (OBJECT(child)[5] == object) {
                OBJECT(child)[5] = OBJECT(object)[5];
                break;
            }
    OBJECT(object)[4] = (uint8_t)destination;
    OBJECT(object)[5] = destination ? OBJECT(destination)[6] : 0;
    if (destination) OBJECT(destination)[6] = (uint8_t)object;
#undef OBJECT
}

void stage_attribute(unsigned object, unsigned attribute, bool set) {
    uint8_t *memory = (uint8_t *)z_dynamic();
    uint8_t *flags = memory + (memory[10] << 8 | memory[11]) + 62 + (object - 1) * 9 + attribute / 8;
    uint8_t bit = (uint8_t)(0x80 >> (attribute % 8));
    *flags = set ? (uint8_t)(*flags | bit) : (uint8_t)(*flags & ~bit);
}

void stage_global(unsigned number, uint16_t value) {
    uint8_t *memory = (uint8_t *)z_dynamic();
    unsigned globals = (unsigned)(memory[12] << 8 | memory[13]) + 2 * number;
    memory[globals] = (uint8_t)(value >> 8);
    memory[globals + 1] = (uint8_t)value;
}

// Chooses Continue anyway on the dead-end alert a command just showed.
void continue_past_dead_end(void) {
    expect_screen(DEAD_END);
    for (unsigned i = 0; nav.selected != DEAD_END_CONTINUE && i < DEAD_END_OPTION_COUNT; i++) tap_button('d');
    tap_button('a');
    expect_screen(EXPLORE);
}

void expect_screen(Screen expected) {
    require(nav.screen == expected, "unexpected screen after button press");
}

// Steps the cursor through a list twice and checks it never stops on a dimmed row.
void require_row_skipped(unsigned row, unsigned count) {
    unsigned start = nav.selected;
    for (unsigned i = 0; i < count * 2; i++) {
        tap_button('d');
        require(nav.selected != row, "the cursor landed on a disabled row");
    }
    for (unsigned i = 0; nav.selected != start && i < count; i++) tap_button('d');
    require(nav.selected == start, "the cursor did not return to its starting row");
}

void select_row(unsigned row) {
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

void browse_rows(void) {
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

void open_room_actions(void) {
    expect_screen(EXPLORE);
    tap_button('b');
    require(focus == here.nearby.count, "Room actions could not be focused");
    tap_button('a');
    expect_screen(ROOM_ACTIONS);
}

void room_option(const char *name) {
    expect_screen(ROOM_ACTIONS);
    unsigned row = 0;
    while (row < list_count() && strcmp(room_options[room_option_at(row)].name, name)) row++;
    require(row < list_count(), "a Room actions option was not offered here");
    select_row(row);
    tap_button('a');
}

void walk_to(unsigned direction, unsigned destination) {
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
    require(status.busy && !strcmp(pending_command, path_command(direction)), "Paths sent the wrong direction");
    finish_turn();
    require(here.room_object == destination, "Paths reached the wrong destination");
}

void look_around(void) {
    open_room_actions();
    room_option("Look");
    require(status.busy && !strcmp(pending_command, "look"), "Look did not submit the expected command");
    finish_turn();
}

void open_target(unsigned target) {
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

void restore_checkpoint(unsigned game, const char *save) {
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

void choose_action(const char *verb, const char *argument) {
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

void choose_verb(const char *verb) {
    choose_action(verb, NULL);
}

void choose_group(ActionGroup group) {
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

void open_bag_item(const char *name) {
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

void finish_command(const char *expected) {
    require(status.busy && !strcmp(pending_command, expected), "menu sent the wrong command");
    finish_turn();
}

void choose_argument(const char *name) {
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

void focus_command_letter(unsigned letter) {
    expect_screen(COMMAND);
    require(letter < 26 && !keyboard.symbols && !keyboard.browsing, "expected the letter grid");
    for (unsigned i = 0; keyboard.cursor >= 7 && i < 4; i++) tap_button('u');
    for (unsigned i = 0; keyboard.cursor && i < 6; i++) tap_button('<');
    for (unsigned i = 0; i < letter / 7; i++) tap_button('d');
    for (unsigned i = 0; i < letter % 7; i++) tap_button('>');
    require(keyboard.cursor == letter && (keyboard.prefix_length || keyboard.letter == letter), "wrong letter or preview");
}

void append_picker_word(const char *word) {
    if (nav.screen == COMMAND) {
        focus_command_letter(word[0] - 'a');
        unsigned row = 0;
        for (; row < keyboard.word_count; row++) {
            char candidate[Z_WORD_MAX];
            keyboard_word(&keyboard, row, candidate);
            if (!strcmp(candidate, word)) break;
        }
        require(row < keyboard.word_count, "missing command word");
        tap_button('s');
        require(keyboard.browsing, "Select did not enter the list");
        for (unsigned i = 0; keyboard.word != row && i < keyboard.word_count; i++) tap_button('d');
        require(keyboard.word == row, "could not reach command word");
        tap_button('a');
        require(!keyboard.browsing, "word was not added");
        return;
    }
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

void read_cyclops_clue(void) {
    open_target(196);
    choose_verb("read");
    finish_command("read black book");
    require(text_has(response, "Commandment #12592"), "the book did not show the commandment");
}

void enter_gallery_room(unsigned game, const char *save, unsigned start_room,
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

void set_fixture_parent(uint8_t *dynamic, unsigned object, unsigned parent) {
    unsigned table = ((unsigned)dynamic[10] << 8) | dynamic[11];
    dynamic[table + 62 + 9 * (object - 1) + 4] = parent;
}

void open_pause_row(unsigned row) {
    if (nav.screen != PAUSE) tap_button('t');
    expect_screen(PAUSE);
    select_row(row);
    tap_button('a');
}

void (*route_command_check)(const char *command);

void award_command(const char *command) {
    send_command(command);
    require(status.busy, "award replay did not submit a command");
    finish_turn();
}

// Submits a button route's recorded commands as text, stopping before the
// `occurrence`th (1-based) use of `stop`.
void replay_route_commands(unsigned game, const char *route, unsigned seed, const char *stop,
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
        if (route_command_check) route_command_check(command);
    }
    fclose(file);
}
