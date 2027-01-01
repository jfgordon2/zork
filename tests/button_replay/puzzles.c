// Story puzzles and objects driven through the menus, and the difficulty options that change them.

#include "button_replay.h"
#include "interaction_internal.h"
#include "story/zork1/ids.h"
#include "story/zork2/ids.h"
#include "story/screens.h"
#include "story/zork3/ids.h"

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

static bool command_word_offered(unsigned letter, const char *expected) {
    focus_command_letter(letter);
    for (unsigned i = 0; i < keyboard.word_count; i++) {
        char word[Z_WORD_MAX];
        keyboard_word(&keyboard, i, word);
        if (!strcmp(word, expected)) return true;
    }
    return false;
}

static void check_clue_word(const char *word, bool visible) {
    open_room_actions();
    room_option("Enter command...");
    require(command_word_offered(word[0] - 'a', word) == visible, "Cyclops name visibility did not match the clue state");
    tap_button('b');
    expect_screen(ROOM_ACTIONS);
    for (unsigned row = 0; row < 2; row++) { // Say and Answer
        room_option("Speak...");
        select_row(row);
        tap_button('a');
        expect_screen(SPEECH);
        require(command_word_offered(word[0] - 'a', word) == visible,
                "Speak's Cyclops name visibility did not match the clue state");
        tap_button('b');
        expect_screen(SPEAK);
        tap_button('b');
        expect_screen(ROOM_ACTIONS);
    }
    char line[COMMAND_SIZE];
    require(spoken_command(WORDS_SAY, word, line) && !strcmp(line, word),
            "a spelled-out Cyclops name was not sent by itself");
    tap_button('b');
    expect_screen(EXPLORE);
}

