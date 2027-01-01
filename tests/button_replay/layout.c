// Screen layout: the room view, story log, menus, keyboard and pixel checks.

#include "button_replay.h"
#include "story/zork3/ids.h"
#include "story/zork1/ids.h"

void check_room_interaction(void) {
    fixture = "room interaction";
    start_story(0, 7);
    tap_button('a');
    require(room_options[room_option_at(0)].destination == PATHS &&
            room_options[room_option_at(1)].destination == NEARBY, "Nearby objects must follow Paths");
    tap_button('b');
    tap_button('r');
    tap_button('a');
    tap_button('d');
    tap_button('a');
    finish_command("open small mailbox");
    require(focus < here.nearby.count && here.nearby.id[focus] == ZORK1_LEAFLET,
            "opening the mailbox did not focus the leaflet");
    tap_button('a');
    tap_button('d');
    tap_button('a');
    finish_command("read leaflet");
    unsigned moves = z_global(2), entries = transcript_count;
    tap_button('>');
    require(page == 1, "expected a second page of the leaflet");
    tap_button('b');
    require(focus == here.nearby.count && !show_room_text && page == 1, "Back hid the reply");
    tap_button('b');
    render();
    require(show_room_text && footer_has("Reply", UI_PAPER), "room view did not offer Reply");
    tap_button('b');
    render();
    require(!show_room_text && page == 1 && footer_has("Room", UI_PAPER), "B lost the reply page");
    open_pause_row(2);
    accept_save_replacement();
    render();
    require(has_progress && frame_has_label((SCREEN_W - label_width("Game saved.")) / 2, 59,
            "Game saved.", UI_FOCUS_TEXT), "missing save notice");
    require(!show_room_text && page == 1 && text_has(response, "WELCOME TO ZORK") &&
            transcript_count == entries && moves == z_global(2), "save replaced a reply or spent a turn");
    open_pause_row(5);
    expect_screen(TEXT_REVIEW);
    require(text_has(response, "WELCOME TO ZORK"), "Last response lost the leaflet after saving");
    tap_button('t');
    require(page == 1, "review lost the original page");

    start_story(0, 7);
    const char *kitchen[] = {"south", "east", "open window", "enter window", "open brown sack"};
    for (unsigned i = 0; i < sizeof(kitchen) / sizeof(*kitchen); i++) {
        send_command(kitchen[i]);
        finish_turn();
    }
    require(focus < here.nearby.count, "opening the sack did not focus its contents");
    unsigned first = here.nearby.id[focus];
    tap_button('r');
    require(focus < here.nearby.count, "Room actions split the contents of the sack");
    unsigned second = here.nearby.id[focus];
    require((first == ZORK1_LUNCH && second == ZORK1_GARLIC) ||
            (first == ZORK1_GARLIC && second == ZORK1_LUNCH), "sack contents were not consecutive");
}


