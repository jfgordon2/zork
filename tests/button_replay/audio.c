// Music and sound cues.

#include "button_replay.h"
#include "story/zork1/ids.h"

void check_audio_settings(void) {
    fixture = "pause audio controls";
    start_story(0, 7);
    qa_sram[SRAM_SIZE - 1] = 0xff; // Blank SRAM's preference byte.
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
    accept_save_replacement();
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

void check_scene_music(void) {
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

void check_loud_room_audio(void) {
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

void check_story_audio(void) {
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
