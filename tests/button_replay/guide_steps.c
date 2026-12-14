// Next steps for the less obvious goals across the trilogy: Zork I's coffin,
// chimney, Hades and coal mine; Zork II's maze, Crypt, bank, Tiny Room, dragon
// and Dusty Room; Zork III's Key Room, mirror box, prison cell and cliff.

#include "button_replay.h"
#include "story/zork1/ids.h"
#include "story/zork2/ids.h"
#include "story/zork3/ids.h"

enum { SEEN_LIMIT = 96 };

static const char *seen_texts[SEEN_LIMIT];
static unsigned seen_count;

static void note_offered(void) {
    check_next_step_candidates();
    NextStepList list;
    next_steps_collect(&list, here.chapter, here.room_object, world.visited);
    for (unsigned i = 0; i < list.count; i++) {
        unsigned j = 0;
        while (j < seen_count && strcmp(seen_texts[j], list.items[i].text)) j++;
        if (j == seen_count) {
            require(seen_count < SEEN_LIMIT, "too many Next steps to track");
            seen_texts[seen_count++] = list.items[i].text;
        }
    }
}

static bool guide_offers(const char *expected) {
    check_next_step_candidates();
    NextStepList list;
    next_steps_collect(&list, here.chapter, here.room_object, world.visited);
    for (unsigned i = 0; i < list.count; i++)
        if (!strcmp(list.items[i].text, expected)) return true;
    return false;
}

// Plays the whole route, noting every suggestion Next steps offered on the way.
static void play_route_noting(unsigned game, const char *route, unsigned seed) {
    seen_count = 0;
    fixture = route;
    fixture_line = 0;
    memset(award_ledger, 0, sizeof award_ledger);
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
        note_offered();
        award_command(command);
    }
    fclose(file);
}

static void require_offered(const char *const *texts, unsigned count) {
    for (unsigned i = 0; i < count; i++) {
        unsigned j = 0;
        while (j < seen_count && strcmp(seen_texts[j], texts[i])) j++;
        if (j == seen_count) {
            fprintf(stderr, "%s: Next steps never offered \"%s\"\n", fixture, texts[i]);
            exit(EXIT_FAILURE);
        }
    }
}

// What the route itself shows, stage by stage, for each of the new goals.
static const char *const zork1_route_steps[] = {
    "Go southwest from West of House to the Stone Barrow.",
    "Turn the bolt on the Dam with the wrench.",
    "Wait at Reservoir South while the reservoir drains.",
    "Walk north into the drained reservoir for the trunk.",
    "Ring the bell at the gate, then light the candles and read the black book.",
    "Quickly light the candles with a match.",
    "Read the black book now, while the spirits cower.",
    "Pray at the Altar to carry the coffin out to the forest.",
    "Leave the torch up here. Its flame would ignite the Gas Room below.",
    "From the Gas Room, go east, northeast, southeast, southwest, then down.",
    "Put the coal in the machine.",
    "Turn the machine's switch with the screwdriver.",
    "Take the diamond from the machine.",
    "Raise the basket in the Shaft Room to collect the diamond.",
    "Wave the sceptre at the End of Rainbow.",
    "Give the egg to the thief, or leave it underground. He will open it.",
};

static const char *const zork2_route_steps[] = {
    "Go southeast, northeast, northwest, then southwest.",
    "Go southwest to finish the circuit.",
    "Go down the passage that opened in the first Oddly-angled Room.",
    "Spray yourself with the grue repellent, then turn off the lamp.",
    "Open the secret door outlined on the dark south wall.",
    "Walk through the north wall into the vault.",
    "Take the stack of zorkmid bills.",
    "Walk through the north wall to leave the vault.",
    "Drop the treasures, then go east and come back in for them.",
    "Take the treasures back, then walk through the north wall.",
    "Slide the place mat under the door.",
    "Open the metal lid and push the key out with the letter opener.",
    "Take the place mat to pull the key under the door.",
    "Unlock the door with the rusty iron key.",
    "Attack the dragon, then go south. It will follow you.",
    "Attack the dragon again, then go west to the Ice Room.",
    "Put the brick in the hole in the box.",
    "Light a match and burn the black string.",
    "Go north now, before the brick explodes.",
    "Take the crown, then go north before the walls collapse.",
    "Give the demon your treasures, then order him to give you the wand.",
};

