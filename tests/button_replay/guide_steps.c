// Next steps for the less obvious goals across the trilogy. Each row keeps its
// original wording, or names a new goal without solving it, and the guide
// question it opens gives the specific answer as its last clue.

#include "button_replay.h"
#include "story/zork1/ids.h"
#include "story/zork2/ids.h"
#include "story/zork3/ids.h"

enum { SEEN_LIMIT = 96 };

// What a step said, and the last clue of the guide question it opens.
static struct { const char *text, *last; } seen_steps[SEEN_LIMIT];
static unsigned seen_count;

static void note_offered(void) {
    check_next_step_candidates();
    NextStepList list;
    next_steps_collect(&list, here.chapter, here.room_object, world.visited);
    for (unsigned i = 0; i < list.count; i++) {
        unsigned j = 0;
        while (j < seen_count && strcmp(seen_steps[j].text, list.items[i].text)) j++;
        if (j == seen_count) {
            require(seen_count < SEEN_LIMIT, "too many Next steps to track");
            const HintEntry *hint = next_step_hint(here.chapter, &list.items[i]);
            seen_steps[seen_count].text = list.items[i].text;
            seen_steps[seen_count++].last = hint && hint->count > 1 ? hint->clues[hint->count - 1] : NULL;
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

// A step the route must show, and how its question's last clue begins (NULL to skip).
typedef struct { const char *text, *last; } RouteStep;

static void require_offered(const RouteStep *steps, unsigned count) {
    for (unsigned i = 0; i < count; i++) {
        unsigned j = 0;
        while (j < seen_count && strcmp(seen_steps[j].text, steps[i].text)) j++;
        if (j == seen_count) {
            fprintf(stderr, "%s: Next steps never offered \"%s\"\n", fixture, steps[i].text);
            exit(EXIT_FAILURE);
        }
        const char *last = seen_steps[j].last;
        if (steps[i].last && (!last || strncmp(last, steps[i].last, strlen(steps[i].last)))) {
            fprintf(stderr, "%s: \"%s\" opens a question whose last clue is \"%s\"\n", fixture, steps[i].text,
                    last ? last : "(none)");
            exit(EXIT_FAILURE);
        }
    }
}

#define STEPS(list) list, sizeof list / sizeof *list

static const RouteStep zork1_route_steps[] = {
    {"Find someone skilled enough to open the jeweled egg.", "Only the thief can open the egg"},
    {"Find a way to open the gates of the dam.", "Push the yellow button"},
    {"See what draining the reservoir uncovers.", NULL},
    {"Find a way past the spirits at the Entrance to Hades.", "Bring the bell, candles"},
    {"Find a way to cross Aragain Falls.", "Raise or wave the sceptre"},
    {"Find a way back up with your treasure.", "Climb the chimney in the Studio"},
    {"Find a way out of the Temple area with the coffin.", "Pray at the Altar"},
    {"Think about your flame before you go any lower.", NULL},
    {"Find your way through the coal mine.", "From the Gas Room, go east"},
    {"Find a way through the narrow passage in the Timber Room.", "First put a lit light"},
    {"Figure out the machine in the Machine Room.", "Put the coal in the machine"},
    {"Find a way to bring the diamond back up.", "First put a lit light"},
    {"Follow the ancient map.", "Once every treasure is in the trophy case"},
};

static const RouteStep zork2_route_steps[] = {
    {"Find the way through the Oddly-angled Rooms.", "The solution is to walk"},
    {"See where the new passage in the Oddly-angled Rooms leads.", NULL},
    {"Search the Crypt for a way onward.", "Bring the grue repellent"},
    {"Find a way into the bank's vault.", "Go north from the Chairman's Office"},
    {"Find a way out of the bank with the treasures.", "In the Depository, drop the treasures"},
    {"Find a way through the locked door in the Tiny Room.", "Slide the place mat under the door"},
    {"Find a way past the dragon in the Dragon Room.", "Attack the dragon, then go south"},
    {"Follow the princess before she gets away.", "Follow the princess to the Gazebo"},
    {"Find a way to open the box in the Dusty Room.", "Put the brick from the Marble Hall"},
    {"Leave the Dusty Room now, before the brick explodes.", "Put the brick from the Marble Hall"},
    {"Take the crown and leave quickly, before the room collapses.", "Put the brick from the Marble Hall"},
    {"Win the demon's help in the Pentagram Room.", "Give the demon your treasures"},
    {"Return to the Circular Room with the full teapot.", "Bring the teapot full of water"},
    {"Find a way up the volcano.", "Bring the newspaper and the matchbook"},
};

static const RouteStep zork3_route_steps[] = {
    {"Find out what the table at the Scenic Vista does.", "Its indicator changes"},
    {"Find a way past the darkness south of the lake.", "Touch the Scenic Vista's table"},
    {"Find the way on from the Key Room, and don't take too long.", "An earthquake comes"},
    {"Find a way to get the chest off the Cliff Ledge.", "Wait on the Cliff Ledge"},
    {"Uncover the secret of the Engravings Room.", "He appears only now and then"},
    {"Work the controls to move the mirror.", "Lift the short pole"},
    {"Work out the dial and button on the Parapet.", "Turn the dial to 4"},
    {"Find a way out of the Prison Cell.", "Only cell 4 leads on."},
    {"Recover the treasure stolen from the Jewel Room.", "Push the gold machine into the Jewel Room"},
    {"Bring the golden ring back to your own time.", "Push the gold machine into the Jewel Room"},
    {"Retrieve the golden ring from where you hid it.", "Push the gold machine into the Jewel Room"},
};

// Paths offers Pray at the Altar and it carries you to the forest. The map
// leaves the prayer out.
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
    GraphEdge prayer = {ZORK1_ALTAR, GRAPH_DIR_OTHER, ZORK1_FOREST_87};
    require(map_edge_direction(&prayer) == WORLD_MAP_NO_LINK, "the map drew the prayer");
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

// The wrong cell keeps the original goal, and its question's last clue says which cell leads on.
static void check_wrong_cell(void) {
    replay_route_commands(2, "tests/fixtures/zork3-button-route.tsv", 15, "turn dial to 4", 1);
    fixture = "Zork III wrong prison cell";
    static const char *const wrong_cell[] = {"turn dial to 2", "press large button", "south", "open cell door",
                                             "south"};
    for (unsigned i = 0; i < sizeof wrong_cell / sizeof *wrong_cell; i++) award_command(wrong_cell[i]);
    require(here.room_object == ZORK3_PRISON_CELL, "the wrong cell could not be entered");
    require(guide_offers("Find a way out of the Prison Cell."), "Next steps did not offer the cell's original goal");
}

void check_guide_next_steps(void) {
    play_route_noting(0, "tests/fixtures/zork1-button-route.tsv", 7);
    require_offered(STEPS(zork1_route_steps));
    play_route_noting(1, "tests/fixtures/zork2-button-route.tsv", 4372);
    require_offered(STEPS(zork2_route_steps));
    play_route_noting(2, "tests/fixtures/zork3-button-route.tsv", 15);
    require_offered(STEPS(zork3_route_steps));
    check_altar_prayer();
    check_manhole_after_quake();
    check_wrong_cell();
    puts("Next steps kept the original goals first and linked each to its specific answer, with Pray in Paths.");
}
