// Next steps for the rides: Zork II's balloon and well bucket, and Zork III's time machine.

#include "button_replay.h"
#include "story/zork2/ids.h"
#include "story/zork3/ids.h"

// True when Next steps would offer this suggestion now; also checks every
// suggestion fits its row and links to a real guide question.
static bool ride_offers(const char *expected) {
    check_next_step_candidates();
    NextStepList list;
    next_steps_collect(&list, here.chapter, here.room_object, world.visited);
    for (unsigned i = 0; i < list.count; i++)
        if (!strcmp(list.items[i].text, expected)) return true;
    return false;
}

static void ride_step(const char *command, const char *expected) {
    if (command) award_command(command);
    if (!ride_offers(expected)) {
        fprintf(stderr, "after \"%s\" in room %u, Next steps did not offer \"%s\"\n",
                command ? command : "", here.room_object, expected);
        exit(EXIT_FAILURE);
    }
}

static void ride_commands(const char *const *commands, unsigned count) {
    for (unsigned i = 0; i < count; i++) award_command(commands[i]);
}

// Up the volcano in the balloon: board, burn the newspaper, overshoot the
// Narrow Ledge and sink back to it, then get out without tying up, so the
// balloon floats away and the gnome shows the way out.
static void check_balloon_stranded(void) {
    replay_route_commands(1, "tests/fixtures/zork2-button-route.tsv", 4372, "enter basket", 1);
    fixture = "Zork II balloon next steps (stranded)";
    static const char *const lift_off[] = {"enter basket", "open receptacle", "put newspaper in receptacle",
                                           "light match", "burn newspaper with match", "wait", "wait"};
    ride_commands(lift_off, sizeof lift_off / sizeof *lift_off);
    require(here.room_object == ZORK2_VOLCANO_NEAR_SMALL_LEDGE, "the balloon did not rise beside the Narrow Ledge");
    ride_step("wait", "Close the receptacle so the balloon sinks to the Narrow Ledge.");
    ride_step("close receptacle", "Wait for the balloon to sink beside the Narrow Ledge.");
    ride_step("wait", "Land west on the Narrow Ledge now.");
    ride_step("west", "Tie the braided wire to the hook before you get out.");
    require(here.room_object == ZORK2_NARROW_LEDGE, "West beside the ledge did not land the balloon");
    ride_step("stand", "Get back in the basket now, or the balloon floats away.");
    ride_step("wait", "Wait on the ledge. A gnome comes to help stranded travelers.");
    for (unsigned turn = 0; z_parent(ZORK2_VOLCANO_GNOME) != ZORK2_NARROW_LEDGE; turn++) {
        require(turn < 10, "the volcano gnome never came");
        award_command("wait");
    }
    ride_step(NULL, "The gnome wants a treasure, but you need them all.");
    award_command("take zorkmid");
    ride_step("give zorkmid to gnome", "Follow the gnome west through his door.");
    award_command("west");
    require(here.room_object == ZORK2_VOLCANO_BOTTOM, "the gnome's door did not lead to Volcano Bottom");
    require(!ride_offers("Follow the gnome west through his door.") &&
            !ride_offers("Find a way up the volcano."), "the lost balloon was still suggested");
}