static const char *const zork3_route_steps[] = {
    "Touch the viewing table now, while its indicator reads II.",
    "Take the grue repellent before the view sends you back.",
    "Touch the viewing table now, while it reads III, to leave the torch there.",
    "Drop the torch here, to light your way back later.",
    "Spray yourself with the grue repellent, then go south, south and east.",
    "Take the strange key, then open the manhole cover.",
    "Open the manhole cover and go down, before the earthquake.",
    "Follow the aqueduct north, then slide down into the Damp Passage.",
    "Wait on the Cliff Ledge until a man lowers a rope.",
    "Tie the rope to the chest.",
    "Grab the rope.",
    "Give the old man the waybread.",
    "Open the secret door in the north wall.",
    "Lift the short pole, then push the red wall until the arrow points north.",
    "Lower the short pole to steady the box, then push the mahogany wall.",
    "Lower the short pole, then push the pine wall.",
    "Go out through the open pine wall.",
    "Turn the Parapet's dial to 4, then push the large button.",
    "Open the cell door and go south into it.",
    "Order the Dungeon Master to go north, set the dial to 1 and push the button.",
};

// Paths offers Pray at the Altar, it carries you to the forest, and the map
// draws the prayer as a ride.
static void check_altar_prayer(void) {
    replay_route_commands(0, "tests/fixtures/zork1-button-route.tsv", 7, "pray", 1);
    fixture = "Zork I altar prayer";
    require(here.room_object == ZORK1_ALTAR, "the route did not reach the Altar");
    const char *name = NULL, *command = NULL;
    require(command_exit(here.chapter, ZORK1_ALTAR, &name, &command) == ZORK1_FOREST_87 &&
            !strcmp(name, "Pray") && !strcmp(command, "pray"), "the Altar did not offer Pray to the forest");
    tap_button('u');
    expect_screen(PATHS);
    unsigned row = 0;
    while (row < path_count && path_options[row] != PATH_COMMAND) row++;
    require(row < path_count, "Paths did not list Pray at the Altar");
    select_row(row);
    tap_button('a');
    require(status.busy && !strcmp(pending_command, "pray"), "Pray in Paths did not send PRAY");
    finish_turn();
    require(here.room_object == ZORK1_FOREST_87, "praying at the Altar did not reach the forest");
    unsigned selected = world_selected;
    world_selected = ZORK1_ALTAR;
    const char *hint = map_transfer_hint();
    require(hint && !strcmp(hint, "Past prayer"), "the map did not label the prayer");
    world_selected = selected;
}

// Once the earthquake breaks the aqueduct, Paths warns against the manhole.
static void check_manhole_after_quake(void) {
    replay_route_commands(2, "tests/fixtures/zork3-button-route.tsv", 15, "open manhole cover", 1);
    fixture = "Zork III manhole before the earthquake";
    require(here.room_object == ZORK3_KEY_ROOM, "the route did not reach the Key Room");
    require(!path_restriction(here.chapter, ZORK3_KEY_ROOM, GRAPH_DIR_DOWN, 0), "the manhole was marked early");
    for (unsigned turn = 0; !z_global(ZORK3_EARTHQUAKE_DONE); turn++) {
        require(turn < 400, "the earthquake never came");
        award_command("wait");
    }
    const char *mark = path_restriction(here.chapter, ZORK3_KEY_ROOM, GRAPH_DIR_DOWN, 0);
    require(mark && !strcmp(mark, "No way back"), "Paths did not warn that the manhole leads nowhere now");
    require(!known_travel_destination(here.chapter, ZORK3_KEY_ROOM, GRAPH_DIR_DOWN),
            "guidance still sent the player down the manhole after the earthquake");
}

// Bringing up the wrong cell says so, and points back to the Parapet.
static void check_wrong_cell(void) {
    replay_route_commands(2, "tests/fixtures/zork3-button-route.tsv", 15, "turn dial to 4", 1);
    fixture = "Zork III wrong prison cell";
    static const char *const wrong_cell[] = {"turn dial to 2", "press large button", "south", "open cell door",
                                             "south"};
    for (unsigned i = 0; i < sizeof wrong_cell / sizeof *wrong_cell; i++) award_command(wrong_cell[i]);
    require(here.room_object == ZORK3_PRISON_CELL, "the wrong cell could not be entered");
    require(guide_offers("This is the wrong cell. Bring up cell 4 from the Parapet."),
            "Next steps did not say the cell was the wrong one");
}

void check_guide_next_steps(void) {
    play_route_noting(0, "tests/fixtures/zork1-button-route.tsv", 7);
    require_offered(zork1_route_steps, sizeof zork1_route_steps / sizeof *zork1_route_steps);
    play_route_noting(1, "tests/fixtures/zork2-button-route.tsv", 4372);
    require_offered(zork2_route_steps, sizeof zork2_route_steps / sizeof *zork2_route_steps);
    play_route_noting(2, "tests/fixtures/zork3-button-route.tsv", 15);
    require_offered(zork3_route_steps, sizeof zork3_route_steps / sizeof *zork3_route_steps);
    check_altar_prayer();
    check_manhole_after_quake();
    check_wrong_cell();
    puts("Next steps staged the Hades, mine, maze, bank, Crypt, Key Room, mirror and prison goals, with Pray in Paths.");
}