void check_zscii_decoding(void) {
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

void check_tour_guidebook_text(void) {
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

void check_cyclops_clue_visibility(void) {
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
    accept_save_replacement();
    require(has_progress, "could not save after reading the clue");
    visual_state_reset();
    restore_saved_game();
    require(status.busy, "could not restore the save from after reading");
    finish_turn();
    check_clue_word("odysseus", true);
    check_clue_word("ulysses", true);
    puts("Zork I button replay passed Cyclops clue discovery and save/restore.");
}

// Say uses the Enter command keyboard on its own screen: typed letters work, three words fill it,
// and sending keeps Controller in Hand.
void check_say_keyboard(void) {
    fixture = "Say keyboard";
    fixture_line = 0;
    start_story(0, 7);
    award_attempt &= (uint8_t)~ATTEMPT_TYPED_COMMAND;
    open_room_actions();
    room_option("Speak...");
    expect_screen(SPEAK);
    select_row(0);
    tap_button('a');
    expect_screen(SPEECH);
    require(keyboard.speaking && keyboard.mode == WORDS_SAY && !keyboard.length, "Say did not open an empty keyboard");
    render();
    require(frame_has_label(12, 4, "Say \"...\"", UI_PAPER), "Say's title did not show the line it fills");
    for (const char *letter = "hello"; *letter; letter++) {
        focus_command_letter((unsigned)(*letter - 'a'));
        tap_button('a');
    }
    require(!strcmp(keyboard.text, "hello"), "typed letters did not reach the Say line");
    tap_button('t');
    finish_command("say \"hello\"");
    require(!(award_attempt & ATTEMPT_TYPED_COMMAND), "Say cost Controller in Hand");

    open_room_actions();
    room_option("Speak...");
    select_row(1);
    tap_button('a');
    expect_screen(SPEECH);
    require(keyboard.mode == WORDS_ANSWER, "Answer did not open its keyboard");
    append_picker_word("hello");
    append_picker_word("hello");
    append_picker_word("hello");
    focus_command_letter('h' - 'a');
    tap_button('s');
    render();
    require(keyboard.browsing && frame_has_label(233 - label_width("Three words selected"), 4,
                                                 "Three words selected", UI_DIM),
            "a full spoken line did not say so");
    require(keyboard.word_count <= KEYBOARD_ROWS || footer_has("Page", UI_PAPER), "Say's word list did not show L/R Page");
    unsigned length = keyboard.length;
    tap_button('a');
    require(keyboard.length == length, "a fourth spoken word was added");
    tap_button('t');
    finish_command("answer \"hello hello hello\"");
    require(!(award_attempt & ATTEMPT_TYPED_COMMAND), "Answer cost Controller in Hand");
    puts("Say and Answer use the Enter command keyboard and keep Controller in Hand.");
}

void check_learned_spells(void) {
    fixture = "Zork II learned spells";
    fixture_line = 0;
    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-finish/re-audit/route-16-lit.sav");
    require(!zork2_wizard_spells(), "old checkpoint unexpectedly knows a spell");
    open_room_actions();
    room_option("Speak...");
    expect_screen(SPEAK);
    unsigned ordinary_options = sizeof(speech_options) / sizeof(speech_options[0]);
    require(list_count() == ordinary_options, "spell shortcuts appeared before hearing a spell");
    tap_button('b');
    tap_button('b');

    audio_take_story_cue();
    for (unsigned i = 0; i < 60 && !zork2_wizard_spells(); i++) {
        open_room_actions();
        room_option("Wait");
        finish_command("wait");
    }
    uint16_t heard = zork2_wizard_spells();
    const char *spell = learned_spell_at(0);
    require(spell && !learned_spell_at(1) && text_has(response, spell),
            "the Wizard's dialogue did not reveal exactly the audible spell");
    require(audio_take_story_cue() == AUDIO_CUE_SPELL, "learning the spell did not cue magic");

    tap_button('t');
    expect_screen(PAUSE);
    select_row(2);
    tap_button('a');
    accept_save_replacement();
    require(has_progress, "could not save the learned spell");
    visual_state_reset();
    restore_saved_game();
    require(status.busy, "could not restore the learned spell");
    finish_turn();
    require(zork2_wizard_spells() == heard, "Restore did not recover the exact spell list");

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

void check_place_mat_actions(void) {
    fixture = "place mat key discovery";
    fixture_line = 0;
    restore_checkpoint(1, "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/keyhole-knocked.sav");
    open_target(100);
    require(action_count == 6 && text_equal(action_list[2].name, "Pull") &&
            text_equal(action_list[3].name, "Move"),
            "the hidden key did not enable both actions that move the mat");
    choose_verb("pull");
    audio_take_story_cue();
    finish_command("pull place mat");
    require(text_has(response, "rusty iron key falls from it"), "pulling the mat failed to reveal the key");
    require(audio_take_story_cue() == AUDIO_CUE_MAT, "revealing the key did not cue the mat sound");
    open_target(100);
    require(action_count == 4 && text_equal(action_list[2].name, "Look inside"),
            "the menu kept the key-discovery actions after revealing the key");
}

// Whatever sits in the oak door's lock on this side, or on a table or the like,
// shows there and takes the focus.
static void require_drawn_with_focus(unsigned object, const char *message) {
    focus = 0;
    while (focus < here.nearby.count && here.nearby.id[focus] != object) focus++;
    require(focus < here.nearby.count, message);
    rendered_box_object = 0;
    render();
    require(rendered_box_object == object, message);
}

// What the story puts on a table, an altar, a stand, in the pentagram or in a
// container that can be carried shows there and takes the focus, though no
// placement names it.
void check_holder_contents_drawn(void) {
    fixture = "holder contents";
    fixture_line = 0;
    replay_route_commands(1, "tests/fixtures/zork2-button-route.tsv", 4372, "give pearl necklace to demon", 1);
    award_command("take fancy violin");
    award_command("put fancy violin in pentagram");
    require(z_parent(ZORK2_VIOLIN) == ZORK2_PENTAGRAM, "the violin did not go into the pentagram");
    require_drawn_with_focus(ZORK2_VIOLIN, "the violin in the pentagram was not drawn");
    static const struct {
        unsigned chapter, room, holder, item;
        bool open;
        const char *message;
    } holders[] = {
        {0, ZORK1_KITCHEN, ZORK1_KITCHEN_TABLE, ZORK1_GARLIC, false, "the garlic on the kitchen table was not drawn"},
        {0, ZORK1_ATTIC, ZORK1_TABLE, ZORK1_GARLIC, false, "the garlic on the attic table was not drawn"},
        {0, ZORK1_TORCH_ROOM, ZORK1_PEDESTAL, ZORK1_GARLIC, false, "the garlic on the Torch Room pedestal was not drawn"},
        {0, ZORK1_ALTAR, ZORK1_TEMPLE_ALTAR, ZORK1_GARLIC, false, "the garlic on the altar was not drawn"},
        {0, ZORK1_EGYPTIAN_ROOM, ZORK1_COFFIN, ZORK1_GARLIC, true, "the garlic in the open coffin was not drawn"},
        {0, ZORK1_UP_A_TREE, ZORK1_BIRDS_NEST, ZORK1_GARLIC, false, "the garlic in the nest was not drawn"},
        {1, ZORK2_WORKROOM, ZORK2_WORKBENCH, ZORK2_RUBY, false, "the ruby on the workbench was not drawn"},
        {1, ZORK2_WORKROOM, ZORK2_RUBY_STAND, ZORK2_RUBY, false, "the ruby on the ruby stand was not drawn"},
        {1, ZORK2_GAZEBO_16, ZORK2_TABLE_178, ZORK2_RUBY, false, "the ruby on the Gazebo table was not drawn"},
        {1, ZORK2_GAZEBO_16, ZORK2_PLACE_MAT, ZORK2_RUBY, false, "the ruby on the place mat was not drawn"},
        {1, ZORK2_GAZEBO_16, ZORK2_TEAPOT, ZORK2_FLATHEAD_STAMP, false, "the stamp in the teapot was not drawn"},
        {1, ZORK2_TEA_ROOM, ZORK2_OBLONG_TABLE, ZORK2_RUBY, false, "the ruby on the Tea Room table was not drawn"},
        {1, ZORK2_DREARY_ROOM, ZORK2_TABLE_251, ZORK2_RUBY, false, "the ruby on the Dreary Room table was not drawn"},
        {1, ZORK2_AQUARIUM_ROOM, ZORK2_AQUARIUM, ZORK2_RUBY, false, "the ruby in the aquarium was not drawn"},
        {1, ZORK2_LIBRARY, ZORK2_GREEN_BOOK, ZORK2_FLATHEAD_STAMP, true, "the stamp in the green book was not drawn"},
        {2, ZORK3_CLIFF_LEDGE, ZORK3_CHEST, ZORK3_KNIFE, true, "the knife in the open chest was not drawn"},
    };
    static const unsigned seeds[] = {7, 4372, 15};
    static const unsigned lamps[] = {ZORK1_BRASS_LANTERN, ZORK2_LAMP, ZORK3_LAMP_185};
    for (unsigned i = 0; i < sizeof holders / sizeof holders[0]; i++) {
        unsigned chapter = holders[i].chapter;
        start_story(chapter, seeds[chapter]);
        stage_object(chapters[chapter].player, holders[i].room);
        stage_object(lamps[chapter], chapters[chapter].player);
        stage_attribute(lamps[chapter], ATTR_LIT, true);
        stage_object(holders[i].item, holders[i].holder);
        if (holders[i].open) stage_attribute(holders[i].holder, ATTR_OPEN, true);
        award_command("look");
        require(here.room_object == holders[i].room, "the holder check started in the wrong room");
        require_drawn_with_focus(holders[i].item, holders[i].message);
    }
    puts("Button replay passed drawing what tables, altars, stands, the pentagram and carried containers hold.");
}

// The story turns the rusty key in the lock only "with hands", and refuses to
// lock or unlock the keyhole itself; the menus and typed commands do both.
void check_oak_door_key(void) {
    fixture = "oak door key";
    fixture_line = 0;
    replay_route_commands(1, "tests/fixtures/zork2-button-route.tsv", 4372, "unlock door with rusty iron key", 1);
    award_command("put key in keyhole");
    require(z_parent(ZORK2_RUSTY_IRON_KEY) == ZORK2_KEYHOLE_130, "the key did not go into the Tiny Room lock");
    require_drawn_with_focus(ZORK2_RUSTY_IRON_KEY, "the key in the Tiny Room lock was not drawn");
    open_target(ZORK2_RUSTY_IRON_KEY);
    choose_verb("turn key");
    finish_command("turn key");
    require(z_global(ZORK2_OAK_DOOR_UNLOCKED), "turning the key in the lock did not unlock the door");
    award_command("turn key");
    require(!z_global(ZORK2_OAK_DOOR_UNLOCKED), "turning the key again did not lock the door");
    open_target(ZORK2_KEYHOLE_130);
    choose_action("unlock", "with");
    choose_argument("rusty iron key");
    finish_command("unlock keyhole with rusty iron key");
    require(z_global(ZORK2_OAK_DOOR_UNLOCKED) && z_parent(ZORK2_RUSTY_IRON_KEY) == ZORK2_KEYHOLE_130,
            "unlocking the keyhole with the key did not turn it in the lock");
    award_command("lock keyhole with key");
    require(!z_global(ZORK2_OAK_DOOR_UNLOCKED), "locking the keyhole with the key did not lock the door");
    award_command("take key");
    award_command("unlock keyhole with key");
    require(z_global(ZORK2_OAK_DOOR_UNLOCKED), "unlocking the keyhole with the key in hand did not unlock the door");
    award_command("take letter opener");
    award_command("open door");
    award_command("north");
    award_command("put letter opener in keyhole");
    require(z_parent(ZORK2_LETTER_OPENER) == ZORK2_KEYHOLE_108, "the letter opener did not go into the Dreary Room lock");
    require_drawn_with_focus(ZORK2_LETTER_OPENER, "the letter opener in the Dreary Room lock was not drawn");
    award_command("take letter opener");
    award_command("put key in keyhole");
    require_drawn_with_focus(ZORK2_RUSTY_IRON_KEY, "the key in the Dreary Room lock was not drawn");
    award_command("close door");
    award_command("turn key");
    require(!z_global(ZORK2_OAK_DOOR_UNLOCKED), "turning the key in the Dreary Room lock did not lock the door");
    puts("Zork II button replay passed drawing, turning, locking and unlocking the key in the oak door's locks.");
}

// The cakes' icing is too small to read until the flask's glass magnifies it.
// Once the flask is held, the orange, red and blue cakes offer Read through...,
// and the flask offers it for anything held or in view.
static void require_no_reading_through(const char *message) {
    for (unsigned row = 0; row < action_count; row++)
        require(!action_list[row].argument || strcmp(action_list[row].argument, "through"), message);
    tap_button('b');
    tap_button('b');
}

void check_cake_flask_reading(void) {
    fixture = "cake flask reading";
    fixture_line = 0;
    replay_route_commands(1, "tests/fixtures/zork2-button-route.tsv", 4372, "drop orange cake", 1);
    require(here.room_object == ZORK2_POOL_ROOM, "expected the Pool Room");
    open_bag_item("orange cake");
    require_no_reading_through("a cake offered Read through... before the flask was held");
    open_target(ZORK2_FLASK);
    require_no_reading_through("the flask offered Read through... before it was held");
    award_command("take flask");
    award_command("drop blue cake");
    static const struct {
        const char *cake, *command, *word;
        bool from_flask;
    } cakes[] = {
        {"orange cake", "read orange cake through flask", "Explode", false},
        {"red cake", "read red cake through flask", "Evaporate", false},
        {"blue cake", "read blue cake through flask", "Enlarge", true},
    };
    for (unsigned i = 0; i < sizeof cakes / sizeof cakes[0]; i++) {
        open_bag_item(cakes[i].from_flask ? "flask" : cakes[i].cake);
        choose_action("read", "through");
        choose_argument(cakes[i].from_flask ? cakes[i].cake : "flask");
        finish_command(cakes[i].command);
        require(text_has(response, cakes[i].word), "reading a cake through the flask did not show its word");
    }
    open_bag_item("flask");
    choose_action("read", "through");
    choose_argument("pool");
    finish_command("read pool through flask");
    require(text_has(response, "magnifies the pool of tears"), "the flask did not read the pool in view");
    open_bag_item("flask");
    choose_action("read", "through");
    choose_argument("lamp");
    finish_command("read lamp through flask");
    require(text_has(response, "magnifies the lamp"), "the flask did not read the lamp in hand");
    puts("Zork II button replay passed reading the cakes through the flask from the cake and flask menus.");
}

// Opens the robot's orders.
static void open_robot_orders(void) {
    open_target(ZORK2_ROBOT);
    for (unsigned row = 0; row < action_count; row++)
        if (action_list[row].kind == SHOW_ORDERS) select_row(row);
    tap_button('a');
    expect_screen(ORDERS_MENU);
}

static bool has_second(unsigned id) {
    for (unsigned i = 0; i < second.count; i++) if (second.id[i] == id) return true;
    return false;
}

// The order's row plus one, or 0 when it is not offered.
static unsigned order_row(const char *name) {
    for (unsigned row = 0; row < action_count; row++)
        if (!strcmp(action_list[row].name, name)) return row + 1;
    return 0;
}

// Actions the menus once left to Enter command. Some end badly, as the story
// means them to.
void check_once_typed_actions(void) {
    fixture = "once typed actions";
    fixture_line = 0;
    replay_route_commands(0, "tests/fixtures/zork1-button-route.tsv", 7, "enter magic boat", 1);
    open_target(ZORK1_MAGIC_BOAT);
    choose_group(USE);
    choose_verb("deflate");
    finish_command("deflate magic boat");
    require(text_has(response, "The boat deflates."), "Deflate did not fold the boat");
    open_target(ZORK1_PILE_OF_PLASTIC);
    choose_group(USE);
    choose_verb("blow into");
    finish_command("blow into plastic");
    require(text_has(response, "enough lung power"), "blowing into the plastic did not get its own answer");

    replay_route_commands(0, "tests/fixtures/zork1-alternate-button-route.tsv", 7, "unlock grating with skeleton key", 1);
    award_command("unlock grating with skeleton key");
    open_target(ZORK1_GRATING);
    choose_group(TOOLS);
    choose_action("lock", "with");
    choose_argument("skeleton key");
    finish_command("lock grating with skeleton key");
    require(text_has(response, "The grate is locked."), "Lock with... did not lock the grating");

    replay_route_commands(1, "tests/fixtures/zork2-button-route.tsv", 4372, "drop fancy violin", 1);
    open_bag_item("fancy violin");
    choose_group(USE);
    choose_verb("play");
    finish_command("play fancy violin");
    require(text_has(response, "amazingly offensive noise"), "Play did not play the violin");

    // The robot drops by order what it was told to take, and is offered nothing
    // else to drop.
    replay_route_commands(1, "tests/fixtures/zork2-button-route.tsv", 4372, "robot, go East", 1);
    require(z_parent(ZORK2_GREEN_PIECE_OF_PAPER) == here.room_object, "expected the green paper on the floor");
    open_robot_orders();
    require(!order_row("Drop..."), "the robot was offered Drop while holding nothing");
    select_row(order_row("Take...") - 1);
    tap_button('a');
    choose_argument("green piece of paper");
    finish_command("robot, take green piece of paper");
    require(z_parent(ZORK2_GREEN_PIECE_OF_PAPER) == ZORK2_ROBOT, "the robot did not take the paper");
    open_robot_orders();
    unsigned drop = order_row("Drop...");
    require(drop, "the robot had no Drop order while holding the paper");
    select_row(drop - 1);
    tap_button('a');
    expect_screen(SECOND_OBJECT);
    require(second.count == 1 && second.id[0] == ZORK2_GREEN_PIECE_OF_PAPER,
            "Drop... listed something the robot was not holding");
    tap_button('a');
    finish_command("robot, drop green piece of paper");
    require(text_has(response, "Dropped.") && z_parent(ZORK2_GREEN_PIECE_OF_PAPER) == here.room_object,
            "the robot did not drop the paper");

    // Put in and Throw at pick what the robot holds, then where it goes.
    open_robot_orders();
    require(!order_row("Put in...") && !order_row("Throw at..."),
            "the robot was offered Put in or Throw at while holding nothing");
    select_row(order_row("Take...") - 1);
    tap_button('a');
    choose_argument("green piece of paper");
    finish_command("robot, take green piece of paper");
    open_robot_orders();
    select_row(order_row("Put in...") - 1);
    tap_button('a');
    expect_screen(SECOND_OBJECT);
    require(second.count == 1 && second.id[0] == ZORK2_GREEN_PIECE_OF_PAPER,
            "Put in... first listed something the robot was not holding");
    tap_button('a');
    expect_screen(SECOND_OBJECT);
    require(!has_second(ZORK2_GREEN_PIECE_OF_PAPER) && !has_second(ZORK2_ROBOT) && has_second(ZORK2_TEAPOT),
            "Put in... listed the wrong places to put the paper");
    tap_button('b');
    expect_screen(SECOND_OBJECT);
    require(second.count == 1 && second.id[0] == ZORK2_GREEN_PIECE_OF_PAPER, "Back did not return to the robot's things");
    tap_button('a');
    choose_argument("teapot");
    finish_command("robot, put green piece of paper in teapot");
    require(text_has(response, "Done.") && z_parent(ZORK2_GREEN_PIECE_OF_PAPER) == ZORK2_TEAPOT,
            "the robot did not put the paper in the teapot");
    open_robot_orders();
    select_row(order_row("Take...") - 1);
    tap_button('a');
    choose_argument("package of candy");
    finish_command("robot, take package of candy");
    require(z_parent(ZORK2_CANDY) == ZORK2_ROBOT, "the robot did not take the candy from the player");
    open_robot_orders();
    select_row(order_row("Throw at...") - 1);
    tap_button('a');
    expect_screen(SECOND_OBJECT);
    tap_button('a');
    expect_screen(SECOND_OBJECT);
    require(second.count && second.id[second.count - 1] == TARGET_SELF, "Throw at... did not offer the player last");
    select_row(second.count - 1);
    tap_button('a');
    finish_command("robot, throw package of candy at me");
    require(text_has(response, "A terrific throw!"), "the robot's throw at the player missed its joke");

    // The cage falls on whoever takes the red sphere, the robot included.
    replay_route_commands(1, "tests/fixtures/zork2-button-route.tsv", 4372, "take red sphere", 1);
    open_robot_orders();
    select_row(order_row("Take...") - 1);
    tap_button('a');
    choose_argument("red sphere");
    finish_command("robot, take red sphere");
    require(text_has(response, "The robot has died"), "the robot took the red sphere and lived");
    require(nav.screen == DEAD_END, "losing the red sphere with the robot showed no alert");

    replay_route_commands(2, "tests/fixtures/zork3-button-route.tsv", 15, "break red beam of light with sword", 1);
    open_target(ZORK3_RED_BEAM_OF_LIGHT);
    choose_group(MOVE);
    choose_verb("jump over");
    finish_command("jump over red beam of light");
    require(text_has(response, "You jump over the beam") && here.room_object != ZORK3_BEAM_ROOM,
            "Jump over did not cross the beam");

    replay_route_commands(0, "tests/fixtures/zork1-button-route.tsv", 7, "ulysses", 1);
    award_attempt &= (uint8_t)~ATTEMPT_TYPED_COMMAND;
    // Spelled out by a player who has not read the black book.
    visual_state_reset();
    open_room_actions();
    room_option("Speak...");
    select_row(0);
    tap_button('a');
    require(!command_word_offered('u' - 'a', "ulysses"), "Say offered Ulysses before the black book was read");
    for (const char *letter = "ulysses"; *letter; letter++) {
        focus_command_letter((unsigned)(*letter - 'a'));
        tap_button('a');
    }
    tap_button('t');
    finish_command("ulysses");
    require(text_has(response, "deadly nemesis"), "saying Ulysses did not scare off the Cyclops");

    // The jokes: one on an object, one on a held item, and one that names nothing.
    start_story(0, 7);
    award_attempt &= (uint8_t)~ATTEMPT_TYPED_COMMAND;
    open_room_actions();
    room_option("Other actions...");
    expect_screen(OTHER_ACTIONS);
    require(list_count() == OTHER_ACTION_COUNT, "Other actions left some out");
    tap_button('b');
    expect_screen(ROOM_ACTIONS);
    room_option("Other actions...");
    unsigned wish = 0;
    while (wish < OTHER_ACTION_COUNT && strcmp(other_actions[wish].command, "wish")) wish++;
    select_row(wish);
    tap_button('a');
    finish_command("wish");
    require(text_has(response, "your wish will come true"), "Make a wish got no answer");
    open_target(ZORK1_WHITE_HOUSE);
    choose_group(INSPECT);
    choose_verb("find");
    finish_command("find white house");
    require(text_has(response, "blind or something"), "Find did not find the house");
    replay_route_commands(1, "tests/fixtures/zork2-button-route.tsv", 4372, "light match", 1);
    open_bag_item("match");
    choose_group(INSPECT);
    choose_verb("count");
    finish_command("count match");
    require(text_has(response, "You have "), "Count did not count the matches");

    require(!(award_attempt & ATTEMPT_TYPED_COMMAND), "a menu action cost Controller in Hand");
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-109-lit.sav");
    require(here.room_object == ZORK3_CLIFF_TOP && carried.count, "expected something to throw at the cliff's top");
    open_target(ZORK3_CLIFF_220);
    choose_action("throw", "over");
    expect_screen(SECOND_OBJECT);
    require(second.count == carried.count, "Throw over... did not list what is carried");
    unsigned thrown = second.id[0];
    tap_button('a');
    require(status.busy, "Throw over... sent nothing");
    finish_turn();
    require(text_has(response, "goes over the cliff") && z_parent(thrown) != chapters[2].player,
            "Throw over... did not throw the item off the cliff");
    puts("Button replay passed the boat, grating, violin, robot, beam, cliff, Cyclops and joke actions once left to typing.");
}

void check_bulk_story_commands(void) {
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

// Opens Paths and returns the Launch row, or path_count when Paths has none.
static unsigned open_launch_row(void) {
    tap_button('u');
    expect_screen(PATHS);
    unsigned row = 0;
    while (row < path_count && path_options[row] != PATH_COMMAND) row++;
    if (row < path_count) {
        select_row(row);
        render();
    }
    return row;
}

static bool launch_row_marked(unsigned row, const char *mark) {
    return frame_has_label(165, TEXT_Y + 15 + (int)(row - view_start(path_count)) * 10, mark, UI_WARNING);
}

void check_boat_launch(void) {
    fixture = "Zork I boat launch";
    fixture_line = 0;
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/boat-on-land.sav");
    unsigned player = chapters[here.chapter].player;
    require(here.room_object == 111 && z_parent(player) != 208, "expected to be ashore at Dam Base");
    require(current_audio_track() == AUDIO_WATER, "Dam Base did not select the water bed");
    unsigned row = open_launch_row();
    require(row == path_count - 1 && launch_row_marked(row, "Board boat") &&
            !frame_has_label(48, TEXT_Y + 3, "Frigid River", UI_PAPER),
            "Paths did not list Launch after the exits, asking to board the boat");
    tap_button('b');
    send_command("take boat"); finish_turn();
    require(z_parent(208) == player, "the inflated boat could not be carried");
    send_command("board boat"); finish_turn();
    require(text_has(response, "must be on the ground") && launch_row_marked(open_launch_row(), "Drop boat"),
            "Paths did not ask to put the carried boat down before launching");
    tap_button('b');
    send_command("drop boat"); finish_turn();
    open_target(208);
    choose_verb("enter");
    finish_command("enter magic boat");
    require(here.room_object == 111 && z_parent(player) == 208, "boarding did not put the player in the boat");
    require(!known_travel_destination(here.chapter, ZORK1_DAM_BASE, 0) &&
            !known_travel_destination(here.chapter, ZORK1_DAM_BASE, 8),
            "guidance told the player to climb aboard the boat");
    walk_to(0, ZORK1_DAM_BASE);
    require(text_has(response, "boat's instructions"), "the story allowed climbing aboard the boat");
    row = open_launch_row();
    require(row < path_count && !launch_row_marked(row, "Board boat") &&
            !launch_row_marked(row, "Need boat") && !launch_row_marked(row, "Drop boat"),
            "Paths still asked for the boat the player sits in");
    audio_take_story_cue();
    tap_button('a');
    require(status.busy && !strcmp(pending_command, "launch"), "Launch in Paths did not send LAUNCH");
    finish_turn();
    require(here.room_object == 37 && z_parent(player) == 208 && text_has(response, "Frigid River"),
            "launch did not carry the occupied boat onto the river");
    require(current_audio_track() == AUDIO_WATER, "the river changed the water bed after launch");
    require(audio_take_story_cue() == AUDIO_CUE_LAKE, "launching did not play a splash");
    require(open_launch_row() == path_count, "Paths offered Launch on the river");
    tap_button('b');
    GraphEdge launch = {ZORK1_DAM_BASE, GRAPH_DIR_OTHER, ZORK1_FRIGID_RIVER_37};
    GraphEdge walk = {ZORK1_RESERVOIR_SOUTH, GRAPH_DIR_NORTH, ZORK1_RESERVOIR};
    require(world_graph_destination(&graph, 111, GRAPH_DIR_OTHER) == 37 &&
            map_edge_direction(&launch) == WORLD_MAP_TRANSFER_LINK && map_edge_direction(&walk) == GRAPH_DIR_NORTH,
            "the map did not draw the launch as a ride, apart from a walk into the drained reservoir");
    unsigned selected = world_selected;
    world_selected = ZORK1_DAM_BASE;
    const char *hint = map_transfer_hint();
    require(hint && !strcmp(hint, "Past launch"), "the map did not label the launch");
    world_selected = selected;
    require(known_travel_destination(here.chapter, 37, 3) == 111 && !known_travel_destination(here.chapter, 37, 9),
            "the boat route did not distinguish a landing from drift");
    send_command("west"); finish_turn();
    require(here.room_object == 111, "the boat did not return to Dam Base");
    char river[Z_NAME_MAX];
    world_label(37, river);
    require(open_launch_row() < path_count && frame_has_label(48, TEXT_Y + 3, river, UI_PAPER),
            "Launch did not name the river it leads to once seen");
    tap_button('b');
    send_command("exit magic boat"); finish_turn();
    require(!boat_occupied_at(111) && !known_travel_destination(here.chapter, 37, 3),
            "the water route remained available after disembarking");
    require(available_travel_destination(ZORK1_DAM_BASE, 0) == ZORK1_DAM,
            "disembarking did not restore the uphill route");
    send_command("deflate boat"); finish_turn();
    require(!z_parent(208) && launch_row_marked(open_launch_row(), "Need boat"),
            "Paths did not say a boat is needed once it was deflated");
    tap_button('b');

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

void check_well_bucket(void) {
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
    // The teapot's own menu pours its water, in the water's words: the story
    // would take "pour teapot in bucket" as dropping the teapot.
    open_bag_item("teapot");
    choose_verb("pour water in");
    require(second.count && second.id[0] == 52, "the bucket was not the first place to pour");
    choose_argument("bucket");
    finish_command("pour water in bucket");
    require(here.room_object == 8 && z_parent(player) == 52 && text_has(response, "bucket rises"),
            "pouring from the teapot did not raise the bucket");
    open_bag_item("teapot");
    choose_verb("fill");
    finish_command("fill teapot");
    require(here.room_object == 119, "refilling the teapot did not lower the bucket again");
    open_target(52);
    choose_verb("stand");
    finish_command("stand");
    require(z_parent(player) != 52, "standing did not let the player out of the bucket");
    puts("Zork II button replay passed the well bucket round trip.");
}

// A vessel's More actions pour what it holds, naming the contents.
void check_vessel_pours(void) {
    fixture = "vessel pours";
    fixture_line = 0;
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/bottle-carried.sav");
    open_bag_item("glass bottle");
    choose_group(COMBINE);
    choose_verb("pour water on");
    choose_argument("kitchen table");
    finish_command("pour water on kitchen table");
    require(text_has(response, "spills over the kitchen table") && !z_child(ZORK1_BOTTLE),
            "the bottle's Pour on did not pour its water");

    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/maintenance-flooding.sav");
    send_command("take tube"); finish_turn();
    Action list[MAX_ACTIONS];
    unsigned count = story_actions(0, ZORK1_TUBE, true, COMBINE, list);
    for (unsigned i = 0; i < count; i++)
        require(strcmp(list[i].verb, "apply material to"), "the closed tube gave away what it holds");
    send_command("open tube"); finish_turn();
    open_bag_item("tube");
    choose_group(COMBINE);
    choose_verb("apply material to");
    choose_argument("leak");
    finish_command("apply material to leak");
    require(text_has(response, "stop the leak"), "the tube's Apply to did not plug the leak");
    puts("Zork I bottle and tube pour what they hold.");
}

void check_aquarium_sphere(void) {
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

void check_beam_entry(void) {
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

void check_mirror_rotation(void) {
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
    require(zork3_mirror_pole() == MIRROR_POLE_DOWN, "the short pole was not drawn down in its starting hole");
    open_target(2);
    choose_verb("lift");
    finish_command("lift short pole");
    require(text_has(response, "above the floor") && zork3_mirror_pole() == MIRROR_POLE_RAISED, "short pole did not lift");
    // Facing west, the pole drops back into the stone hole rather than the channel.
    open_target(2);
    choose_verb("lower");
    finish_command("lower short pole");
    require(text_has(response, "lowered into the stone hole") && zork3_mirror_pole() == MIRROR_POLE_DOWN,
            "the short pole was not drawn down after it dropped into the stone hole");
    open_target(2);
    choose_verb("lift");
    finish_command("lift short pole");
    open_target(212);
    choose_verb("push");
    finish_command("push yellow panel");
    require(here.room_object == 160 && text_has(response, "rotates clockwise") &&
            text_has(response, "indicates northwest"), "mirror did not rotate to northwest");
    require(audio_take_story_cue() == AUDIO_CUE_MIRROR, "rotating the mirror did not play its cue");
    require(zork3_mirror_pole() == MIRROR_POLE_RAISED && zork3_mirror_arrow() == 7, "the turned box lost its pole or arrow");
    // Away from the channel the lowered pole rests on the floor, and the box can still turn.
    open_target(2);
    choose_verb("lower");
    finish_command("lower short pole");
    require(text_has(response, "rests on the stone floor") && zork3_mirror_pole() == MIRROR_POLE_RESTING,
            "the short pole was not drawn resting after it came to rest on the floor");
    open_target(2);
    choose_verb("lower");
    finish_command("lower short pole");
    require(text_has(response, "already resting") && zork3_mirror_pole() == MIRROR_POLE_RESTING,
            "lowering the resting pole again changed how it was drawn");
    open_target(212);
    choose_verb("push");
    finish_command("push yellow panel");
    require(text_has(response, "indicates north") && zork3_mirror_pole() == MIRROR_POLE_RESTING,
            "the box did not turn north with the pole resting on the floor");
    // Facing north with the pole in the channel, the pine wall opens as a door.
    open_target(2);
    choose_verb("lower");
    finish_command("lower short pole");
    require(text_has(response, "lowered into the channel") && zork3_mirror_pole() == MIRROR_POLE_DOWN &&
            zork3_mirror_arrow() == 0, "the short pole did not drop into the channel facing north");
    open_target(62);
    choose_verb("push");
    finish_command("push pine panel");
    require(text_has(response, "pine wall swings open") && zork3_mirror_pine_open(), "the pine wall did not open");
    for (unsigned turn = 0; turn < 4 && zork3_mirror_pine_open(); turn++) {
        send_command("wait");
        finish_turn();
    }
    require(!zork3_mirror_pine_open(), "the pine wall was still drawn open after it closed by itself");
    puts("Zork III button replay passed blocked rotation, rotation after lifting the pole, and the pole and pine "
         "wall drawn as the story leaves them.");
}

void check_guardian_revival(void) {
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

// In 776 the cage is not yet built, so the golden ring goes back on the
// pedestal with Put in or Put on. In 948 the locked cage still keeps hands off.
void check_unfinished_jewel_room_pedestal(void) {
    fixture = "Zork III pedestal in 776";
    fixture_line = 0;
    replay_route_commands(2, "tests/fixtures/zork3-button-route.tsv", 15, "enter gold machine", 1);
    require(here.room_object == ZORK3_JEWEL_PRESENT, "expected the gold machine in the Jewel Room");
    award_command("take golden ring from pedestal");
    require(text_has(response, "through the cage"), "the caged pedestal in 948 let hands through");
    replay_route_commands(2, "tests/fixtures/zork3-button-route.tsv", 15, "take golden ring", 1);
    require(here.room_object == ZORK3_JEWEL_PAST, "expected the Jewel Room in 776");
    award_command("take golden ring");
    require(z_parent(ZORK3_GOLDEN_RING) == chapters[2].player, "the ring was not taken in 776");
    open_bag_item("golden ring");
    choose_action("put", "in");
    choose_argument("pedestal");
    finish_command("put golden ring in pedestal");
    require(text_has(response, "resting on the pedestal") && z_parent(ZORK3_GOLDEN_RING) == ZORK3_PEDESTAL,
            "Put in did not rest the ring on the pedestal in 776");
    award_command("take golden ring");
    open_bag_item("golden ring");
    choose_group(COMBINE);
    choose_action("put", "on");
    choose_argument("pedestal");
    finish_command("put golden ring on pedestal");
    require(text_has(response, "resting on the pedestal") && z_parent(ZORK3_GOLDEN_RING) == ZORK3_PEDESTAL,
            "Put on did not rest the ring on the pedestal in 776");
    puts("Zork III button replay passed putting the golden ring back on the unfinished Jewel Room's pedestal.");
}

void check_cyclops_offerings(void) {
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

static void answer_riddle(const char *word) {
    char expected[COMMAND_SIZE];
    snprintf(expected, sizeof(expected), "answer \"%s\"", word);
    submit_spoken_word(1, word, expected);
}

void check_riddle_retry(void) {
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

void check_puzzle_wall(void) {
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
    accept_save_replacement();
    expect_screen(EXPLORE);
    require(has_progress, "could not save the surveyed puzzle");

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

void check_puzzle_restore(void) {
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
            !text_has(response, "Saved game restored."), "Restore did not recover the Royal Puzzle state");
    render();
    require(frame_has_label((SCREEN_W - label_width("Game restored.")) / 2, 59,
            "Game restored.", UI_FOCUS_TEXT), "missing puzzle restore notice");
}

void check_carrying_capacity_setting(void) {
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

void check_longer_lantern_life(void) {
    fixture = "longer lantern life";
    for (unsigned game = 0; game < CHAPTERS; game++) {
        unsigned standard = lantern_first_warning(game, 0);
        unsigned longer = lantern_first_warning(game, DIFFICULTY_LIGHT);
        require(longer >= standard + 190, "the brass lantern did not last longer");
    }
    save_write_difficulty(SRAM, 0);
    z_set_difficulty(0);
}

// How to play pages through the chapter's goal, the controls and the story's
// credits. After New game, A on the last page begins; from its own row it only
// pages, and Back returns to the row that opened it.
static void check_how_to_play(void) {
    update(KEY_A);
    expect_screen(HOW_TO_PLAY);
    render();
    require(frame_has_label(12, 4, "How to play", UI_PAPER) &&
            frame_has_label(8, 50, chapters[here.chapter].subtitle, UI_GOLD),
            "How to play did not show its header and the chapter subtitle");
    require(footer_has("Next", UI_PAPER) && !footer_has("Begin", UI_PAPER) && footer_has("Back", UI_PAPER),
            "How to play's first page did not offer Next and Back");
    update(KEY_A);
    render();
    require(frame_has_label(8, 50, "Controls", UI_GOLD) &&
            frame_has_label(60, 63, "Paths: choose where to go", UI_PAPER),
            "A did not turn How to play to the controls");
    update(KEY_RIGHT);
    render();
    require(frame_has_label(8, 50, "About this story", UI_GOLD) && footer_has("Begin", UI_PAPER),
            "Right did not reach the credits page with Begin");
    update(KEY_RIGHT);
    update(KEY_LEFT);
    render();
    require(frame_has_label(8, 50, "Controls", UI_GOLD), "Left did not turn back from the credits");
    update(KEY_B);
    expect_screen(SLOT);
    require(nav.selected == 1, "Back from How to play did not return to New game");
    update(KEY_DOWN);
    require(nav.selected == 2, "Down from New game did not reach How to play");
    update(KEY_A);
    expect_screen(HOW_TO_PLAY);
    render();
    require(frame_has_label(8, 50, chapters[here.chapter].subtitle, UI_GOLD),
            "How to play did not open on its first page again");
    update(KEY_A);
    update(KEY_A);
    update(KEY_A);
    expect_screen(HOW_TO_PLAY);
    render();
    require(frame_has_label(8, 50, "About this story", UI_GOLD) && !footer_has("Begin", UI_PAPER) &&
            footer_has("Back", UI_PAPER), "How to play from its own row offered Begin");
    update(KEY_B);
    expect_screen(SLOT);
    require(nav.selected == 2, "Back from How to play did not return to its row");
    update(KEY_UP);
}

static bool action_offered(const char *verb) {
    for (unsigned i = 0; i < action_count; i++)
        if (action_list[i].verb && !strcmp(action_list[i].verb, verb)) return true;
    return false;
}

// An object's menu leaves out a move it cannot make now: the shaft basket
// offers Lower only while it is up, and its chain's end offers only Lift while
// it is down.
void check_state_refusals_hidden(void) {
    fixture = "basket menu";
    fixture_line = 0;
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/shaft-up.sav");
    open_target(108);
    require(action_offered("lower") && !action_offered("lift"), "the raised basket offered Lift");
    choose_verb("lower");
    finish_turn();
    require(text_has(response, "lowered to the bottom"), "Lower did not lower the basket");
    // At the top of the shaft the lowered basket is its chain's end.
    open_target(203);
    require(action_offered("lift") && !action_offered("lower") && !action_offered("take") &&
            !action_offered("enter"), "the lowered basket offered more than Lift");
    choose_verb("lift");
    finish_turn();
    require(text_has(response, "raised to the top"), "Lift did not raise the basket");
    open_target(108);
    require(action_offered("lower") && !action_offered("lift"), "the raised basket offered Lift again");
    update(KEY_B);
    puts("The shaft basket offered only the move it can make.");
}

// The story's opening credits move to How to play, so a new game opens on the
// first room. Zork III's opening dream comes before its credits and stays.
void check_opening_credits(void) {
    fixture = "opening credits";
    fixture_line = 0;
    static const char *const first[] = {"West of House", "Inside the Barrow", "As in a dream"};
    static const char *const room[] = {"West of House", "Inside the Barrow", "Endless Stair"};
    for (unsigned game = 0; game < CHAPTERS; game++) {
        start_story(game, 7);
        require(!text_has(response, "Serial number") && !text_has(response, "Infocom interactive fiction") &&
                !text_has(response, "All rights reserved"), "the opening reply kept the story's credits");
        require(!strncmp(response, first[game], strlen(first[game])) && text_has(response, room[game]),
                "the opening reply lost its first room");
        require(text_has(chapters[game].legal, "Serial number"), "How to play has no credits for this chapter");
    }
    puts("Opening credits moved to How to play for all three chapters.");
}

static bool room_action_offered(const char *name) {
    for (unsigned row = 0; row < list_count(); row++)
        if (!strcmp(room_options[room_option_at(row)].name, name)) return true;
    return false;
}

// Room actions lists Take all, Drop all, Pray, Launch and Dive only where they
// can do something, and Command words still offers each verb anywhere.
void check_room_action_filter(void) {
    fixture = "Room actions filter";
    fixture_line = 0;
    start_story(0, 7);
    open_room_actions();
    require(list_count() == 10 && room_action_offered("Listen") && room_action_offered("Other actions...") && room_action_offered("Look") &&
            !room_action_offered("Take all") && !room_action_offered("Drop all") &&
            !room_action_offered("Pray") && !room_action_offered("Launch") && !room_action_offered("Dive"),
            "West of House offered room actions that do nothing there");
    room_option("Enter command...");
    expect_screen(COMMAND);
    require(command_word_offered('p' - 'a', "pray") && command_word_offered('l' - 'a', "launch") &&
            command_word_offered('d' - 'a', "dive") && command_word_offered('t' - 'a', "take"),
            "Command words no longer offered a hidden room action's verb");
    update(KEY_B);
    expect_screen(ROOM_ACTIONS);
    update(KEY_B);
    send_command("open mailbox"); finish_turn();
    open_room_actions();
    require(room_action_offered("Take all") && !room_action_offered("Drop all"),
            "the leaflet in the open mailbox did not offer Take all alone");
    update(KEY_B);
    send_command("take leaflet"); finish_turn();
    open_room_actions();
    require(room_action_offered("Drop all") && !room_action_offered("Take all"),
            "carrying the leaflet did not offer Drop all alone");
    update(KEY_B);

    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/route-129-lit.sav");
    open_room_actions();
    require(room_action_offered("Pray") && !room_action_offered("Dive"), "the Altar did not offer Pray");
    update(KEY_B);
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-184-lit.sav");
    open_room_actions();
    require(room_action_offered("Dive") && !room_action_offered("Pray") && !room_action_offered("Launch"),
            "Zork III's lake did not offer Dive");
    update(KEY_B);
    puts("Room actions offered only useful options, and Command words kept every verb.");
}

void check_interaction_consistency(void) {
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

    select_row(3);
    tap_button('a');
    expect_screen(COMMAND);
    tap_button('s');
    render();
    require(keyboard.browsing && footer_has("Page", UI_PAPER), "missing word paging hint");
    tap_button('a');
    require(keyboard.length && !keyboard.browsing, "A did not add a word");
    for (unsigned i = keyboard.length; i; i--) tap_button('b');
    require(!keyboard.length, "B did not clear the draft");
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
        require(nav.selected == 2, "Up from New game did not skip Continue to How to play");
        update(KEY_DOWN);
        require(nav.selected == 1, "Down from How to play did not skip Continue to New game");
        check_how_to_play();
    }
    here.chapter = saved_chapter;
    puts("Shared interaction rules passed: Start resumes, disabled rows skip, Select clears, lists page.");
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

void check_light_meters(void) {
    fixture = "Bag light meters";
    fixture_line = 0;
    for (unsigned game = 0; game < 3; game++) {
        start_story(game, 7);
        require(z_lantern_turns_remaining() == chapter_rules[game].lantern_turns, "a fresh lantern did not start full");
        require(matches_remaining(game) == (game < 2 ? 5u : 0u), "a fresh matchbook did not hold five matches");
        require(zork1_candle_turns_remaining() == (game ? 0u : (unsigned)ZORK1_CANDLE_TURNS),
                "fresh candles did not start full");
    }
    require(light_meter_segments(0, 385) == 0 && light_meter_segments(1, 385) == 1 &&
            light_meter_segments(385, 385) == 5 && light_meter_segments(154, 385) == 2 &&
            light_meter_segments(155, 385) == 3, "light meter segments did not round up");

    // At the Entrance to Hades the candles burn, the lantern is off, and one match is used.
    replay_route_commands(0, "tests/fixtures/zork1-button-route.tsv", 7, "read black book", 2);
    unsigned lantern = z_lantern_turns_remaining(), candles = zork1_candle_turns_remaining();
    require(lantern && lantern < 385 && candles && candles < 75 && matches_remaining(0) == 4,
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
    unsigned before = zork1_candle_turns_remaining();
    for (unsigned i = 0; i < 20; i++) award_command("wait"); // Each wait passes three turns.
    return before - zork1_candle_turns_remaining();
}

void check_longer_light_sources(void) {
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

void check_gentler_thief(void) {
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
        unsigned score = z_global(Z_GLOBAL_SCORE);
        static const char *const die[] = {"down", "turn off brass lantern", "north", "north", "north"};
        for (unsigned i = 0; i < sizeof die / sizeof *die; i++) award_command(die[i]);
        require(zork1_player_is_ghost(), "the grue did not leave the player a spirit");
        bool forgiving = (options & DIFFICULTY_FORGIVING_DEATHS) != 0;
        require(z_global(Z_GLOBAL_SCORE) == score - (forgiving ? 0 : 10), "death scored incorrectly");
        require(z_death_penalty() == !forgiving, "death penalty warning state was incorrect");
        require(write_progress(), "could not save the death penalty");
        restore_saved_game();
        finish_turn();
        require(z_death_penalty() == !forgiving, "restoring lost the death penalty warning");
    } else {
        start_story(game, 7);
        award_command("take lamp");
        static const char *const walk[] = {"north", "south", "east", "west", "up", "down"};
        bool died = false;
        int16_t score = 0;
        for (unsigned i = 0; i < 400 && !died; i++) {
            if (i == 2) award_command("turn off lamp");
            score = (int16_t)z_global(Z_GLOBAL_SCORE);
            send_command(walk[i % 6]);
            finish_turn();
            died = text_has(response, "You have died");
        }
        require(died, "wandering in the dark never ended in death");
        // Zork II takes 10 points for a death; Zork III takes none.
        bool penalized = game == 1 && !(options & DIFFICULTY_FORGIVING_DEATHS);
        require((int16_t)z_global(Z_GLOBAL_SCORE) == score - (penalized ? 10 : 0), "death scored incorrectly");
        require(z_death_penalty() == penalized, "death penalty warning state was incorrect");
    }
    return z_parent(chapter_rules[game].lantern) == players[game];
}

// Moves from the Key Room until Zork III's earthquake breaks the aqueduct.
static unsigned moves_until_earthquake(unsigned options) {
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-39-lit.sav");
    z_set_difficulty(options);
    require(here.room_object == ZORK3_KEY_ROOM && !z_global(ZORK3_EARTHQUAKE_DONE), "wrong earthquake checkpoint");
    unsigned start = z_global(Z_GLOBAL_MOVES);
    for (unsigned i = 0; i < 200 && !z_global(ZORK3_EARTHQUAKE_DONE); i++) award_command("wait");
    require(z_global(ZORK3_EARTHQUAKE_DONE), "the earthquake never came");
    require(!z_global(ZORK3_AQUEDUCT_LINK_OPEN), "the earthquake left the aqueduct whole");
    unsigned moves = z_global(Z_GLOBAL_MOVES) - start;
    z_set_difficulty(0);
    return moves;
}

void check_earthquake_hazard(void) {
    fixture = "earthquake hazard";
    fixture_line = 0;
    unsigned normal = moves_until_earthquake(0), slower = moves_until_earthquake(DIFFICULTY_HAZARDS);
    require(slower >= normal * 2 - 6, "More time in hazards did not slow the earthquake");
    printf("More time in hazards slowed Zork III's earthquake from %u to %u moves.\n", normal, slower);
}

void check_keep_belongings(void) {
    fixture = "keep belongings on death";
    for (unsigned game = 0; game < CHAPTERS; game++) {
        require(!carried_after_death(game, 0), "dying did not scatter the lantern");
        require(carried_after_death(game, DIFFICULTY_BELONGINGS), "dying took the lantern despite the option");
        if (game) continue;
        static const char *const walk[] = {"up", "north", "north", "north", "southeast", "east", "down",
                                           "south", "south", "pray"};
        for (unsigned i = 0; i < sizeof walk / sizeof *walk; i++) award_command(walk[i]);
        require(!zork1_player_is_ghost() && z_parent(chapter_rules[0].lantern) == 44,
                "the resurrected player lost the lantern");
    }
    require(!carried_after_death(0, DIFFICULTY_FORGIVING_DEATHS), "forgiving deaths changed belongings");
    require(carried_after_death(0, DIFFICULTY_FORGIVING_DEATHS | DIFFICULTY_BELONGINGS),
            "forgiving deaths prevented keeping belongings");
    require(!carried_after_death(1, DIFFICULTY_FORGIVING_DEATHS), "forgiving deaths changed Zork II belongings");
    require(!carried_after_death(2, DIFFICULTY_FORGIVING_DEATHS), "forgiving deaths changed Zork III belongings");
    save_write_difficulty(SRAM, 0);
    puts("Keep belongings on death passed for all three chapters and a Zork I resurrection.");
}

// Zork II's Small Room offers its south wall in Paths until the curtain door
// closes, then says to pay the gnome. He hands back what isn't a treasure, and
// either strands the player or takes a treasure the demon needs; each of
// those, and Zork I's broken egg and death penalty, shows the dead-end alert
// once.
static void enter_small_room(void) {
    save_write_difficulty(SRAM, 0);
    replay_route_commands(1, "tests/fixtures/zork2-button-route.tsv", 4372, "walk through north wall", 1);
    award_command("walk through north wall");
    require(here.room_object == ZORK2_BANK_SMALL_ROOM, "the curtain did not lead to the Small Room");
    // The way in is the way back: Paths offers the south wall while the door is open.
    require(!room_warning(), "the open curtain door gave a warning");
    collect_paths();
    require(path_count == 1 && path_options[0] == PATH_COMMAND && !strcmp(path_name(PATH_COMMAND), "South wall") &&
            !strcmp(path_command(PATH_COMMAND), "walk through south wall"),
            "Paths did not offer the Small Room's south wall");
    require(direction_to_previous_room() == PATH_COMMAND, "the south wall was not marked Way back");
    require(!path_restriction(1, here.room_object, PATH_COMMAND, ZORK2_DEPOSITORY), "the open door was blocked");
    for (unsigned i = 0; i < 8 && z_parent(ZORK2_GNOME_OF_ZURICH) != ZORK2_BANK_SMALL_ROOM; i++) {
        award_command("wait");
        require(nav.screen != DEAD_END, "the Small Room was a dead end before the gnome came");
    }
    require(z_parent(ZORK2_GNOME_OF_ZURICH) == ZORK2_BANK_SMALL_ROOM, "the gnome never came");
    require(!room_warning(), "the gnome's visit showed a countdown");
    const char *blocked = path_restriction(1, here.room_object, PATH_COMMAND, ZORK2_DEPOSITORY);
    require(blocked && !strcmp(blocked, "Pay gnome"), "the closed door's path did not say to pay the gnome");
}

static bool lists_action(const char *name);

// Waving, eating or reading the boat from inside it once put it inside itself
// and left the story running forever.
void check_boat_inside_itself(void) {
    static const char *const commands[] = {"wave magic boat", "eat magic boat", "read magic boat"};
    fixture = "boat inside itself";
    for (unsigned i = 0; i < sizeof commands / sizeof *commands; i++) {
        restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/boat-with-lantern.sav");
        unsigned room = here.room_object, moves = z_global(Z_GLOBAL_MOVES);
        award_command(commands[i]);
        require(text_has(response, "Your progress is unchanged") && here.room_object == room &&
                z_global(Z_GLOBAL_MOVES) == moves && z_parent(chapters[0].player) == ZORK1_MAGIC_BOAT &&
                z_parent(ZORK1_MAGIC_BOAT) == room, "putting the boat inside itself was not undone");
        award_command("get out of magic boat");
        require(!text_has(response, "Your progress is unchanged"), "the story did not go on after the boat");
    }
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/boat-with-lantern.sav");
    pick_object(ZORK1_MAGIC_BOAT);
    while (menu_filter_running) step_primary_menu_filter();
    choose_group(USE);
    require(!lists_action("Wave"), "the menu offered to wave the boat from inside it");
    puts("The boat cannot be put inside itself.");
}

// Aboard a boat, basket, bucket or machine, the first R from Room focuses
// what the player rides in, ahead of the things inside it.
static void require_vehicle_first(unsigned vehicle, const char *message) {
    require(here.room_object && z_parent(chapters[here.chapter].player) == vehicle, "the player was not aboard");
    require(nav.screen == EXPLORE && here.nearby.count > 1, "nothing else was in view aboard");
    forget_focus_order();
    tap_button('r');
    require(focus < here.nearby.count && here.nearby.id[focus] == vehicle, message);
    rendered_box_object = 0;
    render();
    require(rendered_box_object == vehicle, message);
}

void check_vehicle_focus_first(void) {
    fixture = "vehicle focus first";
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/boat-with-lantern.sav");
    require_vehicle_first(ZORK1_MAGIC_BOAT, "R did not focus the boat first");
    replay_route_commands(1, "tests/fixtures/zork2-button-route.tsv", 4372, "pour water in bucket", 1);
    require_vehicle_first(ZORK2_BUCKET, "R did not focus the bucket first");
    replay_route_commands(1, "tests/fixtures/zork2-button-route.tsv", 4372, "open receptacle", 1);
    require_vehicle_first(ZORK2_BALLOON, "R did not focus the basket first");
    replay_route_commands(2, "tests/fixtures/zork3-button-route.tsv", 15, "set dial to 776", 1);
    require_vehicle_first(ZORK3_GOLD_MACHINE, "R did not focus the time machine first");
    puts("R focuses the boat, bucket, basket and time machine before what is inside.");
}

// A chapter that ends with a last death has not been completed.
void check_lost_titles(void) {
    static const struct { const char *route, *stop, *title; unsigned seed; } chapters_lost[] = {
        {"tests/fixtures/zork1-button-route.tsv", "attack troll with sword", "Zork I ended", 7},
        {"tests/fixtures/zork2-button-route.tsv", "take pearl necklace", "Zork II ended", 4372},
    };
    static const char *const ways[] = {"turn off lamp", "north", "east", "south", "west", "down", "jump", "up"};
    fixture = "lost titles";
    for (unsigned game = 0; game < 2; game++) {
        replay_route_commands(game, chapters_lost[game].route, chapters_lost[game].seed, chapters_lost[game].stop, 1);
        unsigned random = 1;
        for (unsigned turn = 0; turn < 1000 && nav.screen != FINISHED; turn++) {
            random = random * 1103515245u + 12345u;
            award_command(ways[(random >> 16) % (sizeof ways / sizeof *ways)]);
            if (nav.screen == DEAD_END || nav.screen == DEATH_REPLY) nav.screen = EXPLORE;
        }
        require(nav.screen == FINISHED && status.finished_prompt, "dying again and again did not end the chapter");
        require(!status.successful_ending && !strcmp(finished_title(), chapters_lost[game].title),
                "a lost chapter was titled as complete");
    }
    puts("Lost chapters have their own titles.");
}

// Whether the picture has anything drawn below an alert or achievement box.
static bool below_notice_box(void) {
    render();
    for (int y = 82; y < TEXT_Y; y++)
        for (int x = 0; x < SCREEN_W; x++)
            if (visual_qa_pixel(x, y) != visual_qa_pixel(0, 82)) return true;
    return false;
}

void check_dead_ends(void) {
    fixture = "dead ends";
    fixture_line = 0;
    replay_route_commands(1, "tests/fixtures/zork2-button-route.tsv", 4372, "walk through north wall", 2);
    award_command("walk through north wall");
    require(here.room_object == ZORK2_VAULT, "the curtain did not lead to the Vault");
    collect_paths();
    require(path_count == 1 && !strcmp(path_name(PATH_COMMAND), "North wall") &&
            direction_to_previous_room() == PATH_COMMAND, "Paths did not offer the Vault's north wall back");
    walk_to(PATH_COMMAND, ZORK2_DEPOSITORY);
    require(here.room_object == ZORK2_DEPOSITORY, "the Vault's north wall did not lead to the Depository");
    enter_small_room();
    award_command("give lamp to gnome");
    require(z_parent(ZORK2_LAMP) == chapters[1].player, "the gnome kept the lamp");
    require(text_has(response, "handing it back to you"), "the gnome's refusal was not rewritten");
    for (unsigned i = 0; i < 8 && nav.screen != DEAD_END; i++) award_command("wait");
    require(nav.screen == DEAD_END, "being stranded in the Small Room showed no alert");
    require(nav.selected == DEAD_END_RESTART, "the alert offered a save that does not exist");
    tap_button('a');
    expect_screen(DEAD_END_CONFIRM);
    require(!nav.selected, "Restart did not default to Cancel");
    tap_button('a');
    expect_screen(DEAD_END);
    require(nav.selected == DEAD_END_RESTART, "Cancel lost the restart selection");
    tap_button('d');
    tap_button('d');
    require(nav.selected == DEAD_END_RESTART, "the cursor stopped on Restore last save without a save");
    tap_button('d');
    tap_button('a');
    expect_screen(EXPLORE);
    award_command("wait");
    require(nav.screen != DEAD_END, "the same dead end alerted twice");

    enter_small_room();
    require(write_progress(), "could not save in the Small Room");
    award_command("give portrait to gnome");
    require(nav.screen == DEAD_END, "paying the gnome the demon's portrait showed no alert");
    require(nav.selected == DEAD_END_RESTORE, "the alert did not offer the save");
    tap_button('a');
    expect_screen(DEAD_END_CONFIRM);
    require(!nav.selected, "Restore did not default to Cancel");
    tap_button('d');
    tap_button('b');
    expect_screen(DEAD_END);
    require(nav.selected == DEAD_END_RESTORE, "Back lost the restore selection");
    tap_button('a');
    tap_button('d');
    tap_button('a');
    finish_turn();
    require(here.room_object == ZORK2_BANK_SMALL_ROOM && z_parent(ZORK2_BANK_PORTRAIT) == chapters[1].player,
            "Restore last save did not bring the portrait back");
    require(nav.screen != DEAD_END, "restoring showed the alert again");

    replay_route_commands(0, "tests/fixtures/zork1-button-route.tsv", 7, "down", 1);
    award_command("throw egg");
    require(nav.screen == DEAD_END, "breaking the egg showed no alert");
    // The host build has no cartridge story for Restart chapter to load.
    tap_button('d');
    require(nav.selected == DEAD_END_CONTINUE, "Continue anyway did not follow Restart chapter");
    tap_button('a');
    expect_screen(EXPLORE);
    award_command("take egg");
    require(nav.screen != DEAD_END, "the broken egg alerted twice");

    replay_route_commands(0, "tests/fixtures/zork1-button-route.tsv", 7, "read black book", 1);
    static const char *const die[] = {"down", "turn off brass lantern", "north", "north", "north"};
    for (unsigned i = 0; i < sizeof die / sizeof *die; i++) award_command(die[i]);
    // How the player died comes first, and the alert once it has been read.
    expect_screen(DEATH_REPLY);
    require(!page && page_count > 1 && text_has(response, "You have died"), "the death was not shown from its start");
    tap_button('a');
    require(page == 1 && nav.screen == DEATH_REPLY, "A did not turn the death's page");
    tap_button('b');
    require(page + 1 == page_count && nav.screen == DEATH_REPLY, "B did not skip to the death's last page");
    tap_button('<');
    tap_button('>');
    require(page + 1 == page_count && nav.screen == DEATH_REPLY, "paging left the death early");
    tap_button('a');
    require(nav.screen == DEAD_END, "the death penalty showed no alert");
    continue_past_dead_end();

    // Zork III: the earthquake strands a strange key left short of the break,
    // and not one carried across the aqueduct first.
    static const char *const crossings[][5] = {{NULL}, {"open manhole cover", "down", "north", "north", "north"}};
    for (unsigned crossed = 0; crossed < 2; crossed++) {
        restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-39-lit.sav");
        award_command("take strange key");
        for (unsigned i = 0; crossed && i < 5; i++) award_command(crossings[1][i]);
        bool alerted = false;
        for (unsigned i = 0; i < 80 && !z_global(ZORK3_EARTHQUAKE_DONE); i++) {
            award_command("wait");
            alerted |= nav.screen == DEAD_END;
        }
        require(z_global(ZORK3_EARTHQUAKE_DONE), "the earthquake never came");
        require(alerted == !crossed, crossed ? "a key carried across the aqueduct alerted"
                                             : "the earthquake stranding the key showed no alert");
        require(crossed || !strcmp(dead_end_reason, "The earthquake trapped the strange key"),
                "the stranded key's alert did not name the earthquake");
    }
    // Holding the key in the Key Room once the spray wears off is no dead end
    // while the aqueduct still stands.
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-39-lit.sav");
    for (unsigned i = 0; i < 3; i++) award_command("wait");
    require(!zork3_repellent_working() && !z_global(ZORK3_EARTHQUAKE_DONE), "wrong stranded key checkpoint");
    award_command("take strange key");
    require(z_parent(ZORK3_STRANGE_KEY) == chapters[2].player && nav.screen != DEAD_END,
            "taking the strange key before the earthquake alerted");
    // The earthquake comes on a clock from the start, so a player still north
    // of the lake hears at once that the key can no longer be brought out.
    replay_route_commands(2, "tests/fixtures/zork3-button-route.tsv", 15, "enter lake", 1);
    bool quake_alerted = false;
    for (unsigned i = 0; i < 80 && !z_global(ZORK3_EARTHQUAKE_DONE); i++) {
        require(nav.screen != DEAD_END, "the key alerted before the earthquake");
        award_command("wait");
        quake_alerted = nav.screen == DEAD_END;
    }
    require(quake_alerted && !z_global(ZORK3_REPELLENT_USED) && !strcmp(dead_end_reason, "The earthquake trapped the strange key"),
            "the earthquake before the Key Room showed no alert");
    continue_past_dead_end();

    // Zork II's cakes: eaten too soon or in the wrong place the candy can't be
    // fetched, while eating them in turn is how it is.
    static const char *const cakes[][3] = {
        {"eat blue cake"}, {"take green cake", "west", "eat green cake"}, {"eat green cake", "eat blue cake"},
    };
    for (unsigned i = 0; i < sizeof cakes / sizeof *cakes; i++) {
        replay_route_commands(1, "tests/fixtures/zork2-button-route.tsv", 4372, "eat green cake", 1);
        for (unsigned c = 0; c < 3 && cakes[i][c]; c++) {
            require(nav.screen != DEAD_END && nav.screen != DEATH_REPLY, "a cake alerted before it was wasted");
            award_command(cakes[i][c]);
        }
        require(nav.screen == DEAD_END || nav.screen == DEATH_REPLY, "wasting a cake before the candy showed no alert");
    }
    replay_route_commands(1, "tests/fixtures/zork2-button-route.tsv", 4372, "eat blue cake", 1);
    award_command("eat blue cake");
    require(here.room_object == ZORK2_TEA_ROOM && nav.screen != DEAD_END, "eating the cakes in turn alerted");

    // Losing every paper is no dead end: the balloon's receptacle burns
    // anything that fits, and the letter opener lasts the whole trip.
    replay_route_commands(1, "tests/fixtures/zork2-button-route.tsv", 4372, "put newspaper in receptacle", 1);
    static const uint8_t papers[] = {ZORK2_NEWSPAPER, ZORK2_BANK_BROCHURE, ZORK2_GREEN_PIECE_OF_PAPER};
    for (unsigned i = 0; i < sizeof papers; i++) stage_object(papers[i], 0);
    stage_object(ZORK2_LETTER_OPENER, chapters[1].player);
    static const char *const fly[] = {"put letter opener in receptacle", "light match", "burn letter opener with match",
                                      "wait", "wait", "land"};
    for (unsigned i = 0; i < sizeof fly / sizeof *fly; i++) {
        award_command(fly[i]);
        require(nav.screen != DEAD_END, "losing the balloon's papers alerted though other things burn");
    }
    require(here.room_object == ZORK2_NARROW_LEDGE, "the letter opener did not fly the balloon to the Narrow Ledge");

    // Zork III: the waybread matters before the old man comes, not once he has it.
    replay_route_commands(2, "tests/fixtures/zork3-button-route.tsv", 9, "wake man", 1);
    award_command("eat waybread");
    require(nav.screen == DEAD_END, "eating the waybread beside the old man showed no alert");
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-109-lit.sav");
    award_command("take waybread");
    award_command("eat waybread");
    require(!object_in_play(ZORK3_WAYBREAD) && !z_parent(ZORK3_OLD_MAN) && nav.screen == DEAD_END,
            "eating the waybread before the old man came showed no alert");

    // The Royal Puzzle's ladder block pushed against the far wall.
    replay_route_commands(2, "tests/fixtures/zork3-button-route.tsv", 9, "push east wall", 1);
    static const char *const shove[] = {"push east wall", "south", "south", "east", "east", "north", "push east wall"};
    for (unsigned i = 0; i < sizeof shove / sizeof *shove; i++) {
        require(nav.screen != DEAD_END, "the Royal Puzzle alerted before its ladder was stuck");
        award_command(shove[i]);
    }
    require(nav.screen == DEAD_END, "sticking the Royal Puzzle's ladder showed no alert");
    // A box over the picture hides half of the Floor strip, so the rest goes too.
    require(!below_notice_box(), "the Royal Puzzle's Floor strip showed under the alert");
    continue_past_dead_end();
    require(below_notice_box(), "the Royal Puzzle's Floor strip did not come back after the alert");
    award_notice_frames = 1;
    require(!below_notice_box(), "the Royal Puzzle's Floor strip showed under an achievement");
    award_notice_frames = 0;
    // Two pushes lose it with the ladder still free, but not with the sword in
    // hand, which is a way out until the last revival is used up.
    for (unsigned deaths = 0; deaths < 5; deaths++) {
        replay_route_commands(2, "tests/fixtures/zork3-button-route.tsv", 9, "push east wall", 1);
        if (deaths) stage_object(ZORK3_SWORD, chapters[2].player);
        stage_global(ZORK3_DEATHS, deaths ? deaths - 1 : 0);
        award_command("push east wall");
        require(nav.screen != DEAD_END, "the Royal Puzzle's first push alerted");
        award_command("push east wall");
        require((nav.screen == DEAD_END) == (!deaths || deaths == 4), "losing the Royal Puzzle alerted wrongly");
    }
    // What is set down there leaves the object tree until the player is back.
    static const char *const belongings[] = {"wooden staff", "strange key", "golden ring", "waybread", "torch"};
    replay_route_commands(2, "tests/fixtures/zork3-button-route.tsv", 9, "push east wall", 1);
    for (unsigned i = 0; i < sizeof belongings / sizeof *belongings; i++) {
        char drop[32];
        snprintf(drop, sizeof drop, "drop %s", belongings[i]);
        award_command(drop);
    }
    award_command("push east wall");
    require(!z_parent(ZORK3_WOODEN_STAFF) && nav.screen != DEAD_END, "what was set down in the puzzle was called lost");
    award_command("west");
    award_command("take wooden staff");
    require(z_parent(ZORK3_WOODEN_STAFF) == chapters[2].player, "the staff was not where it was set down");

    // Zork II: the bank gnome boxes up the candy before the lizard has it.
    enter_small_room();
    for (unsigned i = 0; i < 8 && z_parent(ZORK2_GNOME_OF_ZURICH) != ZORK2_BANK_SMALL_ROOM; i++) award_command("wait");
    stage_object(ZORK2_CANDY, chapters[1].player);
    stage_global(ZORK2_LIZARD_ASLEEP, 0);
    award_command("give candy to gnome");
    require(nav.screen == DEAD_END && !object_in_play(ZORK2_CANDY),
            "the candy paid to the gnome showed no alert");

    // Zork I's exorcism: candles vaporized by the torch, burned down, or no
    // match left to relight them once the bell drops them.
    static const char *const ruin[][2] = {{"blow out candles", "light candles with torch"}};
    replay_route_commands(0, "tests/fixtures/zork1-button-route.tsv", 7, "ring brass bell", 1);
    for (unsigned i = 0; i < 2; i++) award_command(ruin[0][i]);
    require(nav.screen == DEAD_END && !z_parent(ZORK1_CANDLES), "vaporizing the candles showed no alert");
    replay_route_commands(0, "tests/fixtures/zork1-button-route.tsv", 7, "ring brass bell", 1);
    bool alerted = false;
    for (unsigned i = 0; i < 8 && !alerted; i++) {
        award_command("light match");
        alerted = nav.screen == DEAD_END;
        if (!alerted) award_command("drop match");
        alerted |= nav.screen == DEAD_END;
    }
    require(alerted && z_global(ZORK1_MATCH_COUNT) <= 1, "using up the matches showed no alert");
    replay_route_commands(0, "tests/fixtures/zork1-button-route.tsv", 7, "ring brass bell", 1);
    alerted = false;
    for (unsigned i = 0; i < 120 && !alerted; i++) {
        award_command("wait");
        alerted = nav.screen == DEAD_END;
    }
    require(alerted && !zork1_candle_turns_remaining(), "the candles burning down showed no alert");

    // A treasure inside something the river takes goes with it.
    replay_route_commands(0, "tests/fixtures/zork1-button-route.tsv", 7, "get out of magic boat", 1);
    award_command("throw red buoy in river");
    require(nav.screen == DEAD_END && !object_in_play(ZORK1_LARGE_EMERALD),
            "the emerald lost inside the buoy showed no alert");
    require(!strcmp(dead_end_reason, "Lost for good: Large emerald"), "the lost emerald was not named");

    // The egg lost whole, with the canary in it, is gone and not broken. The
    // emerald goes in the same throw, but the alert keeps the first name.
    replay_route_commands(0, "tests/fixtures/zork1-button-route.tsv", 7, "get out of magic boat", 1);
    stage_object(ZORK1_CANARY, ZORK1_EGG);
    stage_object(ZORK1_EGG, ZORK1_BIRDS_NEST);
    stage_object(ZORK1_LARGE_EMERALD, ZORK1_BIRDS_NEST);
    stage_object(ZORK1_BIRDS_NEST, chapters[0].player);
    award_command("throw nest in river");
    require(nav.screen == DEAD_END && !object_in_play(ZORK1_EGG) &&
                !strcmp(dead_end_reason, "Lost for good: Jewel-encrusted egg"),
            "the egg lost whole was not named");

    // Zork I's tools, each lost (as the river takes them) before its job is
    // done, and the screwdriver once the diamond is made.
    static const struct {
        const char *stop;
        unsigned occurrence, tool;
    } tools[] = {
        {"turn switch with screwdriver", 1, ZORK1_SCREWDRIVER}, {"take small pile of coal", 1, ZORK1_COAL},
        {"dig sand with shovel", 1, ZORK1_SHOVEL},              {"inflate plastic with pump", 1, ZORK1_AIR_PUMP},
        {"turn bolt with wrench", 1, ZORK1_WRENCH},             {"tie rope to wooden railing", 1, ZORK1_ROPE},
    };
    for (unsigned i = 0; i < sizeof tools / sizeof *tools; i++) {
        replay_route_commands(0, "tests/fixtures/zork1-button-route.tsv", 7, tools[i].stop, tools[i].occurrence);
        require(nav.screen != DEAD_END, "a tool's checkpoint was already a dead end");
        stage_object(tools[i].tool, 0);
        award_command("wait");
        require(nav.screen == DEAD_END, "losing a tool before its job showed no alert");
    }
    // The boat burns, folded or inflated, and matters until the buoy is taken.
    static const struct { const char *stop, *burn; bool alert; } boats[] = {
        {"inflate plastic with pump", "burn plastic with torch", true},
        {"get out of magic boat", "burn magic boat with torch", false},
    };
    for (unsigned i = 0; i < sizeof boats / sizeof *boats; i++) {
        replay_route_commands(0, "tests/fixtures/zork1-button-route.tsv", 7, boats[i].stop, 1);
        if (!boats[i].alert) award_command("get out of magic boat");
        require(nav.screen != DEAD_END, "the boat's checkpoint was already a dead end");
        award_command(boats[i].burn);
        require(!object_in_play(ZORK1_MAGIC_BOAT) && !object_in_play(ZORK1_PILE_OF_PLASTIC), "the boat did not burn");
        require((nav.screen == DEAD_END) == boats[i].alert, "burning the boat alerted wrongly");
    }
    // The garlic matters while the jade is still with the bat.
    for (unsigned taken = 0; taken < 2; taken++) {
        replay_route_commands(0, "tests/fixtures/zork1-button-route.tsv", 7,
                              taken ? "put jade figurine in trophy case" : "open brown sack", 1);
        if (!taken) award_command("open brown sack");
        else stage_object(ZORK1_GARLIC, chapters[0].player);
        award_command("eat clove of garlic");
        require(!object_in_play(ZORK1_GARLIC), "the garlic was not eaten");
        require((nav.screen == DEAD_END) == !taken, "eating the garlic alerted wrongly");
    }
    // The troll: the nasty knife does instead of the sword, but not nothing.
    replay_route_commands(0, "tests/fixtures/zork1-button-route.tsv", 7, "north", 3);
    require(here.room_object == ZORK1_CELLAR && object_in_play(ZORK1_TROLL), "the troll checkpoint moved");
    stage_object(ZORK1_SWORD, 0);
    award_command("wait");
    require(nav.screen != DEAD_END, "losing the sword alerted while the nasty knife was left");
    stage_object(ZORK1_NASTY_KNIFE, 0);
    award_command("wait");
    require(nav.screen == DEAD_END, "losing every blade before the troll showed no alert");
    replay_route_commands(0, "tests/fixtures/zork1-button-route.tsv", 7, "put huge diamond in basket", 1);
    stage_object(ZORK1_SCREWDRIVER, 0);
    award_command("wait");
    require(nav.screen != DEAD_END, "losing the screwdriver after the diamond alerted");

    // Zork I: the thief dies before he has opened the egg.
    replay_route_commands(0, "tests/fixtures/zork1-button-route.tsv", 7, "attack thief with nasty knife", 1);
    stage_attribute(ZORK1_EGG, ATTR_OPEN, false);
    for (unsigned i = 0; i < 10 && object_in_play(ZORK1_THIEF) && nav.screen != DEAD_END; i++)
        award_command("attack thief with nasty knife");
    require(!object_in_play(ZORK1_THIEF) && nav.screen == DEAD_END, "the thief dying with the egg shut showed no alert");

    // Zork I: the lantern gone before the torch, which a match still reaches.
    replay_route_commands(0, "tests/fixtures/zork1-button-route.tsv", 7, "take brass lantern", 1);
    stage_object(ZORK1_BRASS_LANTERN, 0);
    award_command("wait");
    require(nav.screen != DEAD_END, "losing the lantern alerted while the matches were left");
    stage_object(ZORK1_MATCHBOOK, 0);
    award_command("wait");
    require(nav.screen == DEAD_END, "losing every light before the torch showed no alert");
    // The lost matchbook is an exorcism dead end too; ask for the light one alone.
    uint64_t seen = 0, kind = 0;
    const char *reason = zork1_dead_end(&seen, ~(1ull << 34), &kind);
    require(reason && kind == 1ull << 34, "no light for the torch was not its own dead end");

    // Zork I: the boat punctured, which the gunk patches until it's gone.
    replay_route_commands(0, "tests/fixtures/zork1-button-route.tsv", 7, "enter magic boat", 1);
    stage_object(ZORK1_SWORD, chapters[0].player);
    award_command("enter magic boat");
    require(object_in_play(ZORK1_PUNCTURED_BOAT) && nav.screen != DEAD_END, "the punctured boat alerted with the gunk left");
    stage_object(ZORK1_VISCOUS_MATERIAL, 0);
    award_command("wait");
    require(nav.screen == DEAD_END, "a punctured boat with no gunk showed no alert");

    // Zork II: the matches light the brick's fuse, so the last one matters
    // only if it goes out before that.
    replay_route_commands(1, "tests/fixtures/zork2-button-route.tsv", 4372, "put newspaper in receptacle", 1);
    for (unsigned i = 0; i < 5; i++) {
        require(nav.screen != DEAD_END, "a match alerted before the last had gone out");
        award_command("light match");
        require(nav.screen != DEAD_END, "a burning match alerted");
        award_command("extinguish match");
    }
    require(nav.screen == DEAD_END, "using up the matches showed no alert");
    replay_route_commands(1, "tests/fixtures/zork2-button-route.tsv", 4372, "burn black string with match", 1);
    stage_global(ZORK2_MATCH_COUNT, 1); // The match burning now is the last.
    require(z_attr(ZORK2_MATCHBOOK, ATTR_LIT), "the fuse's match was not burning");
    static const char *const blast[] = {"burn black string with match", "north", "wait", "wait", "wait", "wait"};
    for (unsigned i = 0; i < sizeof blast / sizeof *blast && !z_attr(ZORK2_BOX, ATTR_OPEN); i++) {
        award_command(blast[i]);
        require(nav.screen != DEAD_END, "the last match alerted though it lit the fuse");
    }
    require(z_attr(ZORK2_BOX, ATTR_OPEN), "the last match's fuse did not open the safe");
    // The string burned away from the brick, though not while it still burns.
    replay_route_commands(1, "tests/fixtures/zork2-button-route.tsv", 4372, "put brick in hole", 1);
    award_command("light match");
    award_command("burn black string with match");
    require(object_in_play(ZORK2_BLACK_STRING) && nav.screen != DEAD_END, "the string alerted before it had burned");
    award_command("wait");
    require(!object_in_play(ZORK2_BLACK_STRING) && nav.screen == DEAD_END, "burning the string showed no alert");
    // The newspaper is only one of the papers that lift the balloon.
    replay_route_commands(1, "tests/fixtures/zork2-button-route.tsv", 4372, "put newspaper in receptacle", 1);
    award_command("drop newspaper");
    award_command("light match");
    award_command("burn newspaper with match");
    require(!object_in_play(ZORK2_NEWSPAPER) && nav.screen != DEAD_END, "burning the newspaper alerted");
    // The balloon drifting off from the narrow ledge strands the crown, and
    // carried out over the mountains it takes the player along.
    replay_route_commands(1, "tests/fixtures/zork2-button-route.tsv", 4372, "stand", 3);
    award_command("stand");
    award_command("untie braided wire");
    for (unsigned i = 0; i < 6 && object_in_play(ZORK2_BALLOON); i++) {
        require(nav.screen != DEAD_END, "the balloon alerted while still in sight");
        award_command("wait");
    }
    require(!object_in_play(ZORK2_BALLOON) && nav.screen == DEAD_END, "the balloon drifting off showed no alert");
    replay_route_commands(1, "tests/fixtures/zork2-button-route.tsv", 4372, "land", 1);
    for (unsigned i = 0; i < 6 && object_in_play(ZORK2_BALLOON); i++) award_command("wait");
    read_death_reply();
    // The lamp burns out with the safe still shut.
    replay_route_commands(1, "tests/fixtures/zork2-button-route.tsv", 4372, "answer \"well\"", 1);
    for (unsigned i = 0; i < 1000 && z_lantern_has_fuel(); i++) {
        require(nav.screen != DEAD_END, "the lamp alerted while it still had fuel");
        award_command("wait");
    }
    require(!z_lantern_has_fuel() && nav.screen == DEAD_END, "the lamp burning out showed no alert");
    // The Wizard's Fluoresce spell lights the player for good, but the way out
    // of the Crypt shows only in the dark.
    replay_route_commands(1, "tests/fixtures/zork2-button-route.tsv", 4372, "answer \"well\"", 1);
    enum { ALWAYS_LIT = 26 };
    stage_global(ALWAYS_LIT, 1);
    award_command("wait");
    require(nav.screen == DEAD_END, "glowing for good showed no alert");
    continue_past_dead_end();
    for (unsigned i = 0; i < 1000 && z_lantern_has_fuel(); i++) award_command("wait");
    require(!z_lantern_has_fuel() && nav.screen != DEAD_END, "a lamp nobody needs alerted as it burned out");
    replay_route_commands(1, "tests/fixtures/zork2-button-route.tsv", 4372, "open secret door", 1);
    award_command("open secret door");
    stage_global(ALWAYS_LIT, 1);
    award_command("wait");
    require(nav.screen != DEAD_END, "glowing alerted with the last door already open");
    // Dying with the wand in hand sends it to the Wizard's sealed case.
    replay_route_commands(1, "tests/fixtures/zork2-button-route.tsv", 4372, "wave wand at menhir", 1);
    require(z_parent(ZORK2_WAND) == chapters[1].player, "the route did not hold the wand");
    stage_object(ZORK2_WAND, ZORK2_TROPHY_CABINET);
    award_command("wait");
    require(nav.screen == DEAD_END, "the wand in the Wizard's case showed no alert");

    // Zork II: the red cake eaten, the iron key pushed out with no mat to
    // catch it, and the collar and wand lost.
    replay_route_commands(1, "tests/fixtures/zork2-button-route.tsv", 4372, "throw red cake in pool", 1);
    award_command("eat red cake");
    read_death_reply();
    require(nav.screen == DEAD_END && !object_in_play(ZORK2_RED_CAKE), "eating the red cake showed no alert");
    replay_route_commands(1, "tests/fixtures/zork2-button-route.tsv", 4372, "put place mat under door", 1);
    award_command("open metal lid");
    award_command("put letter opener in keyhole");
    require(nav.screen == DEAD_END && !object_in_play(ZORK2_RUSTY_IRON_KEY), "losing the iron key showed no alert");
    static const struct {
        const char *stop;
        unsigned object;
    } staged[] = {{"put collar on cerberus", ZORK2_DOG_COLLAR}, {"wave wand at menhir", ZORK2_WAND}};
    for (unsigned i = 0; i < sizeof staged / sizeof *staged; i++) {
        replay_route_commands(1, "tests/fixtures/zork2-button-route.tsv", 4372, staged[i].stop, 1);
        stage_object(staged[i].object, 0);
        award_command("wait");
        require(nav.screen == DEAD_END, "losing the collar or wand showed no alert");
    }

    // Zork III: the waybread eaten, and the Dungeon Master moving the wrong cell.
    replay_route_commands(2, "tests/fixtures/zork3-button-route.tsv", 15, "give piece of waybread to old man", 1);
    award_command("eat waybread");
    require(nav.screen == DEAD_END, "eating the waybread showed no alert");
    replay_route_commands(2, "tests/fixtures/zork3-button-route.tsv", 15, "turn dial to 4", 1);
    static const char *const wrong_cell[] = {"turn dial to 3", "press large button", "south",          "open cell door",
                                             "south",          "master, close door", "master, go North", "master, turn dial to 6"};
    for (unsigned i = 0; i < sizeof wrong_cell / sizeof *wrong_cell; i++) award_command(wrong_cell[i]);
    require(nav.screen != DEAD_END, "the wrong cell alerted before the button");
    award_command("master, push button");
    require(nav.screen == DEAD_END && z_global(Z_GLOBAL_LOCATION) == ZORK3_PRISON_CELL_ISOLATED,
            "being sealed in the wrong cell showed no alert");

    // Zork III: the Dungeon Master's amulet thrown into the flaming pit.
    replay_route_commands(2, "tests/fixtures/zork3-button-route.tsv", 15, "turn dial to 4", 1);
    award_command("throw amulet into pit");
    require(nav.screen == DEAD_END && !z_parent(ZORK3_GOLDEN_AMULET), "losing the amulet in the pit showed no alert");

    // Zork III: the lake puts out the lamp, which leaves the torch; then the torch.
    replay_route_commands(2, "tests/fixtures/zork3-button-route.tsv", 15, "drop lamp", 1);
    award_command("enter lake");
    require(nav.screen != DEAD_END && !object_in_play(ZORK3_LAMP_126), "the wet lamp alerted while the torch was left");
    static const char *const to_torch[] = {"down", "get object", "up", "west", "south", "take torch", "north"};
    for (unsigned i = 0; i < sizeof to_torch / sizeof *to_torch; i++) award_command(to_torch[i]);
    require(z_parent(ZORK3_TORCH) == chapters[2].player, "the torch was not taken");
    award_command("enter lake");
    require(nav.screen == DEAD_END && !object_in_play(ZORK3_TORCH), "losing the last light showed no alert");
    printf("Dead ends: the bank walls in Paths, the lamp handed back, and forty-one alerts.\n");
}

static bool lists_action(const char *name) {
    for (unsigned i = 0; i < action_count; i++)
        if (!strcmp(action_list[i].name, name)) return true;
    return false;
}

// More actions lists only what makes sense for the object, once each, with
// the likeliest first.
void check_more_actions_fit(void) {
    start_story(0, 7);
    send_command("open mailbox"); finish_turn();
    send_command("take leaflet"); finish_turn();
    open_bag_item("leaflet");
    choose_group(HANDLE);
    require(action_count == 2 && !strcmp(action_list[0].name, "Drop") && !strcmp(action_list[1].name, "Touch"),
            "the leaflet's Handle list is not Drop and Touch");
    tap_button('b');
    tap_button('b');
    choose_action("put", "in");
    expect_screen(SECOND_OBJECT);
    require(second.count && second.id[0] == ZORK1_MAILBOX, "Put in did not list the mailbox first");
    for (unsigned i = 0; i < second.count; i++)
        require(second.id[i] != ZORK1_WHITE_HOUSE, "Put in offered the white house");
    while (nav.screen != EXPLORE) tap_button('b');

    if (focus < here.nearby.count) tap_button('b');
    tap_button('r');
    require(here.nearby.id[focus] == ZORK1_MAILBOX, "R did not focus on the mailbox");
    tap_button('a');
    choose_group(HANDLE);
    require(!strcmp(action_list[0].name, "Close"), "the open mailbox did not list Close first");
    require(!lists_action("Open") && !lists_action("Drop") && !lists_action("Wind"),
            "the open mailbox listed an action that makes no sense for it");
    // The mailbox can't be taken, but the story has its own answer to trying.
    require(!strcmp(action_list[action_count - 1].name, "Take"), "the mailbox did not list Take last");
    choose_verb("take");
    finish_command("take small mailbox");
    require(text_has(response, "It is securely anchored."), "taking the mailbox did not get its own answer");
    while (nav.screen != EXPLORE) tap_button('b');

    // Words the parser treats as another name for a listed action stay out.
    static const ActionGroup every_group[] = {INSPECT, HANDLE, USE, COMBINE, TOOLS, MOVE};
    static const char *const duplicates[] = {"Get", "Grab", "Remove", "Press"};
    for (unsigned game = 0; game < 3; game++) {
        start_story(game, 7);
        for (unsigned id = 1; id <= z_object_count(); id++) {
            for (unsigned held = 0; held < 2; held++) {
                for (unsigned g = 0; g < sizeof every_group / sizeof *every_group; g++) {
                    action_count = story_actions_fast(game, id, held, every_group[g], action_list);
                    for (unsigned d = 0; d < sizeof duplicates / sizeof *duplicates; d++)
                        require(!lists_action(duplicates[d]), "More actions listed a duplicate action");
                }
            }
        }
    }
    action_count = 0;

    // Every action the story answers with its own line is on a menu.
    for (unsigned game = 0; game < 3; game++) {
        start_story(game, 7);
        for (unsigned i = 0; i < story_rules(game)->own_reply_count; i++) {
            const OwnReply *own = &story_rules(game)->own_replies[i];
            bool found = false;
            for (unsigned g = 0; g < sizeof every_group / sizeof *every_group; g++) {
                action_count = story_actions_fast(game, own->object, false, every_group[g], action_list);
                for (unsigned row = 0; row < action_count; row++) {
                    const Action *action = &action_list[row];
                    found |= action->verb && !strcmp(action->verb, own->verb) &&
                             (own->argument ? action->argument && !strcmp(action->argument, own->argument)
                                            : !action->argument);
                }
            }
            require(found, "an action with its own reply is on no menu");
        }
    }

    // The story asks for these though it doesn't mark the objects portable.
    start_story(2, 15);
    static const unsigned takeable[] = {ZORK3_ROPE_137, ZORK3_SHINY_OBJECT};
    for (unsigned i = 0; i < 2; i++) {
        action_count = story_actions_fast(2, takeable[i], false, HANDLE, action_list);
        require(lists_action("Take"), "Handle left out a Take the story needs");
    }
    action_count = 0;
}

// The main menu offers only ways that lead somewhere, both at once and after the
// story has been asked. Movement may add one kept for its refusal.
static void expect_stairs(unsigned stairs, bool up, bool down, const char *kept, const char *refusal) {
    pick_object(stairs);
    require(lists_action("Go up") == up && lists_action("Go down") == down, "the stairs' first menu is wrong");
    while (menu_filter_running) step_primary_menu_filter();
    require(lists_action("Go up") == up && lists_action("Go down") == down, "the stairs' settled menu is wrong");
    choose_group(MOVE);
    require(lists_action("Go up") == (up || (kept && !strcmp(kept, "up"))) &&
            lists_action("Go down") == (down || (kept && !strcmp(kept, "down"))), "the stairs' Movement menu is wrong");
    if (kept) {
        unsigned room = here.room_object;
        choose_verb(kept);
        finish_command(kept);
        require(here.room_object == room && text_has(response, refusal), "the stairs lost their refusal");
    }
    while (nav.screen != EXPLORE) tap_button('b');
}

static void walk_way(const char *const *way, unsigned count, unsigned room) {
    for (unsigned i = 0; i < count; i++) { send_command(way[i]); finish_turn(); }
    require(here.room_object == room, "the walk to the stairs went astray");
}

void check_refused_stairs(void) {
    static const char *const shore[] = {"take lamp", "turn on lamp", "south", "south", "south", "south"};
    static const char *const kitchen[] = {"south", "east", "open window", "enter window"};
    static const char *const cellar[] = {"west", "take lamp", "turn on lamp", "move rug", "open trap door", "down"};
    fixture = "refused stairs";
    start_story(2, 15);
    expect_stairs(ZORK3_STAIRS, false, false, "up", "The stairs are endless.");
    walk_way(shore, sizeof shore / sizeof *shore, ZORK3_LAKE_SHORE);
    expect_stairs(ZORK3_STAIRS, false, true, NULL, NULL);
    walk_way((const char *const[]){"down"}, 1, ZORK3_AQUEDUCT_VIEW);
    expect_stairs(ZORK3_STAIRS, true, false, "down", "The drop would be fatal.");

    start_story(0, 7);
    walk_way(kitchen, sizeof kitchen / sizeof *kitchen, ZORK1_KITCHEN);
    expect_stairs(ZORK1_STAIRS, true, false, "down", "Only Santa Claus climbs down chimneys.");
    // The Cellar's trap door slams shut behind the player.
    walk_way(cellar, sizeof cellar / sizeof *cellar, ZORK1_CELLAR);
    expect_stairs(ZORK1_STAIRS, false, false, NULL, NULL);
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/cyclops-awake.sav");
    require(here.room_object == ZORK1_CYCLOPS_ROOM, "the checkpoint is not in the Cyclops Room");
    expect_stairs(ZORK1_STAIRS, false, false, "up", "doesn't look like he'll let you past");
}

static bool alerts_within(const char *command, unsigned turns) {
    for (unsigned i = 0; i < turns; i++) {
        award_command(command);
        // A death is read before the alert.
        if (nav.screen == DEAD_END || nav.screen == DEATH_REPLY) return true;
    }
    return false;
}

// Things still in the story but out of reach for good, each beside a case that
// can still be saved and so must stay quiet.
void check_out_of_reach(void) {
    static const char *const routes[] = {"tests/fixtures/zork1-button-route.tsv", "tests/fixtures/zork2-button-route.tsv",
                                         "tests/fixtures/zork3-button-route.tsv"};
    enum { ZORK1_SEED = 7, ZORK2_SEED = 4372, ZORK3_SEED = 9 };
    fixture = "out of reach";

    // Zork I: the leak fills the Maintenance Room, with or without its tools.
    for (unsigned saved = 0; saved < 2; saved++) {
        replay_route_commands(0, routes[0], ZORK1_SEED, "take wrench", 1);
        if (saved) award_command("take wrench"), award_command("take screwdriver");
        award_command("press blue button");
        award_command("south");
        require(alerts_within("wait", 20) == !saved && z_attr(ZORK1_MAINTENANCE_ROOM, ATTR_RUINED),
                "the flooded Maintenance Room alerted wrongly");
    }
    // The boat popped on the far bank. The sceptre, a solid rainbow or a pump
    // and gunk leave a way back.
    for (unsigned way = 0; way < 4; way++) {
        replay_route_commands(0, routes[0], ZORK1_SEED, "take shovel", 1);
        stage_global(ZORK1_RAINBOW_SOLID, way == 1);
        stage_object(ZORK1_SCEPTRE, way == 2 ? ZORK1_SANDY_BEACH : ZORK1_LIVING_ROOM);
        if (way == 3) {
            stage_object(ZORK1_AIR_PUMP, chapters[0].player);
            stage_object(ZORK1_VISCOUS_MATERIAL, chapters[0].player);
        }
        award_command("wait");
        require(nav.screen != DEAD_END, "the boat on the far bank alerted");
        stage_object(ZORK1_NASTY_KNIFE, chapters[0].player);
        award_command("enter magic boat");
        require(object_in_play(ZORK1_PUNCTURED_BOAT) && (nav.screen == DEAD_END) == !way,
                "the popped boat on the far bank alerted wrongly");
    }

    // Zork II: a crystal sphere paid to the bank gnome, and the red one left in
    // its cage without the robot to lift it.
    replay_route_commands(1, routes[1], ZORK2_SEED, "put clear sphere on diamond stand", 1);
    stage_object(ZORK2_GNOME_OF_ZURICH, here.room_object);
    award_command("give red sphere to gnome");
    require(nav.screen == DEAD_END, "a crystal sphere paid to the gnome showed no alert");
    replay_route_commands(1, routes[1], ZORK2_SEED, "take red sphere", 1);
    award_command("robot, go north");
    award_command("take red sphere");
    require(alerts_within("wait", 5), "the red sphere lost in its cage showed no alert");
    // The princess leaves the gazebo soon after she reaches it.
    replay_route_commands(1, routes[1], ZORK2_SEED, "kiss beautiful princess", 1);
    award_command("kiss beautiful princess");
    award_command("south");
    award_command("east");
    require(alerts_within("wait", 70) && !z_parent(ZORK2_PRINCESS), "missing the princess showed no alert");
    // The demon's wish has to get the wand.
    static const struct { const char *wish; bool lost; } wishes[] = {
        {"demon, move menhir", true}, {"demon, take wand", true}, {"demon, kill wizard", false}, {"demon, give me wand", false},
        {"demon, kill cerberus", false},
    };
    for (unsigned i = 0; i < sizeof wishes / sizeof *wishes; i++) {
        replay_route_commands(1, routes[1], ZORK2_SEED, "demon, give me wand", 1);
        award_command(wishes[i].wish);
        require((nav.screen == DEAD_END) == wishes[i].lost, "a wish to the demon alerted wrongly");
    }
    // The Dusty Room falls in soon after the safe blows open.
    replay_route_commands(1, routes[1], ZORK2_SEED, "take gaudy crown", 1);
    award_command("north");
    require(alerts_within("wait", 4) && z_attr(ZORK2_DUSTY_ROOM, ATTR_RUINED) && object_buried(ZORK2_GAUDY_CROWN),
            "the crown left in the falling room showed no alert");
    // A treasure put back on a ledge needs the balloon as much as before.
    replay_route_commands(1, routes[1], ZORK2_SEED, "drop gaudy crown", 1);
    stage_object(ZORK2_ZORKMID_COIN, ZORK2_NARROW_LEDGE);
    stage_object(ZORK2_BALLOON, 0);
    award_command("wait");
    require(nav.screen == DEAD_END, "a treasure left on a ledge without the balloon showed no alert");

    // The letter opener burns as balloon fuel, but matters only while the oak
    // door's key is still in the lock.
    for (unsigned unlocked = 0; unlocked < 2; unlocked++) {
        replay_route_commands(1, routes[1], ZORK2_SEED,
                              unlocked ? "unlock door with rusty iron key" : "put place mat under door", 1);
        stage_object(ZORK2_LETTER_OPENER, 0);
        award_command("wait");
        require((nav.screen == DEAD_END) == !unlocked, "the burned letter opener alerted wrongly");
    }
    // The stamp burns with its book, but the Wizard still has what he is given.
    replay_route_commands(1, routes[1], ZORK2_SEED, "open purple book", 1);
    award_command("light match");
    award_command("burn purple book with match");
    require(!z_parent(ZORK2_PURPLE_BOOK) && nav.screen == DEAD_END, "burning the stamp's book showed no alert");
    replay_route_commands(1, routes[1], ZORK2_SEED, "drop gaudy crown", 1);
    stage_object(ZORK2_GAUDY_CROWN, ZORK2_WIZARD);
    award_command("wait");
    require(nav.screen != DEAD_END, "a treasure the Wizard has was called lost");

    // Zork III: the man wants the chest, and the ocean keeps it.
    replay_route_commands(2, routes[2], ZORK3_SEED, "tie rope to chest", 1);
    stage_object(ZORK3_CHEST, chapters[2].player);
    stage_object(chapters[2].player, ZORK3_FLATHEAD_OCEAN_181);
    stage_global(Z_GLOBAL_LOCATION, ZORK3_FLATHEAD_OCEAN_181);
    stage_global(ZORK3_CLIFF_MAN_CAME, 0);
    stage_global(ZORK3_CLIFF_MAN_HERE, 0);
    award_command("throw chest in ocean");
    require(!z_parent(ZORK3_CHEST) && nav.screen == DEAD_END, "the chest lost at sea showed no alert");
    // The repellent's one spray has to last from the lake to the Key Room.
    replay_route_commands(2, routes[2], ZORK3_SEED, "spray repellent on me", 1);
    award_command("north");
    award_command("spray repellent on me");
    require(nav.screen != DEAD_END, "spraying the repellent alerted while it still worked");
    require(alerts_within("wait", 12), "wasting the repellent before the key showed no alert");
    // The man at the cliff comes once.
    replay_route_commands(2, routes[2], ZORK3_SEED, "tie rope to chest", 1);
    require(z_global(ZORK3_CLIFF_MAN_HERE), "the man was not at the cliff");
    require(alerts_within("down", 1), "leaving the man at the cliff showed no alert");
    // Coming back before he drops the rope again still earns the staff.
    replay_route_commands(2, routes[2], ZORK3_SEED, "tie rope to chest", 1);
    award_command("tie rope to chest");
    require(nav.screen != DEAD_END && !z_global(ZORK3_CLIFF_ROPE_LOWERED), "tying on the chest alerted");
    for (unsigned i = 0; i < 12 && !z_global(ZORK3_CLIFF_ROPE_LOWERED); i++)
        require(!alerts_within("wait", 1), "waiting for the rope alerted");
    award_command("take rope");
    require(nav.screen != DEAD_END && z_parent(ZORK3_WOODEN_STAFF) == chapters[2].player, "the rope didn't earn the staff");
    replay_route_commands(2, routes[2], ZORK3_SEED, "tie rope to chest", 1);
    award_command("tie rope to chest");
    award_command("down");
    require(nav.screen != DEAD_END, "stepping off the ledge alerted while the man had the chest");
    require(alerts_within("wait", 14), "missing the rope at the cliff showed no alert");
    puts("Out of reach: what is still in the story but can't be got back alerts, and what can stays quiet.");
}

// The Royal Puzzle's ladder leads up only once its block stands beside the opening.
void check_puzzle_ladder(void) {
    static const char *const moves[] = {
        "push east wall", "south", "southwest", "push south wall", "east", "east", "push south wall", "north",
        "north", "east", "push south wall", "take book", "push south wall", "east", "northeast",
        "push west wall", "push west wall", "push west wall", "push west wall", "northeast", "northeast",
        "north", "push east wall", "southwest", "south", "southeast", "northeast", "north", "push west wall",
        "northwest", "push south wall", "push south wall", "west", "northwest", "northwest", "push south wall",
        "southeast", "southeast", "southeast", "northeast", "push west wall", "push west wall", "southwest",
        "push north wall", "push north wall", "push north wall", "northwest",
    };
    fixture = "puzzle ladder";
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/puzzle-initial.sav");
    unsigned useless = 0;
    for (unsigned i = 0; i < sizeof moves / sizeof *moves; i++) {
        for (unsigned t = 0; t < here.nearby.count; t++) {
            if (here.nearby.id[t] != ZORK3_LADDER) continue;
            expect_stairs(ZORK3_LADDER, false, false, NULL, NULL);
            useless++;
        }
        send_command(moves[i]);
        finish_turn();
        require(here.room_object == ZORK3_ROYAL_PUZZLE_ROOM, "the walk left the puzzle early");
        require(nav.screen != DEAD_END, "the way out of the puzzle was called lost");
    }
    require(useless, "the walk never passed the ladder");
    expect_stairs(ZORK3_LADDER, true, false, NULL, NULL);
    pick_object(ZORK3_LADDER);
    choose_verb("up");
    finish_command("up");
    require(here.room_object == ZORK3_PUZZLE_ENTRANCE_ALT && text_has(response, "With the help of the ladder"),
            "the ladder did not lead out of the puzzle");
}

void check_characters_focus_first(void) {
    static const char *const way[] = {
        "north", "east", "open window", "enter house", "west", "take lamp", "move rug",
        "open trap door", "turn on lamp", "down", "north",
    };
    start_story(0, 7);
    for (unsigned i = 0; i < sizeof way / sizeof *way; i++) { send_command(way[i]); finish_turn(); }
    require(here.room_object == ZORK1_TROLL_ROOM, "the walk did not reach the Troll Room");
    if (focus < here.nearby.count) tap_button('b');
    tap_button('r');
    require(focus < here.nearby.count && here.nearby.id[focus] == ZORK1_TROLL, "R did not focus on the troll first");
}

void check_container_icons(void) {
    static const unsigned objects[] = {
        ZORK1_TROPHY_CASE, ZORK1_MAILBOX, ZORK1_BIRDS_NEST, ZORK1_EGG, ZORK1_BOTTLE, ZORK1_KITCHEN_TABLE, ZORK1_BROWN_SACK,
    };
    enum { ICONS = sizeof objects / sizeof *objects, SIDE = 9 };
    static Color drawn[ICONS][SIDE * SIDE];
    start_story(0, 7);
    for (unsigned i = 0; i < ICONS; i++) {
        fill(0, 0, SIDE, SIDE, 0);
        draw_story_icon(0, objects[i], 0, 0);
        for (unsigned p = 0; p < SIDE * SIDE; p++) drawn[i][p] = visual_qa_pixel(p % SIDE, p / SIDE);
        for (unsigned j = 0; j < i; j++)
            require(memcmp(drawn[i], drawn[j], sizeof drawn[i]), "two kinds of container share an icon");
    }
}

// Objects a player meets together, or whose names say how they differ, must be
// told apart by their icons, and none may fall back to the plain marker.
void check_varied_icons(void) {
    enum { SIDE = 9 };
    static const struct { unsigned game; const char *names[12]; } sets[] = {
        {0, {"Lunch", "Clove of garlic", "Rope", "Nasty knife", "Sword", "Painting", "Screwdriver", "Wrench",
             "Hand-held air pump", "Shovel", "Brass bell", "Black book"}},
        {0, {"Yellow button", "Brown button", "Red button", "Blue button", "Bolt", "Green bubble", "Switch"}},
        {0, {"Tree", "White house", "Mirror", "Stairs", "River", "Rainbow", "Dam", "Carpet"}},
        {1, {"Red crystal sphere", "Clear crystal sphere", "Blue crystal sphere", "Black crystal sphere"}},
        {1, {"Ruby stand", "Sapphire stand", "Diamond stand", "Black obsidian stand"}},
        {1, {"Round button", "Square button", "Triangular button"}},
        {1, {"Green book", "Blue book", "Purple book", "White book"}},
        {1, {"Fancy violin", "Pearl necklace", "Gaudy crown", "Ruby", "Brick", "Perfect rose", "Priceless zorkmid"}},
        {2, {"Red panel", "Yellow panel", "White panel", "Black panel", "Mahogany panel"}},
        {2, {"Grey machine", "Gold machine", "Black machine"}},
        {2, {"Golden amulet", "Golden ring", "Wooden staff", "Piece of waybread", "Cloak", "Hood", "Vial"}},
    };
    static Color drawn[12][SIDE * SIDE], marker[SIDE * SIDE];
    for (unsigned set = 0; set < sizeof sets / sizeof *sets; set++) {
        unsigned game = sets[set].game;
        start_story(game, 7);
        for (unsigned i = 0; i < 12 && sets[set].names[i]; i++) {
            char name[Z_NAME_MAX];
            unsigned object = 0;
            for (unsigned id = 1; id <= z_object_count() && !object; id++) {
                story_name(game, id, name);
                if (!strcmp(name, sets[set].names[i])) object = id;
            }
            require(object, "an object in the icon check is not in the story");
            fill(0, 0, SIDE, SIDE, 0);
            draw_story_icon(game, object, 0, 0);
            for (unsigned p = 0; p < SIDE * SIDE; p++) drawn[i][p] = visual_qa_pixel(p % SIDE, p / SIDE);
            for (unsigned j = 0; j < i; j++)
                require(memcmp(drawn[i], drawn[j], sizeof drawn[i]), "two different objects share an icon");
            fill(0, 0, SIDE, SIDE, 0);
            draw_story_icon(game, TARGET_SELF, 0, 0);
            for (unsigned p = 0; p < SIDE * SIDE; p++) marker[p] = visual_qa_pixel(p % SIDE, p / SIDE);
            require(memcmp(drawn[i], marker, sizeof marker), "an object has only the plain marker for an icon");
        }
    }
}

// Zork III's own list of refusals is broken: it printed stray text and wrote
// over object data. A new game and an old save must both use the sound list.
void check_zork3_refusals(void) {
    static const char *const refusals[] = {
        "A valiant attempt.", "You can't be serious.", "An interesting idea...", "What a concept!",
    };
    enum { REFUSALS_GLOBAL = 153, BROKEN_LIST = 0x2976 };
    static uint8_t before[Z_DYNAMIC_MAX], stack[2 * Z_STACK_WORDS];
    start_story(2, 15);
    // The first refusal sets a flag of the story's own on the player.
    send_command("take stairs"); finish_turn();
    for (unsigned round = 0; round < 2; round++) {
        for (unsigned i = 0; i < 12; i++) {
            send_command("wait"); finish_turn();
            memcpy(before, z_dynamic(), z_dynamic_size());
            send_command("take stairs"); finish_turn();
            bool known = false;
            for (unsigned r = 0; r < 4; r++) known |= text_has(response, refusals[r]);
            require(known, "a refused take in Zork III printed stray text");
            const uint8_t *header = z_dynamic();
            unsigned objects = header[10] << 8 | header[11], globals = header[12] << 8 | header[13];
            require(!memcmp(before + objects, z_dynamic() + objects, globals - objects),
                    "a refused take in Zork III wrote over object data");
        }
        // Load a state as a save from before the repair would hold it.
        ZResume resume = z_resume();
        memcpy(before, z_dynamic(), z_dynamic_size());
        memcpy(stack, z_stack_bytes(), resume.sp * 2u);
        unsigned entry = (before[12] << 8 | before[13]) + 2 * REFUSALS_GLOBAL;
        before[entry] = BROKEN_LIST >> 8;
        before[entry + 1] = BROKEN_LIST & 0xff;
        z_load(&resume, before, stack);
    }
}
