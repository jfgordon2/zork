#include "button_replay.h"
#include "ui/control_tips.h"

static void check_tip_storage(void) {
    // An original-format record at sequence 255, with one achievement.
    static uint8_t sram[SRAM_SIZE];
    uint8_t *record = sram + 0x7800;
    record[0] = 0x41;
    record[1] = 0x43;
    record[2] = 1;
    record[4] = 255;
    record[8] = 1;
    uint32_t sum = fnv1a(FNV_OFFSET, record + 2, 14);
    for (unsigned i = 0; i < 4; i++) record[16 + i] = sum >> (8 * i);
    uint8_t ledger[ACHIEVEMENT_LEDGER_BYTES];
    require(!save_read_tips(sram) && save_write_tips(sram, 0x812004), "could not upgrade tip preferences");
    save_read_achievements(sram, ledger);
    require(ledger[0] == 1 && save_read_tips(sram) == 0x812004, "tip update lost a legacy achievement");
    ledger[0] |= 2;
    require(save_write_achievements(sram, ledger) && save_read_tips(sram) == 0x812004,
            "an achievement erased tip settings");
    record[8] ^= 1;
    save_read_achievements(sram, ledger);
    require(ledger[0] == 1 && save_read_tips(sram) == 0x812004, "damaged record did not fall back");
}

static void check_tips(void) {
    // Paging counts as learned: an opening of two pages would show its tip first.
    require(save_write_tips(qa_sram, 0x404040), "could not reset test tips");
    for (unsigned game = 0; game < CHAPTERS; game++) {
        start_story(game, 7);
        render();
        require(visual_qa_pixel(120, 20) == UI_LINE, "no opening tip");
        tap_button('r');
        require(save_read_tips(qa_sram) & (1u << (8 * game)), "focusing did not teach the control");
        render();
        bool expired = false;
        for (unsigned i = 0; i < 240; i++) expired |= control_tips_tick(qa_sram);
        require(expired && !control_tips_tick(qa_sram), "tip did not expire once");
        render();
        require(!control_tips_tick(qa_sram), "a redraw restarted the tip");
        control_tips_load(qa_sram);
        open_pause_row(PAUSE_TIPS_ROW);
        require(!control_tips_enabled(), "tip switch did not turn off");
        control_tips_load(qa_sram);
        require(!control_tips_enabled(), "tip switch was not saved");
        tap_button('a');
        require(control_tips_enabled(), "tip switch did not turn on");
        tap_button('t');
        require((save_read_tips(qa_sram) >> (8 * game) & 3) == 3, "toggling lost this chapter's tips");
    }
    require((save_read_tips(qa_sram) & 0x030303) == 0x030303, "chapters overwrote one another's tips");
}

// Text that runs past one page teaches Left and Right before anything else.
static void check_page_tip(void) {
    enum { PAGE_TIP_BIT = 1 << 6 };
    require(save_write_tips(qa_sram, 0), "could not reset test tips");
    control_tips_load(qa_sram);
    start_story(0, 7);
    award_command("open mailbox");
    award_command("wait");
    tap_button('>');
    require(page_count == 1 && !(save_read_tips(qa_sram) & PAGE_TIP_BIT), "one page taught paging");
    award_command("take leaflet");
    award_command("read leaflet");
    require(page_count > 1, "the leaflet no longer needs a second page");
    control_tips_reset();
    render();
    bool expired = false;
    for (unsigned i = 0; i < 240; i++) expired |= control_tips_tick(qa_sram);
    require(expired && (save_read_tips(qa_sram) & PAGE_TIP_BIT), "a second page did not show its tip");
    require(save_write_tips(qa_sram, 0), "could not reset test tips");
    control_tips_load(qa_sram);
    tap_button('>');
    require(page == 1 && (save_read_tips(qa_sram) & PAGE_TIP_BIT), "turning the page did not teach it");

    // A tip hidden early by another button doesn't come back in this chapter,
    // even after a reload, but each other chapter still shows it once.
    require(save_write_tips(qa_sram, 0x3F3F3F), "could not reset test tips");
    for (unsigned game = 0; game < CHAPTERS; game++) {
        start_story(game, 7);
        page_count = 2;
        control_tips_reset();
        render();
        require(control_tips_showing(), "a chapter did not show its page tip");
        control_tips_input(qa_sram, KEY_B);
        render();
        require(!control_tips_showing(), "a hidden page tip came back");
        control_tips_load(qa_sram);
        render();
        require(!control_tips_showing(), "a page tip came back after a reload");
    }
    require(save_write_tips(qa_sram, 0x030303), "could not restore test tips");
    control_tips_load(qa_sram);
}

static void check_pause_scene(void) {
    static Color scene[ART_HEIGHT][SCREEN_W];
    // Tips overlay the scene in gameplay only.
    bool tips = control_tips_enabled();
    if (tips) require(control_tips_toggle(qa_sram), "could not hide tips for scene comparison");
    for (unsigned game = 0; game < CHAPTERS; game++) {
        start_story(game, 7);
        focus = here.nearby.count;
        render();
        for (int y = 0; y < ART_HEIGHT; y++)
            for (int x = 0; x < SCREEN_W; x++)
                scene[y][x] = visual_qa_pixel(x, ART_Y + y);
        for (unsigned i = 0; i < 2; i++) {
            tap_button('t');
            expect_screen(i ? EXPLORE : PAUSE);
            render();
            for (int y = 0; y < ART_HEIGHT; y++)
                for (int x = 0; x < SCREEN_W; x++)
                    require(scene[y][x] == visual_qa_pixel(x, ART_Y + y),
                            "Start changed the room artwork");
        }
    }
    if (tips) require(control_tips_toggle(qa_sram), "could not restore tips");
}

