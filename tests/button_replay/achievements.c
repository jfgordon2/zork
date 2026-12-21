// Achievement triggers, reveals and persistence.

#include "button_replay.h"
#include "story/zork1/ids.h"
#include "story/zork2/ids.h"
#include "story/zork3/ids.h"

void check_achievement_routes(void) {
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
    require(world.notes & ZORK2_NOTE_WHITE_BOOK_READ, "reading the white book did not record the clue");
    restore_checkpoint(1, menhir);
    // Carry the clue from the real reading turn into the distant casting checkpoint.
    world.notes |= ZORK2_NOTE_WHITE_BOOK_READ;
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

void check_achievement_alternatives(void) {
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

void check_achievement_wrong_moves(void) {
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
    require(!zork1_cyclops_clue_read(), "the Cyclops checkpoint had already read the clue");
    award_command("ulysses");
    require(!award_earned(Z1_THE_ALTARS_LESSON), "the Cyclops name awarded the lesson without the clue");
    // Once listed, the unearned lesson reads "Clue found"; other awards keep the usual status.
    require(text_equal(chapter_rules[0].award_status(Z1_THE_ALTARS_LESSON), "Clue found") &&
            !chapter_rules[0].award_status(Z1_THE_RAINBOW_ROAD) && !chapter_rules[1].award_status &&
            !chapter_rules[2].award_status, "only The Altar's Lesson has its own status before it is earned");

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

void check_achievement_reveals(void) {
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

void check_achievement_persistence(void) {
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
    for (const char *ch = "look"; *ch; ch++) {
        keyboard.cursor = *ch - 'a';
        update(KEY_A);
    }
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

void check_trilogy_achievements(void) {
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