void check_pinned_room_description(void) {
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

void check_light_reveals_room_description(void) {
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

void check_story_log_pagination(void) {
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

void check_long_story_log_entry(void) {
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

void check_last_response_paging(void) {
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

void check_six_word_command(void) {
    fixture = "six-word command picker";
    fixture_line = 0;
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/route-129-lit.sav");
    read_cyclops_clue();
    open_room_actions();
    room_option("Enter command...");
    audio_take_ui_cue();
    tap_button('t');
    require(!status.busy && audio_take_ui_cue() == AUDIO_CUE_NONE, "empty command played the send cue");
    tap_button('>');
    require(audio_take_ui_cue() == AUDIO_CUE_MOVE, "moving the letter cursor did not play its tick");
    tap_button('<');
    for (unsigned i = 0; i < WORDS_PER_COMMAND; i++) append_picker_word("odysseus");
    render();
    require(frame_has_label(12, 29, "odysseus", UI_PAPER), "the command preview did not wrap");

    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/spheres-stacked.sav");
    send_command("take clear sphere");
    finish_turn();
    require(z_parent(31) == chapters[here.chapter].player, "could not take the clear sphere");
    open_room_actions();
    room_option("Enter command...");
    static const char *const phrase[] = {"put", "clear", "sphere", "on", "diamon", "stand"};
    for (unsigned i = 0; i < sizeof(phrase) / sizeof(*phrase); i++) append_picker_word(phrase[i]);
    tap_button('s');
    tap_button('a');
    require(keyboard.browsing && !strcmp(keyboard.text, "put clear sphere on diamon stand"),
            "a full command should keep all six words");
    tap_button('b');
    audio_take_ui_cue();
    for (unsigned i = 0; i < 5; i++) tap_button('b');
    require(!strcmp(keyboard.text, "put clear sphere on diamon "), "could not erase the last word");
    require(audio_take_ui_cue() == AUDIO_CUE_MOVE, "erasing a character did not play its tick");
    append_picker_word("stand");
    audio_take_ui_cue();
    tap_button('t');
    require(audio_take_ui_cue() == AUDIO_CUE_SEND, "word picker submission did not cue Send");
    finish_command("put clear sphere on diamon stand");
    require(z_parent(31) != chapters[here.chapter].player, "the command did not put the sphere on the stand");
}

void check_command_keyboard(void) {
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
    audio_take_ui_cue();
    tap_button('<');
    require(audio_take_ui_cue() == AUDIO_CUE_NONE, "blocked move played a cue");
    tap_button('a');
    require(!strcmp(keyboard.text, "a"), "A did not type the selected key");
    tap_button('b');
    require(!keyboard.length && audio_take_ui_cue() == AUDIO_CUE_MOVE, "B did not erase the letter");
    tap_button('a');
    for (unsigned i = 0; i < 5; i++) tap_button('>');
    for (unsigned i = 0; i < 3; i++) tap_button('d');
    require(keyboard.cursor == KEYBOARD_SPACE, "Down did not reach Space");
    tap_button('a');
    require(!strcmp(keyboard.text, "a "), "Space failed");
    tap_button('d');
    require(keyboard.cursor == KEYBOARD_DELETE, "Down did not reach Delete");
    tap_button('a');
    require(!strcmp(keyboard.text, "a"), "Delete failed");
    tap_button('<');
    tap_button('a');
    require(keyboard.symbols, "symbols did not open");
    tap_button('a');
    for (unsigned i = 0; i < 5; i++) tap_button('>');
    tap_button('a');
    tap_button('b');
    require(!keyboard.symbols && !strcmp(keyboard.text, "a1."), "symbols did not preserve draft");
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
    expect_screen(COMMAND);
    require(!status.busy && audio_take_ui_cue() == AUDIO_CUE_NONE, "Start sent an empty draft");
    update(KEY_B);
    tap_button('t');
}

void check_content_clipping(void) {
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

void check_crowded_contents(void) {
    static Color before[SCREEN_H][SCREEN_W];
    static const struct {
        unsigned room, container, slots, left, top, right, bottom;
    } cases[] = {
        {75, 197, 40, 154, 18, 204, 44},
        {40, 208, 18, 56, 66, 184, 90}, // Full-size cargo between the boat's side tubes.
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

void check_layout_pixels(void) {
    fixture = "Pause drawer pixels";
    fixture_line = 0;
    start_story(0, 7);
    tap_button('t');
    expect_screen(PAUSE);
    for (unsigned tab = 0; tab < PAUSE_TAB_COUNT; tab++) {
        unsigned last = (pause_counts[tab] - 1) & ~1u;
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
    require(frame_has_label(60, 109, "Pause: save, map and hints", UI_PAPER),
            "last controls row was clipped");
    require(footer_has("Back", UI_PAPER) && footer_has("Tabs", UI_PAPER),
            "controls text displaced the footer");

    static const char *const clues[] = {"First clue.",
        ("First line.\nSecond line.\nThird line.\nFourth line.\nFifth line.\n"
         "Sixth line.\nSeventh line.\nEighth line.\nNinth line."), "Third clue."};
    static const HintEntry topic = {.title = "Long clue", .clues = clues, .count = 3};
    hint_topic = &topic;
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

void check_jewel_cage_pixels(void) {
    fixture = "jewel cage layers";
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-16-lit.sav");
    require(here.room_object == ZORK3_JEWEL_947, "wrong jewel room checkpoint");
    const Color *art = story_scene(2, here.room_name);
    Targets jewels = {.id = {61, 111, 174, 180}, .count = 4};
    scene_rows(ART_Y, art + 10 * SCREEN_W, ART_HEIGHT);
    draw_room_details(2, here.room_object, art, &jewels, 0);
    bool visible_jewel = false;
    for (int y = 61; y <= 71; y++)
        for (int x = 115; x <= 148; x++) {
            Color original = art[(y - 5) * SCREEN_W + x];
            Color actual = visual_qa_pixel(x, y);
            if (x <= 117 || (x >= 126 && x <= 128) || (x >= 139 && x <= 141))
                require(actual == original, "jewel painted over a foreground cage bar");
            else if (actual != original) visible_jewel = true;
        }
    require(visible_jewel, "cage test showed no jewel pixels");
}

void check_verified_primary_menu(void) {
    fixture = "verified primary menu";
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/route-75-lit.sav");
    pick_object(100);
    require(nav.screen == VERBS && !menu_filter_running && !story_menu_filter_active(),
            "verified wooden door menu started a probe");
    require(action_count == 4 && action_list[3].kind == SHOW_CATEGORIES,
            "verified wooden door menu did not include all rows");

    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-finish/re-audit/route-16-lit.sav");
    char reply[256];
    unsigned parent = 0;
    require(z_probe_with_room_and_parent("take table", reply, sizeof(reply), 20000, 178, NULL, &parent) &&
            parent == 16, "Gazebo table changed parent after Take");
    pick_object(178);
    require(nav.screen == VERBS && !menu_filter_running && !story_menu_filter_active(),
            "fixed Gazebo table started an unnecessary probe");
    require(action_count == 3 && action_list[2].kind == SHOW_CATEGORIES,
            "Gazebo table did not keep its three verified rows");
    back_out();
}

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
void check_prepared_menus(void) {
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

// A menu the route audit recorded opens whole, and settling changes nothing.
static void expect_preview(unsigned object) {
    Action first[MAX_ACTIONS];
    pick_object(object);
    require(nav.screen == VERBS && menu_filter_running && story_menu_filter_previewed(),
            "a recorded menu was not previewed");
    unsigned count = action_count;
    for (unsigned i = 0; i < count; i++) first[i] = action_list[i];
    render();
    static Color opened[SCREEN_H][SCREEN_W];
    for (int y = 0; y < SCREEN_H; y++)
        for (int x = 0; x < SCREEN_W; x++) opened[y][x] = visual_qa_pixel(x, y);
    for (unsigned n = 0; menu_filter_running && n < 2048; n++) step_primary_menu_filter();
    require(!menu_filter_running && action_count == count, "settling a previewed menu changed its length");
    for (unsigned i = 0; i < count; i++)
        require(action_equal(first[i], action_list[i]), "settling a previewed menu changed a row");
    render();
    for (int y = 0; y < SCREEN_H; y++)
        for (int x = 0; x < SCREEN_W; x++)
            require(opened[y][x] == visual_qa_pixel(x, y), "settling a previewed menu redrew it differently");
}

void check_menu_previews(void) {
    fixture = "menu previews";
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-5-lit.sav");
    expect_preview(120); // The gold machine's button.
    // Whether the closed door offers Open depends on a hidden flag, so it may not guess.
    back_out();
    pick_object(ZORK3_WOODEN_DOOR_82);
    require(menu_filter_running && !story_menu_filter_previewed(), "an uncertain menu was previewed");
    start_story(0, 7);
    send_command("open mailbox"); finish_turn();
    send_command("take leaflet"); finish_turn();
    expect_preview(76);
    puts("Menu previews passed.");
}

void check_filter_finishes_while_picker_open(void) {
    fixture = "filter under picker";
    start_story(0, 7);
    // The nest alone, in hand, is not a recorded menu, so its rows arrive in turn.
    static const char *const walk[] = {"north", "north", "up", "take nest"};
    for (unsigned i = 0; i < sizeof walk / sizeof *walk; i++) { send_command(walk[i]); finish_turn(); }
    pick_object(135);
    require(nav.screen == VERBS && menu_filter_running && !story_menu_filter_previewed(),
            "nest menu did not start filtering");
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
        require(!z_probe_menu_is_live(), "nest filter left live probe state");
        require(z_probe_menu_state_is_base(), "nest filter left speculative story state");
        render();
        require(z_probe_menu_state_is_base(), "render exposed speculative story state");
    }
    require(frames < 32, "primary filter processed only one step per frame");
    require(!menu_filter_running && !story_menu_filter_active(), "filter did not finish under the picker");
    back_out();
    require(nav.screen == VERBS, "picker did not return to the action menu");
    require(action_count > early_count, "returned menu kept the early progressive list");
    require(action_count == 7, "returned menu is not the full filtered list");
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

void check_dpad_repeat_across_screen(void) {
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

// Text set out in lines, like the black book's commandment, hangs a line's wrapped
// rest so each line's first letter stays in one column. Only text the player
// read is set out that way: prose and room descriptions never hang.
static bool any_row_hangs(const char *text, bool verse, unsigned *rows) {
    bool hung = false;
    *rows = 0;
    for (const char *line = text; *line;) {
        const char *end;
        int indent;
        line = story_wrap_line(text, line, 224, verse, &end, &indent);
        if (indent) hung = true;
        ++*rows;
    }
    return hung;
}

void check_story_text_hangs_verse(void) {
    fixture = "story text hangs verse";
    unsigned rows;
    const char *kitchen =
        "Kitchen\nYou are in the kitchen of the white house. A table seems to have been used recently for the "
        "preparation of food. A passage leads to the west and a dark staircase can be seen leading upward. A dark "
        "chimney leads down and to the east is a small window which is open.\n";
    require(!any_row_hangs(kitchen, true, &rows) && rows > 4, "the Kitchen's description hung its wrapped rows");
    // A room of short paragraphs and item lines reads like verse to the line rule,
    // so a room description must not ask for it.
    const char *aquarium =
        "Aquarium Room\nHere a dark hallway turns a corner. To the south is a dark room, to the east is fitful "
        "light.\nFilling the northern half of the room is a huge aquarium.\nThe aquarium contains:\n  A baby sea serpent";
    require(any_row_hangs(aquarium, true, &rows), "the line rule no longer sees the Aquarium Room as lines");
    require(!any_row_hangs(aquarium, false, &rows), "the Aquarium Room's description hung its wrapped rows");
    require(command_reads("read black book") && command_reads("Read plaque") && !command_reads("ready") &&
            !command_reads("look") && !command_reads("bread"), "command_reads misjudged a command");
    replay_route_commands(0, "tests/fixtures/zork1-button-route.tsv", 7, "read black book", 1);
    fixture = "story text hangs verse";
    require(!response_is_reading, "a room reply was marked as reading");
    award_command("read black book");
    require(strstr(response, "Oh ye who go about saying unto each:") != NULL, "the black book was not read");
    require(response_is_reading, "the black book's reply was not marked as reading");
    require(any_row_hangs(response, true, &rows), "the black book's commandment did not hang its wrapped lines");
    const char *line = response;
    for (const char *end; *line;) {
        int indent;
        const char *next = story_wrap_line(response, line, 224, true, &end, &indent);
        if (!strncmp(line, "Commandment", 11)) require(!indent, "the commandment's title hung");
        if (!strncmp(line, "the gods?", 9)) require(indent, "a commandment line's wrapped rest did not hang");
        line = next;
    }
}

// Difficulty rows an option ignores in this chapter (the thief outside Zork I,
// forgiving deaths in Zork III) are dimmed with a note, and the cursor and A skip them.
void check_chapter_difficulty_rows(void) {
    fixture = "difficulty rows per chapter";
    static const unsigned seeds[] = {7, 4372, 15};
    enum { THIEF_ROW = 4, FORGIVING_ROW = 7 };
    require(difficulty_choices[THIEF_ROW].option == DIFFICULTY_THIEF &&
            difficulty_choices[FORGIVING_ROW].option == DIFFICULTY_FORGIVING_DEATHS, "difficulty rows moved");
    for (unsigned chapter = 0; chapter < CHAPTERS; chapter++) {
        start_story(chapter, seeds[chapter]);
        z_set_difficulty(0);
        save_write_difficulty(SRAM, 0);
        open_pause_row(PAUSE_DIFFICULTY_ROW);
        expect_screen(DIFFICULTY_SETTINGS);
        bool thief = chapter == 0, forgiving = chapter != 2;
        require(difficulty_row_applies(THIEF_ROW) == thief && difficulty_row_applies(FORGIVING_ROW) == forgiving,
                "difficulty rows applied to the wrong chapters");
        unsigned visited = 0;
        for (unsigned i = 0; i < DIFFICULTY_COUNT; i++) {
            visited |= 1u << nav.selected;
            tap_button('d');
        }
        require(((visited >> THIEF_ROW) & 1) == thief && ((visited >> FORGIVING_ROW) & 1) == forgiving,
                "the cursor did not step over the rows this chapter ignores");
        if (!thief) {
            nav.selected = THIEF_ROW;
            tap_button('a');
            require(z_difficulty() == 0, "A toggled an option this chapter ignores");
            render();
            require(frame_has_label(30, 20 + THIEF_ROW * 20 + 11, "Only in Zork I.", UI_DIM) &&
                    frame_has_label(30, 20 + THIEF_ROW * 20 + 2, difficulty_choices[THIEF_ROW].name, UI_DIM),
                    "Gentler thief was not dimmed with its chapter");
        }
        tap_button('b');
        tap_button('t');
    }
}

// The right of a header names the screen it was opened from.
void check_header_origins(void) {
    fixture = "header origins";
    start_story(1, 4372);
    open_pause_row(PAUSE_AWARDS_ROW);
    expect_screen(ACHIEVEMENTS);
    render();
    require(frame_has_label(233 - label_width("Game"), 4, "Game", UI_DIM) &&
            frame_has_label(8, 21, "Zork II: The Wizard of Frobozz", UI_GOLD),
            "Achievements from Pause did not name the Game tab and the chapter");
    tap_button('b');
    tap_button('t');
    tap_button('u');
    expect_screen(PATHS);
    tap_button('s');
    expect_screen(MAP);
    render();
    require(frame_has_label(233 - label_width("Paths"), 4, "Paths", UI_DIM), "the map from Paths did not say Paths");
    tap_button('b');
    expect_screen(PATHS);
    tap_button('b');
    open_pause_row(4);
    expect_screen(MAP);
    render();
    require(frame_has_label(233 - label_width("Story"), 4, "Story", UI_DIM), "the map from Pause did not say Story");
    tap_button('t');
    open_room_actions();
    room_option("Speak...");
    tap_button('a');
    expect_screen(SPEECH);
    render();
    require(frame_has_label(233 - label_width("Speak"), 4, "Speak", UI_DIM), "Say did not name Speak");
    for (unsigned i = 0; i < 4 && nav.screen != EXPLORE; i++) tap_button('b');
}

static void open_named_target(const char *want, bool bag) {
    for (unsigned i = 0; i < 8 && nav.screen != EXPLORE; i++) tap_button('b');
    expect_screen(EXPLORE);
    if (bag) tap_button('s');
    else {
        open_room_actions();
        room_option("Nearby objects");
    }
    const Targets *list = bag ? &carried : &here.nearby;
    unsigned row = 0;
    for (; row < list->count; row++) {
        char name[Z_NAME_MAX];
        story_name(here.chapter, list->id[row], name);
        if (!strcmp(name, want)) break;
    }
    require(row < list->count, "the target for the sentence title was missing");
    select_row(row);
    tap_button('a');
    expect_screen(VERBS);
}

static void select_action_named(const char *want) {
    unsigned row = 0;
    while (row < action_count && strcmp(action_list[row].name, want)) row++;
    require(row < action_count, "the action for the sentence title was missing");
    select_row(row);
    render();
}

static bool title_reads(int x, int y, const char *before, const char *middle, Color middle_color) {
    return frame_has_label(x, y, before, UI_GOLD) &&
           frame_has_label(x + label_width(before), y, middle, middle_color);
}

// Menu titles show the command being built: chosen words in gold, the highlighted
// choice in paper, and "..." where a later menu fills the gap.
void check_menu_sentence_titles(void) {
    fixture = "menu sentence titles";
    fixture_line = 0;
    replay_route_commands(0, "tests/fixtures/zork1-button-route.tsv", 7, "open gold coffin", 1);
    open_named_target("Torch", true);
    select_action_named("Examine");
    require(frame_has_label(8, TEXT_Y + 3, "Examine torch", UI_PAPER), "a direct action's title was not its command");
    select_action_named("Put in...");
    require(title_reads(8, TEXT_Y + 3, "Put torch in ", "...", UI_DIM), "a picker row did not leave a gap");
    tap_button('a');
    expect_screen(SECOND_OBJECT);
    for (unsigned row = 0; row < second.count; row++) {
        char name[Z_NAME_MAX];
        story_name(here.chapter, second.id[row], name);
        if (strcmp(name, "Gold coffin")) continue;
        select_row(row);
        render();
    }
    require(title_reads(8, TEXT_Y + 3, "Put torch in ", "gold coffin", UI_PAPER),
            "the highlighted target did not fill the title's gap");

    replay_route_commands(1, "tests/fixtures/zork2-button-route.tsv", 4372, "robot, go East", 1);
    open_named_target("Robot", false);
    select_action_named("Give orders...");
    require(title_reads(8, TEXT_Y + 3, "Robot, ", "...", UI_DIM), "Give orders did not name who is ordered");
    tap_button('a');
    expect_screen(ORDERS_MENU);
    select_action_named("Go toward...");
    require(title_reads(8, TEXT_Y + 3, "Robot, go ", "...", UI_DIM), "an order picker did not leave a gap");
    tap_button('a');
    expect_screen(HEADING);
    select_row(1);
    render();
    require(title_reads(8, TEXT_Y + 3, "Robot, go ", "east", UI_PAPER), "the highlighted direction did not fill the gap");

    replay_route_commands(2, "tests/fixtures/zork3-button-route.tsv", 15, "master, turn dial to 6", 1);
    open_named_target("Dungeon master", false);
    select_action_named("Give orders...");
    tap_button('a');
    select_action_named("Turn dial...");
    tap_button('a');
    expect_screen(DIAL);
    tap_button('u');
    render();
    char digit[8];
    number(digit, (int)dial_value(&dial));
    require(title_reads(12, 33, "Master, turn dial to ", digit, UI_PAPER), "the dial did not show its order");
    for (unsigned i = 0; i < 8 && nav.screen != EXPLORE; i++) tap_button('b');
    puts("Menu titles showed the command being built.");
}

// Push toward... on the time machine lists only the exits it can roll along,
// and the menu leaves it out while the player sits inside.
static void expect_push_headings(const char *stop, const uint8_t *want, unsigned count) {
    replay_route_commands(2, "tests/fixtures/zork3-button-route.tsv", 15, stop, 1);
    open_named_target("Gold machine", false);
    select_action_named("Push toward...");
    tap_button('a');
    expect_screen(HEADING);
    require(list_count() == count, "Push toward listed headings the machine cannot take");
    for (unsigned i = 0; i < count; i++)
        require(heading_options[i] == want[i], "Push toward listed the wrong heading");
}

void check_push_headings(void) {
    fixture = "time machine push headings";
    static const uint8_t technology[] = {GRAPH_DIR_SOUTH};
    static const uint8_t entrance[] = {GRAPH_DIR_NORTH, GRAPH_DIR_EAST, GRAPH_DIR_SOUTH, GRAPH_DIR_WEST};
    static const uint8_t jewel[] = {GRAPH_DIR_WEST};
    expect_push_headings("push gold machine South", technology, 1);
    expect_push_headings("push gold machine East", entrance, 4);
    expect_push_headings("enter gold machine", jewel, 1);
    replay_route_commands(2, "tests/fixtures/zork3-button-route.tsv", 15, "set dial to 776", 1);
    open_named_target("Gold machine", false);
    for (unsigned row = 0; row < action_count; row++)
        require(action_list[row].kind != PICK_DIRECTION, "Push toward showed while the player sat in the machine");
    for (unsigned i = 0; i < 8 && nav.screen != EXPLORE; i++) tap_button('b');
    puts("Push toward listed only the time machine's exits, and none from inside it.");
}

// Controls names each path color in that color.
void check_path_legend_colors(void) {
    fixture = "path legend colors";
    static const struct { const char *name; Color color; } legends[] = {
        {"Diagonals", UI_GOLD}, {"Teal", UI_BACK}, {"Dim", UI_DIM}
    };
    start_story(0, 7);
    open_pause_row(7);
    expect_screen(CONTROLS);
    tap_button('r');
    render();
    for (unsigned i = 0; i < 3; i++)
        require(frame_has_label(51 - label_width(legends[i].name), 37 + (4 + (int)i) * 12, legends[i].name,
                                legends[i].color), "a path legend is not in the color it names");
    require(frame_has_label(60, 37 + 6 * 12, "Exit that never opens", UI_PAPER), "Dim's meaning was not shown");
    // The top bar uses them the same way: the boarded door (E) never opens.
    require(always_refused(0, here.room_object, 1) && !always_refused(0, here.room_object, 0),
            "West of House's exits changed");
}

// "Taken.", "Opened." and "Closed." name the item, since the focus row above it can name another
// object. Text that runs on marks that there is more.
void check_named_replies_and_more(void) {
    fixture = "named replies and more marker";
    enum { REPLY_Y = TEXT_Y + 15, LAST_Y = REPLY_Y + 30 };
    start_story(0, 7);
    award_command("open mailbox");
    award_command("take leaflet");
    render();
    require(frame_has_label(8, REPLY_Y, "Leaflet taken.", UI_PAPER), "a pickup did not name the item");
    require(text_equal(response, "Taken.") && text_equal(transcript_last_reply(), "Taken."),
            "naming the item changed the story's words");
    open_pause_row(2);
    accept_save_replacement();
    award_command("drop leaflet");
    render();
    require(frame_has_label(8, REPLY_Y, "Dropped.", UI_PAPER), "another reply was reworded");
    restore_saved_game();
    finish_turn();
    render();
    require(frame_has_label(8, REPLY_Y, "Leaflet taken.", UI_PAPER), "a restored pickup lost its item");
    award_command("close mailbox");
    render();
    require(frame_has_label(8, REPLY_Y, "Small mailbox closed.", UI_PAPER), "closing did not name the object");
    award_command("open mailbox");
    render();
    require(frame_has_label(8, REPLY_Y, "Small mailbox opened.", UI_PAPER) && text_equal(response, "Opened."),
            "opening did not name the object");
    award_command("look");
    award_command("drop leaflet");
    award_command("get leaflet");
    render();
    require(frame_has_label(8, REPLY_Y, "Leaflet taken.", UI_PAPER), "a typed pickup did not name the item");
    // Someone else's pickup keeps the story's words.
    strcpy(reply_command, "robot, take leaflet");
    render();
    require(frame_has_label(8, REPLY_Y, "Taken.", UI_PAPER), "an order named the player's item");

    award_command("read leaflet");
    require(page_count > 1, "the leaflet no longer needs a second page");
    render();
    require(visual_qa_pixel(233, LAST_Y + 3) == UI_GOLD, "a page with more to read had no marker");
    while (page + 1 < page_count) tap_button('>');
    render();
    require(visual_qa_pixel(233, LAST_Y + 3) != UI_GOLD, "the last page still promised more");
}

// The direct object global names the right thing in every chapter.
void check_direct_object_globals(void) {
    fixture = "direct object globals";
    static const char *const nouns[] = {"mailbox", "lamp", "lamp"}, *const names[] = {"mailbox", "lantern", "lantern"};
    for (unsigned game = 0; game < CHAPTERS; game++) {
        start_story(game, 7);
        char command[COMMAND_SIZE] = "examine ", name[Z_NAME_MAX];
        strcat(command, nouns[game]);
        award_command(command);
        unsigned object = z_global(chapter_rules[game].direct_object);
        require(object && object <= z_object_count(), "a command left no direct object");
        story_name(game, object, name);
        require(text_has(name, names[game]), "the direct object was not the one named");
        award_command("look");
        require(!z_global(chapter_rules[game].direct_object), "a bare command kept a direct object");
    }
}

// Focus is dimmed where L and R have nothing to reach, as in the dark Attic.
void check_focus_hint_dims(void) {
    fixture = "focus hint dims";
    start_story(0, 7);
    render();
    require(here.nearby.count && footer_has("Focus", UI_PAPER), "Focus was dimmed beside the mailbox");
    static const char *const steps[] = {"south", "east", "open window", "enter window", "up"};
    for (unsigned i = 0; i < sizeof(steps) / sizeof(steps[0]); i++) award_command(steps[i]);
    render();
    require(here.dark && !here.nearby.count, "the Attic was not dark and empty");
    require(footer_has("Focus", UI_DIM) && footer_has("Act", UI_PAPER), "Focus was not dimmed in the dark");
    unsigned before = focus;
    tap_button('r');
    expect_screen(EXPLORE);
    require(focus == before, "R focused something in the dark");
}

// Select and B do the same thing at every step of Say and Enter command.
void check_say_matches_command_buttons(void) {
    fixture = "Say and Enter command buttons";
    enum { STEPS = 6 };
    static const char *const hints[STEPS][2] = {
        {"Back", "Words"}, {"Del", "Words"}, {"Back", NULL}, {"Del", "Words"}, {"Back", "Words"}, {NULL, NULL}
    };
    static const char presses[STEPS] = {'a', 's', 's', 'b', 'b', 0};
    for (unsigned speaking = 0; speaking < 2; speaking++) {
        start_story(0, 7);
        if (speaking) {
            open_room_actions();
            room_option("Speak...");
            tap_button('a');
            expect_screen(SPEECH);
        } else open_command(EXPLORE);
        for (unsigned i = 0; hints[i][0]; i++) {
            render();
            require(footer_has(hints[i][0], UI_PAPER), "B was labeled differently");
            require(!hints[i][1] || footer_has(hints[i][1], UI_PAPER), "Select was labeled differently");
            require(keyboard.browsing == (i == 2), "Select did not switch between keys and words");
            require(keyboard.length == (i >= 1 && i <= 3), "B did not delete a letter");
            tap_button(presses[i]);
        }
        expect_screen(speaking ? SPEAK : EXPLORE);
    }
}