// With nothing burning the balloon falls and breaks, so a fire that has gone out
// at a ledge has to be lit again, for the way up and the way down.
static void check_balloon_burnt_out(void) {
    for (unsigned relight = 0; relight < 2; relight++) {
        replay_route_commands(1, "tests/fixtures/zork2-button-route.tsv", 4372, "enter basket", 2);
        fixture = "Zork II balloon next steps (burnt out)";
        require(here.room_object == ZORK2_NARROW_LEDGE, "the route did not reach the Narrow Ledge");
        for (unsigned turn = 0; z_child(ZORK2_RECEPTACLE); turn++) {
            require(turn < 40, "the newspaper never burned out");
            award_command("wait");
        }
        ride_step(NULL, "Bring something to burn back to the basket.");
        stage_object(ZORK2_LETTER_OPENER, chapters[1].player);
        ride_step("enter basket", "Put something else to burn in the receptacle.");
        if (relight) {
            ride_step("put letter opener in receptacle", "Light a match and burn what you put in the receptacle.");
            award_command("light match");
            ride_step("burn letter opener with match", "Untie the wire to rise to the Wide Ledge.");
            award_command("close receptacle");
        }
        award_command("untie braided wire");
        if (!relight) ride_step(NULL, "Put something else to burn in the receptacle.");
        for (unsigned turn = 0; turn < 6 && here.room_object != ZORK2_VOLCANO_BOTTOM; turn++) award_command("wait");
        require(object_in_play(ZORK2_BALLOON) == (relight != 0), "the fire did not decide whether the balloon survived");
    }
}

// Stranded with every treasure from both ledges, jumping keeps the run alive,
// because the demon counts what the Wizard's case holds. The black sphere in
// hand loses it.
static void check_balloon_stranded_jump(void) {
    static const char jump[] = "Use Enter command to jump. You'll die, but your treasures still count.";
    for (unsigned sphere = 0; sphere < 2; sphere++) {
        replay_route_commands(1, "tests/fixtures/zork2-button-route.tsv", 4372, "enter basket", 3);
        fixture = "Zork II balloon next steps (stranded for good)";
        require(here.room_object == ZORK2_WIDE_LEDGE && z_parent(ZORK2_GAUDY_CROWN) == chapters[1].player,
                "the route did not bring the crown to the Wide Ledge");
        if (!sphere) stage_object(ZORK2_OBSIDIAN_SPHERE, ZORK2_WORKROOM);
        award_command("untie braided wire");
        for (unsigned turn = 0; turn < 3 && object_in_play(ZORK2_BALLOON); turn++) award_command("wait");
        require(!object_in_play(ZORK2_BALLOON) && here.room_object == ZORK2_WIDE_LEDGE, "the balloon did not leave");
        require((nav.screen == DEAD_END) == (sphere != 0), "only the black sphere should lose a stranded run");
        require(ride_offers(jump) == !sphere, "jumping was suggested wrongly");
        if (sphere) continue_past_dead_end();
        award_command("jump");
        if (sphere) read_death_reply();
        require(z_parent(ZORK2_GAUDY_CROWN) == ZORK2_TROPHY_CABINET &&
                z_parent(ZORK2_ZORKMID_COIN) == ZORK2_TROPHY_CABINET, "the case did not take the treasures");
        require((nav.screen == DEAD_END) == (sphere != 0), "only the black sphere should be lost to the case");
    }
}

// A second flight once the newspaper has burned up: anything that fits the
// receptacle will do, so the steps stop asking for the newspaper.
static void check_balloon_other_fuel(void) {
    replay_route_commands(1, "tests/fixtures/zork2-button-route.tsv", 4372, "untie braided wire", 1);
    fixture = "Zork II balloon next steps (other fuel)";
    ride_commands((const char *const[]){"close receptacle", "untie braided wire"}, 2);
    while (here.room_object != ZORK2_VOLCANO_BOTTOM) {
        require(z_parent(ZORK2_BALLOON), "the balloon left the volcano");
        award_command("wait");
    }
    stage_object(ZORK2_NEWSPAPER, 0);
    stage_object(ZORK2_LETTER_OPENER, chapters[1].player);
    ride_step(NULL, "Open the receptacle and put something else to burn in it.");
    ride_step("stand", "Bring something else to burn to the basket.");
    stage_object(ZORK2_MATCHBOOK, ZORK2_GAZEBO_16);
    ride_step(NULL, "Bring the matchbook and something else to burn to the basket.");
    stage_object(ZORK2_MATCHBOOK, chapters[1].player);
    award_command("enter basket");
    ride_step("open receptacle", "Put something else to burn in the receptacle.");
    ride_step("put letter opener in receptacle", "Light a match and burn what you put in the receptacle.");
    ride_step("close receptacle", "Open the receptacle, then burn what's in it with a match.");
    award_command("open receptacle");
    award_command("light match");
    ride_step("burn letter opener with match", "Wait for the balloon to rise beside the Wide Ledge.");
}

