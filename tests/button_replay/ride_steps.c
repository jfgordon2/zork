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
    ride_step(NULL, "Give the gnome a treasure, and he will show you a way out.");
    award_command("take zorkmid");
    ride_step("give zorkmid to gnome", "Follow the gnome west through his door.");
    award_command("west");
    require(here.room_object == ZORK2_VOLCANO_BOTTOM, "the gnome's door did not lead to Volcano Bottom");
    require(!ride_offers("Follow the gnome west through his door.") &&
            !ride_offers("Get in the basket at Volcano Bottom."), "the lost balloon was still suggested");
}

// The whole balloon trip: both ledges, tied up at each, and back down to the floor.
static void check_balloon_next_steps(void) {
    replay_route_commands(1, "tests/fixtures/zork2-button-route.tsv", 4372, "enter basket", 1);
    fixture = "Zork II balloon next steps";
    require(here.room_object == ZORK2_VOLCANO_BOTTOM, "the route did not reach Volcano Bottom");
    ride_step(NULL, "Get in the basket at Volcano Bottom.");
    ride_step("enter basket", "Open the receptacle and put the newspaper in it.");
    ride_step("open receptacle", "Put the newspaper in the receptacle.");
    ride_step("put newspaper in receptacle", "Light a match and burn the newspaper in the receptacle.");
    award_command("light match");
    ride_step("burn newspaper with match", "Wait for the balloon to rise beside the Narrow Ledge.");
    ride_step("wait", "Wait for the balloon to rise beside the Narrow Ledge.");
    ride_step("wait", "Land west on the Narrow Ledge before the balloon rises past it.");
    ride_step("land", "Tie the braided wire to the hook before you get out.");
    ride_step("tie braided wire to hook", "Stand up to leave the basket, then explore south.");
    award_command("stand");
    ride_step("south", "Get back in the basket to fly to the Wide Ledge.");
    award_command("north");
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
    ride_step("south", "Get back in the basket to fly down to the volcano floor.");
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
    require(!ride_offers("Stand up to leave the basket.") && !ride_offers("Get in the basket at Volcano Bottom."),
            "the balloon stayed suggested after both ledges");
}

// Up the well in the bucket and back down.
static void check_bucket_next_steps(void) {
    replay_route_commands(1, "tests/fixtures/zork2-button-route.tsv", 4372, "enter bucket", 1);
    fixture = "Zork II bucket next steps";
    require(here.room_object == ZORK2_CIRCULAR_ROOM, "the route did not reach the Circular Room");
    ride_step(NULL, "Get in the bucket, then pour the teapot's water into it.");
    ride_step("enter bucket", "Pour the teapot's water into the bucket.");
    ride_step("pour water in bucket", "Stand up to leave the bucket, then explore east.");
    require(here.room_object == ZORK2_TOP_OF_WELL, "the bucket did not rise");
    award_command("stand");
    award_command("east");
    ride_step("west", "To go back down, get in the bucket and fill the teapot from it.");
    ride_step("enter bucket", "Fill the teapot from the bucket to sink back down.");
    award_command("fill teapot");
    require(here.room_object == ZORK2_CIRCULAR_ROOM, "the bucket did not sink");
    require(!ride_offers("Pour the teapot's water into the bucket.") &&
            !ride_offers("Get in the bucket, then pour the teapot's water into it."),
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
    ride_step(NULL, "Push the gold machine south, then east into the Jewel Room.");
    ride_step("push gold machine south", "Push the gold machine east into the Jewel Room.");
    ride_step("push gold machine east", "Sit in the gold machine, set the dial to 776 and push the button.");
    ride_step("enter gold machine", "Set the dial to 776 and push the button. What you carry stays here.");
    award_command("set dial to 776");
    ride_step("push button", "Take the golden ring from the pedestal.");
    require(here.room_object == ZORK3_JEWEL_PAST, "the time machine did not reach 776");
    ride_step("take golden ring", "Once the guards leave, take the ring to the gold machine in the Technology Museum.");
    require(!ride_offers("Bring the golden ring back to your own time."), "the misleading ring step came back");
    static const char *const to_machine[] = {"wait", "wait", "wait", "wait", "open stone door", "west"};
    ride_commands(to_machine, sizeof to_machine / sizeof *to_machine);
    ride_step(NULL, "Hide the golden ring under the seat of the gold machine.");
    award_command("open wooden door");
    ride_step("north", "Hide the golden ring under the seat of the gold machine.");
    ride_step("put golden ring under seat", "Sit in the gold machine, set the dial to 948 and push the button.");
    ride_step("enter gold machine", "Set the dial to 948 and push the button.");
    award_command("set dial to 948");
    ride_step("push button", "Get out of the gold machine and look under its seat.");
    ride_step(NULL, "Pick up what you left in the Jewel Room.");
    ride_step("get out of gold machine", "Look under the seat of the gold machine.");
    award_command("look under seat");
    require(z_parent(ZORK3_GOLDEN_RING) == chapters[2].player, "the ring was not under the seat");
    require(!ride_offers("Look under the seat of the gold machine."), "the seat stayed suggested");
    static const char *const to_jewel_room[] = {"open wooden door", "south", "open stone door", "east"};
    ride_commands(to_jewel_room, sizeof to_jewel_room / sizeof *to_jewel_room);
    ride_step(NULL, "Pick up what you left in the Jewel Room.");
    award_command("take all");
    require(!ride_offers("Pick up what you left in the Jewel Room."), "the left-behind things stayed suggested");
}

void check_ride_next_steps(void) {
    check_balloon_next_steps();
    check_balloon_stranded();
    check_bucket_next_steps();
    check_time_machine_next_steps();
    puts("Next steps guided the balloon, the well bucket and the time machine from start to finish.");
}