static void check_map_shortcut(void) {
    for (unsigned game = 0; game < CHAPTERS; game++) {
        start_story(game, 7);
        unsigned moves = z_global(Z_GLOBAL_MOVES);
        tap_button('u');
        tap_button('d');
        unsigned row = nav.selected;
        render();
        require(!footer_overflowed && footer_has("Map", UI_PAPER), "Paths lost its map shortcut");
        tap_button('s');
        expect_screen(MAP);
        tap_button('b');
        expect_screen(PATHS);
        require(nav.selected == row, "Back from the map lost the selected path");
        tap_button('s');
        tap_button('t');
        expect_screen(PATHS);
        tap_button('b');
        open_pause_row(4);
        expect_screen(MAP);
        tap_button('b');
        require(nav.screen == PAUSE && nav.selected == 4, "regular map opened the wrong return menu");
        require(z_global(Z_GLOBAL_MOVES) == moves, "map shortcut spent a turn");
    }
}

static void check_word_paging(void) {
    for (unsigned game = 0; game < CHAPTERS; game++) {
        start_story(game, 7);
        open_room_actions();
        room_option("Enter command...");
        append_picker_word("open");
        focus_command_letter('g' - 'a');
        tap_button('>');
        require(keyboard.browsing, "Right did not enter words");
        tap_button('d');
        require(keyboard.word == 1, "Down did not select the next word");
        tap_button('u');
        tap_button('<');
        require(!keyboard.browsing && keyboard.cursor == 6 && !keyboard.word, "Left lost the key");
        focus_command_letter(0);
        require(keyboard.word_count > KEYBOARD_ROWS, "need multiple pages of A words");
        tap_button('r');
        require(keyboard.word == KEYBOARD_ROWS, "R did not advance the preview");
        tap_button('s');
        render();
        require(keyboard.browsing && !footer_overflowed, "word list failed to open");
        tap_button('l');
        require(!keyboard.word, "L did not return to the first page");
        tap_button('l');
        require(keyboard.word == (keyboard.word_count - 1) / KEYBOARD_ROWS * KEYBOARD_ROWS,
                "L did not wrap to the final page");
        tap_button('r');
        require(!keyboard.word, "R did not wrap to the first page");
        tap_button('b');
        require(!keyboard.browsing && !strcmp(keyboard.text, "open"), "B lost the draft");
    }
}

static void check_prefix_completion(void) {
    for (unsigned game = 0; game < CHAPTERS; game++) {
        start_story(game, 7);
        open_room_actions();
        room_option("Enter command...");
        focus_command_letter('o' - 'a');
        tap_button('a');
        unsigned count = keyboard.word_count;
        tap_button('>');
        require(keyboard.cursor == 'p' - 'a' && keyboard.letter == 'o' - 'a' &&
                keyboard.word_count == count, "moving to P lost the O words");
        tap_button('a');
        require(keyboard.word_count && keyboard.word_count < count, "OP did not narrow results");
        unsigned open_row = keyboard.word_count;
        for (unsigned i = 0; i < keyboard.word_count; i++) {
            char word[Z_WORD_MAX];
            keyboard_word(&keyboard, i, word);
            require(word[0] == 'o' && word[1] == 'p', "unrelated OP suggestion");
            if (!strcmp(word, "open")) open_row = i;
        }
        require(open_row < keyboard.word_count, "open missing from OP results");
        focus_command_letter('z' - 'a');
        tap_button('a');
        tap_button('s');
        require(!keyboard.word_count && !keyboard.browsing, "OPZ offered unrelated words");
        tap_button('b');
        tap_button('>'); // Space
        tap_button('>'); // word list
        require(keyboard.browsing && keyboard.prefix_length == 2, "lost OP crossing the grid");
        for (unsigned i = 0; i < open_row; i++) tap_button('d');
        tap_button('a');
        require(!strcmp(keyboard.text, "open") && !keyboard.prefix_length, "OP completion failed");
        focus_command_letter('m' - 'a');
        tap_button('a');
        tap_button('d');
        tap_button('d');
        tap_button('a');
        focus_command_letter('p' - 'a');
        require(!strcmp(keyboard.text, "open m ") && keyboard.letter == 'p' - 'a',
                "Space did not release the prefix");
        tap_button('b');
        require(keyboard.letter == 'm' - 'a' && keyboard.prefix_length == 1,
                "deleting Space did not restore M matches");
    }
}

static void check_mixed_commands(void) {
    start_story(0, 7);
    open_room_actions();
    room_option("Enter command...");
    append_picker_word("open");
    for (const char *p = "mailbox"; *p; p++) {
        focus_command_letter(*p - 'a');
        tap_button('a');
    }
    require(!strcmp(keyboard.text, "open mailbox"), "missing automatic space");
    tap_button('s');
    update(KEY_START);
    finish_command("open mailbox");
    require(award_attempt & ATTEMPT_TYPED_COMMAND, "Words hid a typed submission");

    start_story(0, 7);
    update(KEY_START);
    select_row(6);
    update(KEY_A);
    expect_screen(COMMAND);
    append_picker_word("open");
    append_picker_word("mailbox");
    update(KEY_START);
    finish_command("open mailbox");
    require(award_attempt & ATTEMPT_TYPED_COMMAND, "words picked in Enter command kept Controller in Hand");
}

void check_new_controls(void) {
    fixture = "control tips and shared command editor";
    check_tip_storage();
    check_tips();
    check_page_tip();
    check_pause_scene();
    check_map_shortcut();
    check_word_paging();
    check_prefix_completion();
    check_mixed_commands();
    puts("Control tips, legacy achievements, Paths shortcut and mixed command entry passed.");
}