// The whole balloon trip: both ledges, tied up at each, and back down to the floor.
static void check_balloon_next_steps(void) {
    replay_route_commands(1, "tests/fixtures/zork2-button-route.tsv", 4372, "enter basket", 1);
    fixture = "Zork II balloon next steps";
    require(here.room_object == ZORK2_VOLCANO_BOTTOM, "the route did not reach Volcano Bottom");
    // Until the balloon lifts off, the row keeps the original goal.
    static const char up[] = "Find a way up the volcano.";
    ride_step(NULL, up);
    ride_step("enter basket", up);
    ride_step("open receptacle", up);
    ride_step("put newspaper in receptacle", up);
    ride_step("light match", up);
    ride_step("burn newspaper with match", "Wait for the balloon to rise beside the Narrow Ledge.");
    ride_step("wait", "Wait for the balloon to rise beside the Narrow Ledge.");
    ride_step("wait", "Land west on the Narrow Ledge before the balloon rises past it.");
    ride_step("land", "Tie the braided wire to the hook before you get out.");
    ride_step("tie braided wire to hook", "Stand up to leave the basket, then explore south.");
    award_command("stand");
    static const char search[] = "Look for treasure here and in the Library before you fly on.";
    ride_step("south", search);
    award_command("open purple book");
    ride_step("take Flathead stamp", search);
    award_command("north");
    ride_step("take zorkmid", "Get back in the basket to fly to the Wide Ledge.");
    ride_step("enter basket", "Untie the wire to rise to the Wide Ledge.");
    ride_step("untie braided wire", "Wait for the balloon to rise beside the Wide Ledge.");
    while (here.room_object != ZORK2_VOLCANO_NEAR_WIDE_LEDGE) {
        require(z_parent(ZORK2_BALLOON), "the balloon left the volcano");
        award_command("wait");
    }
    ride_step(NULL, "Land west on the Wide Ledge now, before the balloon leaves the volcano.");
    ride_step("land", "Tie the braided wire to the hook before you get out.");
    award_command("tie braided wire to hook");
    award_command("stand");
    // The crown's box needs the brick, so without it the next stop is the floor.
    static const char down[] = "Get back in the basket to fly down to the volcano floor.";
    ride_step("south", "Find a way to open the box in the Dusty Room.");
    require(!ride_offers(down), "leaving was suggested with the brick in hand");
    stage_object(ZORK2_BRICK, ZORK2_GAZEBO_16);
    ride_step(NULL, down);
    award_command("north");
    ride_step("enter basket", "Close the receptacle and untie the wire to sink to the floor.");
    ride_step("untie braided wire", "Close the receptacle now, or the balloon leaves the volcano.");
    ride_step("close receptacle", "Wait for the balloon to sink to the volcano floor.");
    while (here.room_object != ZORK2_VOLCANO_BOTTOM) {
        require(z_parent(ZORK2_BALLOON), "the balloon left the volcano");
        award_command("wait");
    }
    ride_step(NULL, "Stand up to leave the basket.");
    award_command("stand");
    require(!ride_offers("Stand up to leave the basket.") && !ride_offers("Find a way up the volcano."),
            "the balloon stayed suggested after both ledges");
}

// Up the well in the bucket and back down.
static void check_bucket_next_steps(void) {
    replay_route_commands(1, "tests/fixtures/zork2-button-route.tsv", 4372, "enter bucket", 1);
    fixture = "Zork II bucket next steps";
    require(here.room_object == ZORK2_CIRCULAR_ROOM, "the route did not reach the Circular Room");
    ride_step(NULL, "Return to the Circular Room with the full teapot.");
    ride_step("enter bucket", "Return to the Circular Room with the full teapot.");
    ride_step("pour water in bucket", "Stand up to leave the bucket, then explore east.");
    require(here.room_object == ZORK2_TOP_OF_WELL, "the bucket did not rise");
    award_command("stand");
    award_command("east");
    ride_step("west", "To go back down, get in the bucket and fill the teapot from it.");
    ride_step("enter bucket", "Fill the teapot from the bucket to sink back down.");
    award_command("fill teapot");
    require(here.room_object == ZORK2_CIRCULAR_ROOM, "the bucket did not sink");
    require(!ride_offers("Find a way up the well in the Circular Room.") &&
            !ride_offers("Return to the Circular Room with the full teapot."),
            "the climb stayed suggested after the Top of Well");
    award_command("stand");
    award_command("west");
    require(!ride_offers("Return to the Circular Room with the full teapot."),
            "the climb was suggested again after the Top of Well");
}

// The golden ring: the time machine to 776, the ring hidden under its seat, and back.
static void check_time_machine_next_steps(void) {
    replay_route_commands(2, "tests/fixtures/zork3-button-route.tsv", 15, "push gold machine South", 1);
    fixture = "Zork III time machine next steps";
    require(here.room_object == ZORK3_TECHNOLOGY_PRESENT, "the route did not reach the Technology Museum");
    static const char *const look_at_cage[] = {"south", "open stone door", "east", "west", "north"};
    ride_commands(look_at_cage, sizeof look_at_cage / sizeof *look_at_cage);
    // The ring's rows keep their original wording; the guide's second clue has the details.
    static const char recover[] = "Recover the treasure stolen from the Jewel Room.";
    static const char bring_back[] = "Bring the golden ring back to your own time.";
    ride_step(NULL, recover);
    ride_step("push gold machine south", recover);
    ride_step("push gold machine east", recover);
    ride_step("enter gold machine", recover);
    award_command("set dial to 776");
    ride_step("push button", recover);
    require(here.room_object == ZORK3_JEWEL_PAST, "the time machine did not reach 776");
    ride_step("take golden ring", bring_back);
    static const char *const to_machine[] = {"wait", "wait", "wait", "wait", "open stone door", "west"};
    ride_commands(to_machine, sizeof to_machine / sizeof *to_machine);
    ride_step(NULL, bring_back);
    award_command("open wooden door");
    ride_step("north", bring_back);
    ride_step("put golden ring under seat", "Sit in the gold machine, set the dial to 948 and push the button.");
    ride_step("enter gold machine", "Set the dial to 948 and push the button.");
    award_command("set dial to 948");
    ride_step("push button", "Retrieve the golden ring from where you hid it.");
    ride_step(NULL, "Pick up what you left in the Jewel Room.");
    ride_step("get out of gold machine", "Retrieve the golden ring from where you hid it.");
    award_command("look under seat");
    require(z_parent(ZORK3_GOLDEN_RING) == chapters[2].player, "the ring was not under the seat");
    require(!ride_offers("Retrieve the golden ring from where you hid it."), "the seat stayed suggested");
    static const char *const to_jewel_room[] = {"open wooden door", "south", "open stone door", "east"};
    ride_commands(to_jewel_room, sizeof to_jewel_room / sizeof *to_jewel_room);
    ride_step(NULL, "Pick up what you left in the Jewel Room.");
    award_command("take all");
    require(!ride_offers("Pick up what you left in the Jewel Room."), "the left-behind things stayed suggested");
}

void check_ride_next_steps(void) {
    check_balloon_next_steps();
    check_balloon_stranded();
    check_balloon_other_fuel();
    check_balloon_burnt_out();
    check_balloon_stranded_jump();
    check_bucket_next_steps();
    check_time_machine_next_steps();
    puts("Next steps guided the balloon, the well bucket and the time machine from start to finish.");
}
