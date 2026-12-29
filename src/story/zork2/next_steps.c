#include "rules.h"
#include "ids.h"
#include "../next_steps.h"

// Zork II's Next steps: each suggestion appears once its puzzle has been
// found and goes away when the story state shows it solved.

// The goals on Zork II's Objectives tracker, in story order.
enum {
    Z2_ANGLED, Z2_PASSAGE, Z2_RIDDLE, Z2_WELL, Z2_CAKES, Z2_POOL, Z2_RED_SPHERE, Z2_CAROUSEL, Z2_STEEL_BOX,
    Z2_TINY_DOOR, Z2_DRAGON, Z2_RUBY, Z2_PRINCESS, Z2_FOLLOW, Z2_LAIR, Z2_LIZARD, Z2_GUARDED_DOOR, Z2_SERPENT,
    Z2_VAULT, Z2_BANK_EXIT, Z2_DUSTY_BOX, Z2_STANDS, Z2_BLACK_SPHERE, Z2_DEMON, Z2_WAND, Z2_MENHIR,
    Z2_CERBERUS, Z2_VOLCANO, Z2_LEDGE, Z2_CRYPT, Z2_OBJECTIVES
};
_Static_assert((int)Z2_OBJECTIVES <= (int)OBJECTIVE_MAX, "Zork II has too many objectives");

static const Objective zork2_objective_list[Z2_OBJECTIVES] = {
    [Z2_ANGLED] = {ZORK2_ANGLED_ENTRY, false, "Get through the Oddly-angled Rooms",
                   "Find the way through the Oddly-angled Rooms.", "What in the world do I do in the Oddly Angled Room?"},
    [Z2_PASSAGE] = {ZORK2_ANGLED_ENTRY, false, "See where the new passage leads",
                    "See where the new passage in the Oddly-angled Rooms leads.", NULL},
    [Z2_RIDDLE] = {ZORK2_RIDDLE_ROOM, false, "Riddle me this", "Try an answer to the riddle in the Riddle Room.",
                   "What is the solution to the riddle?"},
    [Z2_WELL] = {ZORK2_CIRCULAR_ROOM, false, "All's well that ends well", "Find a way up the well in the Circular Room.",
                 "Can I get up the well, and if so, how?"},
    [Z2_CAKES] = {ZORK2_TEA_ROOM, false, "Piece of cake", "Examine the cakes in the Tea Room before you eat one.",
                  "What do the cakes do?"},
    [Z2_POOL] = {ZORK2_POOL_ROOM, false, "Deal with the pool", "Find a way to deal with the pool in the Pool Room.",
                 "How can I get the object under the water?"},
    [Z2_RED_SPHERE] = {ZORK2_DINGY_CLOSET, false, "Take the red sphere",
                       "Find a safe way to take the red sphere in the Dingy Closet.", "How can I take the red sphere?"},
    [Z2_CAROUSEL] = {ZORK2_CAROUSEL, false, "Stop the world, I want to get off", "Find a way to stop the Carousel Room from spinning.",
                     "I'm getting tired of the carousel; can it be stopped?"},
    [Z2_STEEL_BOX] = {ZORK2_CAROUSEL, false, "Open the steel box", "Open the steel box in the Carousel Room.",
                      "What is in the steel box in the Carousel Room?"},
    [Z2_TINY_DOOR] = {ZORK2_TINY_ROOM, false, "Get through the Tiny Room's door",
                      "Find a way through the locked door in the Tiny Room.", "How do I open the door in the Tiny Room?"},
    [Z2_DRAGON] = {ZORK2_DRAGON_ROOM, false, "Here be dragons", "Find a way past the dragon in the Dragon Room.",
                   "How do I kill the dragon?"},
    [Z2_RUBY] = {ZORK2_ICE_ROOM, false, "Explore past the melted glacier",
                 "See where the Ice Room leads now that the glacier has melted.",
                 "Is there a way to get past the ice in the Ice Room?"},
    [Z2_PRINCESS] = {ZORK2_DRAGONS_LAIR, false, "Help the princess", "Help the princess in the Dragon's Lair.",
                     "How do I wake the princess?"},
    [Z2_FOLLOW] = {0, false, "Follow the leader", "Follow the princess.",
                   "How do I catch the unicorn and get the golden key?"},
    [Z2_LAIR] = {ZORK2_DRAGONS_LAIR, false, "Finders keepers",
                 "Look around the Dragon's Lair for another treasure.", "Is there anything else in the Dragon's Lair?"},
    [Z2_LIZARD] = {ZORK2_GUARDED_ROOM, false, "Get past the lizard", "Get past the lizard in the Guarded Room.",
                   "What do I do about the lizard doorkeeper?"},
    [Z2_GUARDED_DOOR] = {ZORK2_GUARDED_ROOM, false, "Open the Guarded Room door",
                         "Find a way to open the door in the Guarded Room.", "How do I open the door in the Guarded Room?"},
    [Z2_SERPENT] = {ZORK2_AQUARIUM_ROOM, false, "Deal with the serpent",
                    "Find a way to deal with the serpent in the Aquarium Room.", "How do I kill the serpent?"},
    [Z2_VAULT] = {0, false, "Break the bank", "Find a way into the bank's vault.",
                  "How do I get into the vault?"},
    [Z2_BANK_EXIT] = {0, false, "Make a withdrawal", "Find a way out of the bank with the treasures.",
                      "How do I turn off the alarm system?"},
    [Z2_DUSTY_BOX] = {ZORK2_DUSTY_ROOM, false, "Open the box in the Dusty Room",
                      "Find a way to open the box in the Dusty Room.", "How can I open or remove the rusty old box?"},
    [Z2_STANDS] = {ZORK2_WORKROOM, false, "Use the Workroom's stands",
                   "Find what the stands in the Wizard's Workroom are for.", "What are the stands for?"},
    [Z2_BLACK_SPHERE] = {0, true, "Find a use for the black sphere", "Try the black sphere in the Pentagram Room.",
                         "What do I do with the black sphere?"},
    [Z2_DEMON] = {ZORK2_PENTAGRAM_ROOM, false, "Make a deal with the devil", "Win the demon's help in the Pentagram Room.",
                  "How do I satisfy the demon?"},
    [Z2_WAND] = {0, true, "Find a use for the wand", "Find a use for the Wizard's wand.",
                 "What is the Wizard's wand for?"},
    [Z2_MENHIR] = {ZORK2_MENHIR_ROOM, false, "Between a rock and a hard place", "Find a way to move the menhir in the Menhir Room.",
                   "How do I move the menhir?"},
    [Z2_CERBERUS] = {ZORK2_CERBERUS_ROOM, false, "Who's a good boy? All three of them", "Calm the three-headed dog in the Cerberus Room.",
                     "How do I get past Cerberus?"},
    [Z2_VOLCANO] = {ZORK2_VOLCANO_BOTTOM, false, "Up, up and away", "Find a way up the volcano.",
                    "What are the basket and canvas for?"},
    [Z2_LEDGE] = {0, false, "Talk me off the ledge", "Wait on the ledge. A gnome comes to help stranded travelers.",
                  "What do I do about the gnome?"},
    [Z2_CRYPT] = {ZORK2_CRYPT, false, "Search the Crypt", "Search the Crypt for a way onward.",
                  "I have all the points but somehow don't feel finished.  What do I do?"},
};

// Clues the story shows, kept on their objectives' Notes pages in its own words.
static const ObjectiveNote zork2_notes[] = {
    {Z2_RIDDLE, true, "Riddle Room, above the stone door", "What is tall as a house",
     "\"No man shall pass this door without solving this riddle:\n"
     "\n"
     "  What is tall as a house,\n"
     "    round as a cup,\n"
     "      and all the king's horses\n"
     "        can't draw it up?\"", NULL},
    {Z2_CAKES, true, "Tea Room, the green cake", "The icing spells out \"Eat Me.\"",
     "The icing spells out \"Eat Me.\"", NULL},
    {Z2_CAKES, true, "Tea Room, the other cakes", "The first letter is a capital E. The rest is too small to read.",
     "The first letter is a capital E. The rest is too small to read.", NULL},
    // Seen through the poison flask from the Pool Room, each cake's word says what it does.
    {Z2_CAKES, true, "The orange cake, through the flask", "say \"Explode\"",
     "The letters, now visible, say \"Explode\".", NULL},
    {Z2_CAKES, true, "The red cake, through the flask", "say \"Evaporate\"",
     "The letters, now visible, say \"Evaporate\".", NULL},
    {Z2_CAKES, true, "The blue cake, through the flask", "say \"Enlarge\"",
     "The letters, now visible, say \"Enlarge\".", NULL},
    // The robot fetches the red sphere from its cage; reading this in the Low Room
    // waits until the cage has been seen.
    {Z2_RED_SPHERE, false, "The green piece of paper", "FROBOZZ MAGIC ROBOT COMPANY",
     "   To activate me, say the following:\n"
     "        >ROBOT, <things to do>", NULL},
    {Z2_VAULT, true, "Safety Depository, the worn paper", "The paper is barely readable.",
     "The paper is barely readable. You can only make out \"... valuables are completely safe ... advanced magic "
     "technology ... impossible to take valuables from the depository ... either teller's ... Many customers "
     "faint ... teller pops in ... seems to walk through ... walls ...\"", NULL},
    {Z2_VOLCANO, true, "The blue label", "FROBOZZ MAGIC BALLOON COMPANY",
     "Hello, Aviator!\n"
     "To land your balloon, say LAND\n"
     "Otherwise, you're on your own!", NULL},
    {Z2_MENHIR, true, "Menhir Room", "On this side of the menhir is carved an ornate letter \"F\".",
     "On this side of the menhir is carved an ornate letter \"F\".", NULL},
    // The white book tells how the wand moves the menhir; read early, these two wait
    // until their objectives are plain.
    {Z2_MENHIR, false, "Library, the white book", "chanting the appropriate magic words",
     "It is written in an unfamiliar tongue and details the use of various magical objects, chiefly the so-called "
     "\"magic wand\". Apparently these devices work by pointing them at the object to be ensorcelled, and then "
     "chanting the appropriate magic words. (It's truly amazing how credulous these ancients were, isn't it?)", NULL},
    {Z2_CRYPT, false, "The grue repellent label", "Use only in place of death!",
     "Instructions for use: Apply liberally to creature to be protected. Duration of effect is unpredictable. Use "
     "only in place of death!",
     "A crypt is a tomb, and the Crypt is the one place of death you've found. The label is pointing there."},
};
enum { Z2_NOTES = sizeof zork2_notes / sizeof *zork2_notes };
_Static_assert((unsigned)Z2_NOTES <= (unsigned)OBJECTIVE_NOTE_MAX, "Zork II has too many notes");

// The Safety Depository's curtain of light sends the player on by where they
// came into the depository from. The log keeps each trip made, so the pattern
// shows from the player's own tries and never from a trip not yet made.
static const LoggedTrip zork2_curtain_trips[] = {
    {ZORK2_EAST_TELLER, ZORK2_EAST_VIEWING_ROOM, "From East Teller's Room: East Viewing Room"},
    {ZORK2_WEST_TELLER, ZORK2_WEST_VIEWING_ROOM, "From West Teller's Room: West Viewing Room"},
    {ZORK2_CHAIRMANS_OFFICE, ZORK2_BANK_SMALL_ROOM, "From Chairman's Office: Small Room"},
    {ZORK2_BANK_SMALL_ROOM, ZORK2_VAULT, "From Small Room: Vault"},
    {ZORK2_VAULT, ZORK2_BANK_SMALL_ROOM, "From Vault: Small Room"},
    {ZORK2_EAST_VIEWING_ROOM, ZORK2_WEST_VIEWING_ROOM, "From East Viewing Room: West Viewing Room"},
    {ZORK2_WEST_VIEWING_ROOM, ZORK2_EAST_VIEWING_ROOM, "From West Viewing Room: East Viewing Room"},
};
enum { Z2_CURTAIN_TRIPS = sizeof zork2_curtain_trips / sizeof *zork2_curtain_trips };
_Static_assert((unsigned)Z2_CURTAIN_TRIPS <= (unsigned)TRIP_LOG_MAX, "Zork II logs too many curtain trips");
static const TripLog zork2_curtain_log = {Z2_VAULT, ZORK2_DEPOSITORY, "Curtain of light, where it led you",
                                          zork2_curtain_trips, Z2_CURTAIN_TRIPS};

static void zork2_objective_detail(unsigned objective, const uint8_t visited[VISITED_BYTES], ObjectiveDetail *detail);
const StoryObjectives zork2_objectives = {zork2_objective_list, Z2_OBJECTIVES, "Outwit the Wizard", 400,
                                          zork2_objective_detail, zork2_notes, Z2_NOTES, &zork2_curtain_log};

// The well bucket: pour the teapot's water into it to rise to the Top of Well,
// and fill the teapot from it there to sink back down.
static void zork2_well_steps(NextStepList *list, unsigned player, bool full_teapot) {
    static const char up[] = "Can I get up the well, and if so, how?";
    static const char down[] = "How do I get back down from here?";
    unsigned bucket = z_parent(ZORK2_BUCKET);
    bool aboard = z_parent(player) == ZORK2_BUCKET;

    suggest(list, seen(list, ZORK2_CIRCULAR_ROOM) && !seen(list, ZORK2_TOP_OF_WELL) && bucket == ZORK2_CIRCULAR_ROOM &&
        full_teapot,
            ZORK2_CIRCULAR_ROOM, "Return to the Circular Room with the full teapot.", up);
    suggest(list, seen(list, ZORK2_CIRCULAR_ROOM) && !seen(list, ZORK2_TOP_OF_WELL) && !full_teapot,
            ZORK2_CIRCULAR_ROOM, "Find a way up the well in the Circular Room.", up);
    if (!seen(list, ZORK2_TOP_OF_WELL)) return;
    if (bucket != ZORK2_TOP_OF_WELL || list->room != ZORK2_TOP_OF_WELL) return;
    // Arriving, the way on is east; coming back from the Tea Room, the way is down.
    if (!seen(list, ZORK2_TEA_ROOM)) {
        if (aboard) suggest(list, true, ZORK2_TOP_OF_WELL, "Stand up to leave the bucket, then explore east.", NULL);
        return;
    }
    const char *text = aboard ? "Fill the teapot from the bucket to sink back down."
        : carried_by(ZORK2_TEAPOT, player) ? "To go back down, get in the bucket and fill the teapot from it."
        : "To go back down, bring the teapot, get in the bucket and fill it.";
    suggest(list, true, ZORK2_TOP_OF_WELL, text, down);
}

// The balloon rides up and down the volcano's west wall. These are its
// heights: the floor, the Narrow Ledge and the Wide Ledge are the places to
// land, and rising past the Wide Ledge carries it out of the volcano to a crash.
static int zork2_balloon_height(unsigned room) {
    switch (room) {
    case ZORK2_VOLCANO_BOTTOM: return 0;
    case ZORK2_VOLCANO_CORE: return 1;
    case ZORK2_VOLCANO_NEAR_SMALL_LEDGE: case ZORK2_NARROW_LEDGE: return 2;
    case ZORK2_VOLCANO_BY_VIEWING_LEDGE: return 3;
    case ZORK2_VOLCANO_NEAR_WIDE_LEDGE: case ZORK2_WIDE_LEDGE: return 4;
    default: return -1;
    }
}

static bool zork2_balloon_burning(void) {
    for (unsigned item = z_child(ZORK2_RECEPTACLE); item; item = z_sibling(item))
        if (z_attr(item, ATTR_LIT)) return true;
    return false;
}

// Hot air lifts the balloon while something burns in the open receptacle.
static bool zork2_balloon_rising(void) { return z_attr(ZORK2_RECEPTACLE, ATTR_OPEN) && zork2_balloon_burning(); }

// What gets a fire going in the receptacle.
static const char *zork2_fuel_step(void) {
    bool open = z_attr(ZORK2_RECEPTACLE, ATTR_OPEN);
    unsigned fuel = z_child(ZORK2_RECEPTACLE);
    if (!fuel && object_in_play(ZORK2_NEWSPAPER))
        return open ? "Put the newspaper in the receptacle." : "Open the receptacle and put the newspaper in it.";
    if (!fuel)
        return open ? "Put something else to burn in the receptacle."
                    : "Open the receptacle and put something else to burn in it.";
    if (fuel == ZORK2_NEWSPAPER)
        return open ? "Light a match and burn the newspaper in the receptacle."
                    : "Open the receptacle, then burn the newspaper with a match.";
    return open ? "Light a match and burn what you put in the receptacle."
                : "Open the receptacle, then burn what's in it with a match.";
}

// Where the trip goes next, from the volcano floor (0) to the Narrow Ledge (1)
// and the Wide Ledge (2), back for any treasure left on them, and then down.
enum { BALLOON_FLOOR, BALLOON_NARROW, BALLOON_WIDE };
static const int balloon_heights[] = {0, 2, 4};

static unsigned zork2_balloon_goal(const NextStepList *list, unsigned player) {
    if (!seen(list, ZORK2_NARROW_LEDGE)) return BALLOON_NARROW;
    if (!seen(list, ZORK2_WIDE_LEDGE)) return BALLOON_WIDE;
    if (zork2_treasure_waits(ZORK2_NARROW_LEDGE, player)) return BALLOON_NARROW;
    // The box takes the brick to open, so without it there is no use going back.
    bool boxed = z_parent(ZORK2_GAUDY_CROWN) == ZORK2_BOX && !z_attr(ZORK2_BOX, ATTR_OPEN);
    if (zork2_treasure_waits(ZORK2_WIDE_LEDGE, player) && (!boxed || carried_by(ZORK2_BRICK, player)))
        return BALLOON_WIDE;
    return BALLOON_FLOOR;
}

// The balloon trip: board with the newspaper and matches, burn the newspaper (or,
// once that is gone, anything else that fits) in the receptacle, land west
// beside each ledge, tie the wire to the hook before getting out, and close the
// receptacle to sink back to the floor.
static void zork2_balloon_steps(NextStepList *list, unsigned player) {
    static const char inflate[] = "Once I've determined what the basket and canvas are, how do I use them?";
    static const char fly[] = "How do I land the balloon and get back down?";
    static const char gnome[] = "What do I do about the gnome?";
    static const char *const rise_to[] = {NULL, "Wait for the balloon to rise beside the Narrow Ledge.",
                                          "Wait for the balloon to rise beside the Wide Ledge."};
    static const char *const reopen_to[] = {NULL, "Open the receptacle so the balloon rises to the Narrow Ledge.",
                                            "Open the receptacle so the balloon rises to the Wide Ledge."};
    static const char *const sink_to[] = {"Wait for the balloon to sink to the volcano floor.",
                                          "Wait for the balloon to sink beside the Narrow Ledge."};
    static const char *const close_to[] = {"Close the receptacle so the balloon sinks to the volcano floor.",
                                           "Close the receptacle so the balloon sinks to the Narrow Ledge."};
    static const char *const untie_up[] = {NULL, NULL, "Untie the wire to rise to the Wide Ledge."};
    static const char *const reopen_untie_up[] = {NULL, NULL,
                                                  "Open the receptacle and untie the wire to rise to the Wide Ledge."};
    static const char *const untie_down[] = {"Untie the wire to sink to the volcano floor.",
                                             "Untie the wire to sink to the Narrow Ledge."};
    static const char *const close_untie_down[] = {"Close the receptacle and untie the wire to sink to the floor.",
                                                   "Close the receptacle and untie the wire to sink to the Narrow Ledge."};
    static const char *const board_for[] = {"Get back in the basket to fly down to the volcano floor.",
                                            "Get back in the basket to fly to the Narrow Ledge.",
                                            "Get back in the basket to fly to the Wide Ledge."};

    if (!seen(list, ZORK2_VOLCANO_BOTTOM)) return;
    unsigned balloon = z_parent(ZORK2_BALLOON);
    bool aboard = z_parent(player) == ZORK2_BALLOON;
    bool on_ledge = list->room == ZORK2_NARROW_LEDGE || list->room == ZORK2_WIDE_LEDGE;

    // Stranded: the balloon left without the player, and only the gnome can help.
    // Once stranded, leaving the ledges by any way down solves it.
    track(list, Z2_LEDGE, false, !on_ledge);
    if (!aboard && on_ledge && balloon != list->room) {
        const char *text = z_global(ZORK2_VOLCANO_ESCAPE_OPEN) ? "Follow the gnome west through his door."
            : zork2_can_win_stranded(list->room, player)
                ? (zork2_treasure_waits(list->room, player)
                       ? "Collect every treasure here. You can't come back."
                       : "Use Enter command to jump. You'll die, but your treasures still count.")
            : z_parent(ZORK2_VOLCANO_GNOME) == list->room ? "The gnome wants a treasure, but you need them all."
            : "Wait on the ledge. A gnome comes to help stranded travelers.";
        suggest(list, true, list->room, text, gnome);
        return;
    }
    track(list, Z2_VOLCANO, false, false);

    // Until the balloon first lifts off, the goal is the original one.
    if (!seen(list, ZORK2_NARROW_LEDGE) && !seen(list, ZORK2_WIDE_LEDGE) &&
        !(aboard && (zork2_balloon_rising() || balloon != ZORK2_VOLCANO_BOTTOM))) {
        suggest(list, true, ZORK2_VOLCANO_BOTTOM, "Find a way up the volcano.", "What are the basket and canvas for?");
        return;
    }
    int height = zork2_balloon_height(balloon);
    if (height < 0) return; // Lost over the rim.
    unsigned goal = zork2_balloon_goal(list, player);
    int goal_height = balloon_heights[goal];
    bool rising = zork2_balloon_rising();
    // With nothing burning the bag goes limp, and the balloon falls and breaks.
    bool burning = zork2_balloon_burning();
    bool docked = balloon == ZORK2_NARROW_LEDGE || balloon == ZORK2_WIDE_LEDGE;
    bool tied = z_global(ZORK2_BALLOON_TIED) != 0;
    unsigned ledge_exit = balloon == ZORK2_NARROW_LEDGE ? ZORK2_LIBRARY : ZORK2_DUSTY_ROOM;
    // The Dusty Room's box has a step of its own.
    bool search = docked && tied && seen(list, ledge_exit) && zork2_treasure_waits(balloon, player) &&
        (balloon == ZORK2_NARROW_LEDGE || z_parent(ZORK2_GAUDY_CROWN) != ZORK2_BOX);
    const char *search_text = balloon == ZORK2_NARROW_LEDGE ? "Look for treasure here and in the Library before you fly on."
                                                            : "Look for treasure here and in the Dusty Room before you fly on.";

    if (!aboard) {
        if (balloon == ZORK2_VOLCANO_BOTTOM && goal != BALLOON_FLOOR) {
            bool fuel = carried_by(ZORK2_NEWSPAPER, player) || z_child(ZORK2_RECEPTACLE);
            bool matches = carried_by(ZORK2_MATCHBOOK, player);
            // Both start on the Gazebo's table.
            bool gazebo = (fuel || z_parent(ZORK2_NEWSPAPER) == ZORK2_TABLE_178) &&
                (matches || z_parent(ZORK2_MATCHBOOK) == ZORK2_TABLE_178);
            // With the newspaper burned or lost, anything that fits the receptacle will do.
            bool newspaper = object_in_play(ZORK2_NEWSPAPER);
            const char *text = fuel && matches ? "Get in the basket at Volcano Bottom."
                : fuel ? (gazebo ? "Bring the matchbook from the Gazebo to the basket."
                                 : "Bring the matchbook to the basket.")
                : !newspaper ? (matches ? "Bring something else to burn to the basket."
                                        : "Bring the matchbook and something else to burn to the basket.")
                : matches ? (gazebo ? "Bring the newspaper from the Gazebo to the basket."
                                    : "Bring the newspaper to the basket.")
                : gazebo ? "Bring the newspaper and matchbook from the Gazebo to the basket."
                         : "Bring the newspaper and matchbook to the basket.";
            suggest(list, true, balloon, text, inflate);
        } else if (docked && !tied && list->room == balloon) {
            warn(list, true, balloon, "Get back in the basket now, or the balloon floats away.", fly);
        } else if (search) {
            suggest(list, true, balloon, search_text, fly);
        } else if (docked && tied && seen(list, ledge_exit) && height != goal_height) {
            suggest(list, true, balloon, burning ? board_for[goal] : "Bring something to burn back to the basket.", fly);
        }
        return;
    }

    // Untied at a ledge, the balloon leaves on the next turn: tie up on arrival,
    // and once the ledge is explored, untying is the way to fly on.
    if (docked && (tied || !seen(list, ledge_exit))) {
        const char *text;
        if (!tied) text = "Tie the braided wire to the hook before you get out.";
        else if (!seen(list, ledge_exit) || (height == goal_height && !search)) text = "Stand up to leave the basket, then explore south.";
        else if (search) text = search_text;
        else if (!burning) text = zork2_fuel_step();
        else if (goal_height > height) text = rising ? untie_up[goal] : reopen_untie_up[goal];
        else text = rising ? close_untie_down[goal] : untie_down[goal];
        (tied ? suggest : warn)(list, true, balloon, text, fly);
        return;
    }

    const char *text = NULL, *topic = fly;
    // Landing as the balloon rises, or closing before it leaves the volcano, cannot wait.
    bool hurry = rising && height == goal_height && goal != BALLOON_FLOOR;
    if (height == goal_height) {
        if (goal == BALLOON_FLOOR) text = "Stand up to leave the basket.";
        else if (goal == BALLOON_NARROW)
            text = rising ? "Land west on the Narrow Ledge before the balloon rises past it."
                          : "Land west on the Narrow Ledge now.";
        else text = rising ? "Land west on the Wide Ledge now, before the balloon leaves the volcano."
                           : "Land west on the Wide Ledge now.";
    } else if (height < goal_height) {
        if (!rising && height == 0) topic = inflate;
        if (rising) text = rise_to[goal];
        else if (!burning) {
            text = zork2_fuel_step();
            hurry = height > 0;
        } else text = reopen_to[goal];
    } else if (rising) {
        text = height == 4 ? "Close the receptacle now, or the balloon leaves the volcano." : close_to[goal];
        hurry = height == 4;
    } else if (!burning) {
        text = zork2_fuel_step();
        hurry = true;
    } else {
        text = sink_to[goal];
    }
    (hurry ? warn : suggest)(list, true, balloon, text, topic);
}

// Goals that are easy to miss. Each row names the goal only; the InvisiClue it
// opens keeps the original first clue and gives the specific answer next.
static void zork2_hidden_goals(NextStepList *list, unsigned player) {
    // The Oddly-angled Rooms open a passage once walked like a baseball diamond.
    bool solved = z_global(ZORK2_DIAMOND_SOLVED);
    track(list, Z2_ANGLED, seen(list, ZORK2_ANGLED_ENTRY), solved);
    suggest(list, seen(list, ZORK2_ANGLED_ENTRY) && !solved, ZORK2_ANGLED_ENTRY,
            "Find the way through the Oddly-angled Rooms.", "What in the world do I do in the Oddly Angled Room?");
    track(list, Z2_PASSAGE, solved, seen(list, ZORK2_CERBERUS_ROOM));
    suggest(list, solved && !seen(list, ZORK2_CERBERUS_ROOM), ZORK2_ANGLED_ENTRY,
            "See where the new passage in the Oddly-angled Rooms leads.", NULL);
    // The alarm stops anyone who walks out past the tellers with the bank's treasures.
    unsigned room = list->room;
    bool in_bank = room == ZORK2_VAULT || room == ZORK2_BANK_SMALL_ROOM || room == ZORK2_DEPOSITORY ||
        room == ZORK2_EAST_TELLER || room == ZORK2_WEST_TELLER;
    bool carrying = carried_by(ZORK2_BANK_BILLS, player) || carried_by(ZORK2_BANK_PORTRAIT, player);
    bool loot = carrying ||
        z_parent(ZORK2_BANK_BILLS) == ZORK2_DEPOSITORY || z_parent(ZORK2_BANK_PORTRAIT) == ZORK2_DEPOSITORY;
    // Out means carrying a treasure beyond the bank's entrance and viewing rooms.
    bool near_bank = in_bank || room == ZORK2_BANK_ENTRANCE || room == ZORK2_EAST_VIEWING_ROOM ||
        room == ZORK2_WEST_VIEWING_ROOM;
    track(list, Z2_BANK_EXIT, false, carrying && !near_bank);
    suggest(list, in_bank && loot, room, "Find a way out of the bank with the treasures.",
            "How do I turn off the alarm system?");
}

// The rusty box opens only to a bomb. Once its fuse is lit, and once it has
// blown, the room is dangerous, so the row turns into a warning.
static const char *zork2_box_step(unsigned room) {
    if (z_attr(ZORK2_BOX, ATTR_OPEN)) return "Take the crown and leave quickly, before the room collapses.";
    if (zork2_fuse_burning()) return room == ZORK2_DUSTY_ROOM ? "Leave the Dusty Room now, before the brick explodes."
                                                              : NULL;
    return "Find a way to open the box in the Dusty Room.";
}

void zork2_next_steps(NextStepList *list, unsigned player) {
    bool full_teapot = z_parent(ZORK2_WATER_186) == ZORK2_TEAPOT && z_parent(ZORK2_TEAPOT) == player;
    bool holding_sphere = z_parent(ZORK2_RUBY_SPHERE) == player || z_parent(ZORK2_DIAMOND_SPHERE) == player ||
        z_parent(ZORK2_SAPPHIRE_SPHERE) == player;
    unsigned room = list->room;

    bool riddle_open = z_attr(ZORK2_RIDDLE_DOOR, ATTR_OPEN);
    track(list, Z2_RIDDLE, seen(list, ZORK2_RIDDLE_ROOM), riddle_open);
    suggest(list, seen(list, ZORK2_RIDDLE_ROOM) && !riddle_open, ZORK2_RIDDLE_ROOM,
            "Try an answer to the riddle in the Riddle Room.", "What is the solution to the riddle?");
    track(list, Z2_WELL, seen(list, ZORK2_CIRCULAR_ROOM), seen(list, ZORK2_TOP_OF_WELL));
    zork2_well_steps(list, player, full_teapot);
    track(list, Z2_CAKES, seen(list, ZORK2_TEA_ROOM), seen(list, ZORK2_POSTS_ROOM));
    suggest(list, seen(list, ZORK2_TEA_ROOM) && !seen(list, ZORK2_POSTS_ROOM), ZORK2_TEA_ROOM,
            "Examine the cakes in the Tea Room before you eat one.", "What do the cakes do?");
    bool pool = z_parent(ZORK2_POOL_OF_TEARS) == ZORK2_POOL_ROOM;
    track(list, Z2_POOL, seen(list, ZORK2_POOL_ROOM), !pool);
    suggest(list, seen(list, ZORK2_POOL_ROOM) && pool, ZORK2_POOL_ROOM,
            "Find a way to deal with the pool in the Pool Room.", "How can I get the object under the water?");
    // Taking the sphere drops a cage over the player; it counts once they are out.
    bool caged = room == ZORK2_GAS_CAGE;
    bool sphere_waits = z_parent(ZORK2_RUBY_SPHERE) == ZORK2_DINGY_CLOSET;
    track(list, Z2_RED_SPHERE, seen(list, ZORK2_DINGY_CLOSET) || caged, !sphere_waits && !caged);
    suggest(list, caged, ZORK2_GAS_CAGE, "Get someone to lift the cage.", "How can I take the red sphere?");
    suggest(list, seen(list, ZORK2_DINGY_CLOSET) && sphere_waits && !caged, ZORK2_DINGY_CLOSET,
            "Find a safe way to take the red sphere in the Dingy Closet.", "How can I take the red sphere?");
    bool stopped = z_global(ZORK2_CAROUSEL_STOPPED);
    track(list, Z2_CAROUSEL, seen(list, ZORK2_CAROUSEL), stopped);
    suggest(list, seen(list, ZORK2_CAROUSEL) && !stopped, ZORK2_CAROUSEL,
            "Find a way to stop the Carousel Room from spinning.",
            "I'm getting tired of the carousel; can it be stopped?");
    bool violin_boxed = z_parent(ZORK2_VIOLIN) == ZORK2_STEEL_BOX;
    track(list, Z2_STEEL_BOX, stopped, !violin_boxed);
    suggest(list, stopped && violin_boxed, ZORK2_CAROUSEL,
            "Open the steel box in the Carousel Room.", "What is in the steel box in the Carousel Room?");
    bool oak_open = z_global(ZORK2_OAK_DOOR_UNLOCKED);
    track(list, Z2_TINY_DOOR, seen(list, ZORK2_TINY_ROOM), oak_open);
    suggest(list, seen(list, ZORK2_TINY_ROOM) && !oak_open, ZORK2_TINY_ROOM,
            "Find a way through the locked door in the Tiny Room.", "How do I open the door in the Tiny Room?");
    bool melted = z_global(ZORK2_GLACIER_MELTED);
    track(list, Z2_DRAGON, seen(list, ZORK2_DRAGON_ROOM), melted);
    suggest(list, seen(list, ZORK2_DRAGON_ROOM) && !melted, ZORK2_DRAGON_ROOM,
            "Find a way past the dragon in the Dragon Room.", "How do I kill the dragon?");
    // The ruby waits in the Lava Room, which the glacier blocked.
    bool ruby_waits = z_parent(ZORK2_RUBY) == ZORK2_LAVA_ROOM;
    track(list, Z2_RUBY, melted, !ruby_waits);
    suggest(list, melted && ruby_waits, ZORK2_ICE_ROOM,
            "See where the Ice Room leads now that the glacier has melted.",
            "Is there a way to get past the ice in the Ice Room?");
    bool awake = z_global(ZORK2_PRINCESS_AWAKE);
    unsigned princess = z_parent(ZORK2_PRINCESS);
    track(list, Z2_PRINCESS, seen(list, ZORK2_DRAGONS_LAIR), awake);
    suggest(list, seen(list, ZORK2_DRAGONS_LAIR) && princess == ZORK2_DRAGONS_LAIR && !awake, ZORK2_DRAGONS_LAIR,
            "Help the princess in the Dragon's Lair.", "How do I wake the princess?");
    // She leaves for good a few turns after reaching the Gazebo, and the unicorn
    // gives up its key only to someone who is there with her.
    bool key_waits = z_parent(ZORK2_GOLD_KEY) == ZORK2_UNICORN_26;
    track(list, Z2_FOLLOW, awake, awake && !key_waits);
    warn(list, awake && princess && key_waits, princess,
            "Follow the princess before she gets away.", "How do I catch the unicorn and get the golden key?");
    bool statuette = z_parent(ZORK2_DRAGON_STATUETTE) == ZORK2_WOODEN_CHEST;
    track(list, Z2_LAIR, seen(list, ZORK2_DRAGONS_LAIR), !statuette);
    suggest(list, seen(list, ZORK2_DRAGONS_LAIR) && statuette, ZORK2_DRAGONS_LAIR,
            "Look around the Dragon's Lair for another treasure.", "Is there anything else in the Dragon's Lair?");
    bool cobweb_open = z_attr(ZORK2_COBWEB_DOOR, ATTR_OPEN);
    bool lizard_asleep = z_global(ZORK2_LIZARD_ASLEEP);
    track(list, Z2_LIZARD, seen(list, ZORK2_GUARDED_ROOM), lizard_asleep || cobweb_open);
    suggest(list, seen(list, ZORK2_GUARDED_ROOM) && !lizard_asleep && !cobweb_open, ZORK2_GUARDED_ROOM,
            "Get past the lizard in the Guarded Room.", "What do I do about the lizard doorkeeper?");
    track(list, Z2_GUARDED_DOOR, seen(list, ZORK2_GUARDED_ROOM), cobweb_open);
    suggest(list, seen(list, ZORK2_GUARDED_ROOM) && z_parent(ZORK2_GOLD_KEY) == player && !cobweb_open,
            ZORK2_GUARDED_ROOM, "Try the delicate gold key on the door in the Guarded Room.",
            "How do I open the door in the Guarded Room?");
    bool serpent = z_parent(ZORK2_SERPENT) == ZORK2_AQUARIUM;
    track(list, Z2_SERPENT, seen(list, ZORK2_AQUARIUM_ROOM), !serpent);
    if (seen(list, ZORK2_AQUARIUM_ROOM)) {
        suggest(list, serpent && z_parent(ZORK2_SWORD) == player, ZORK2_AQUARIUM_ROOM,
                "Bring the sword to the Aquarium Room.", "How do I kill the serpent?");
        suggest(list, z_parent(ZORK2_DIAMOND_SPHERE) == ZORK2_AQUARIUM_ROOM, ZORK2_AQUARIUM_ROOM,
                NULL, "What was in the aquarium?");
    }
    bool stand = z_parent(ZORK2_OBSIDIAN_STAND) != 0;
    track(list, Z2_STANDS, seen(list, ZORK2_WORKROOM), stand);
    suggest(list, seen(list, ZORK2_WORKROOM) && !stand && holding_sphere, ZORK2_WORKROOM,
            "Set the crystal spheres on the stands in the Wizard's Workroom.", "What are the stands for?");
    unsigned demon = z_parent(ZORK2_DEMON);
    unsigned wand = z_parent(ZORK2_WAND);
    track(list, Z2_BLACK_SPHERE, false, false);
    suggest(list, z_parent(ZORK2_OBSIDIAN_SPHERE) == player && !demon && seen(list, ZORK2_PENTAGRAM_ROOM),
            ZORK2_PENTAGRAM_ROOM, "Try the black sphere in the Pentagram Room.", "What do I do with the black sphere?");
    // The demon's help is the Wizard's wand: done once it has left the Wizard.
    track(list, Z2_DEMON, demon == ZORK2_PENTAGRAM_ROOM, wand && wand != ZORK2_WIZARD);
    bool paid = z_global(ZORK2_DEMON_PAID);
    suggest(list, demon == ZORK2_PENTAGRAM_ROOM && wand == ZORK2_WIZARD, ZORK2_PENTAGRAM_ROOM,
            paid ? "Choose the demon's one task carefully." : "Win the demon's help in the Pentagram Room.",
            paid ? "What do I do once I've satisfied the demon?" : "How do I satisfy the demon?");
    track(list, Z2_WAND, false, false);
    suggest(list, wand == player && !seen(list, ZORK2_MENHIR_ROOM), 0,
            "Find a use for the Wizard's wand.", "What is the Wizard's wand for?");
    track(list, Z2_MENHIR, seen(list, ZORK2_MENHIR_ROOM), seen(list, ZORK2_KENNEL));
    suggest(list, wand == player && seen(list, ZORK2_MENHIR_ROOM) && !seen(list, ZORK2_KENNEL), ZORK2_MENHIR_ROOM,
            "Use the wand on the menhir in the Menhir Room.", "How do I move the menhir?");
    bool collared = z_parent(ZORK2_DOG_COLLAR) == ZORK2_CERBERUS;
    track(list, Z2_CERBERUS, seen(list, ZORK2_CERBERUS_ROOM), collared || z_global(ZORK2_CERBERUS_COLLARED));
    suggest(list, seen(list, ZORK2_CERBERUS_ROOM) && !collared, ZORK2_CERBERUS_ROOM,
            "Calm the three-headed dog in the Cerberus Room.", "How do I get past Cerberus?");
    bool crypt_open = z_attr(ZORK2_CRYPT_SECRET_DOOR, ATTR_OPEN);
    track(list, Z2_CRYPT, seen(list, ZORK2_CRYPT), crypt_open);
    suggest(list, seen(list, ZORK2_CRYPT) && !crypt_open, ZORK2_CRYPT,
            "Search the Crypt for a way onward.",
            "I have all the points but somehow don't feel finished.  What do I do?");
    // The balloon's trip goes on to both ledges, so the climb is done once both are reached.
    track(list, Z2_VOLCANO, seen(list, ZORK2_VOLCANO_BOTTOM),
          seen(list, ZORK2_NARROW_LEDGE) && seen(list, ZORK2_WIDE_LEDGE));
    zork2_balloon_steps(list, player);
    // The box opens only to a bomb, so its last steps are warnings.
    bool crown_boxed = z_parent(ZORK2_GAUDY_CROWN) == ZORK2_BOX;
    const char *box_step = zork2_box_step(room);
    track(list, Z2_DUSTY_BOX, seen(list, ZORK2_DUSTY_ROOM), !crown_boxed);
    (z_attr(ZORK2_BOX, ATTR_OPEN) || zork2_fuse_burning() ? warn : suggest)(
        list, seen(list, ZORK2_DUSTY_ROOM) && crown_boxed && box_step, ZORK2_DUSTY_ROOM, box_step,
        "How can I open or remove the rusty old box?");
    bool bank = seen(list, ZORK2_DEPOSITORY) || seen(list, ZORK2_BANK_SMALL_ROOM);
    bool bills_in_vault = z_parent(ZORK2_BANK_BILLS) == ZORK2_VAULT;
    track(list, Z2_VAULT, bank, !bills_in_vault);
    suggest(list, bank && bills_in_vault, 0,
            "Find a way into the bank's vault.", "How do I get into the vault?");
    zork2_hidden_goals(list, player);
}

// Graded hints for the room puzzles that Hints offers on the spot.
static const RoomHint zork2_room_hints[] = {
    {ZORK2_RIDDLE_ROOM, {"The door expects a spoken answer.",
        "Think of a place where people draw up water.",
        "Use Speak, then Answer, and select WELL."}},
    {ZORK2_CIRCULAR_ROOM, {"Look at the bucket, and consider what you can put in it.",
        "The bucket follows the weight of the water.",
        "Enter the bucket and pour water into it. Recover the water with the teapot to come back down."}},
    {ZORK2_MENHIR_ROOM, {"The stone can be moved with help from magic.",
        "The white book explains how to direct the Wizard's wand.",
        "Aim or wave the wand at the menhir. Then use Say to cast FLOAT."}},
};

const StoryHints zork2_hints = {zork2_room_hints, sizeof(zork2_room_hints) / sizeof(zork2_room_hints[0])};

// How many treasures the demon has been given, and the stages of the balloon's
// climb. Each ledge shows once the balloon has risen within sight of it.
static void zork2_objective_detail(unsigned objective, const uint8_t visited[VISITED_BYTES], ObjectiveDetail *detail) {
    if (objective == Z2_DEMON) {
        unsigned gifts = z_global(ZORK2_DEMON_GIFTS);
        detail->counted = gifts < ZORK2_DEMON_GIFTS_NEEDED ? gifts : ZORK2_DEMON_GIFTS_NEEDED;
        detail->total = ZORK2_DEMON_GIFTS_NEEDED;
    } else if (objective == Z2_DRAGON) {
        bool melted = z_global(ZORK2_GLACIER_MELTED);
        unsigned dragon = z_parent(ZORK2_DRAGON);
        objective_part(detail, "Get the dragon to follow you", false,
                       melted || (dragon && dragon != ZORK2_DRAGON_ROOM));
        objective_part(detail, "Lead it into the Ice Room", false, melted);
    } else if (objective == Z2_TINY_DOOR) {
        // The key starts in the far side's keyhole, drops onto the mat when
        // pushed, and lands in the Tiny Room when the mat is pulled back.
        bool open = z_global(ZORK2_OAK_DOOR_UNLOCKED);
        unsigned key = z_parent(ZORK2_RUSTY_IRON_KEY);
        bool pushed = open || key != ZORK2_KEYHOLE_108;
        objective_part(detail, "Slide the place mat under the door", false,
                       pushed || z_parent(ZORK2_PLACE_MAT) == ZORK2_TINY_ROOM);
        objective_part(detail, "Push the key out of the lock", false, pushed);
        objective_part(detail, "Pull the mat back with the key", false, open || (pushed && key != 0));
    } else if (objective == Z2_STANDS) {
        static const uint8_t spheres[][2] = {{ZORK2_RUBY_SPHERE, ZORK2_RUBY_STAND},
                                             {ZORK2_SAPPHIRE_SPHERE, ZORK2_SAPPHIRE_STAND},
                                             {ZORK2_DIAMOND_SPHERE, ZORK2_DIAMOND_STAND}};
        // Once all three are set they vanish and the black sphere appears.
        unsigned placed = 0;
        for (unsigned i = 0; i < 3; i++) placed += z_parent(spheres[i][0]) == spheres[i][1];
        detail->counted = z_parent(ZORK2_OBSIDIAN_STAND) ? 3 : placed;
        detail->total = 3;
    } else if (objective == Z2_VOLCANO) {
        bool narrow = visited_has(visited, ZORK2_NARROW_LEDGE), wide = visited_has(visited, ZORK2_WIDE_LEDGE);
        bool lifted = z_global(ZORK2_BALLOON_INFLATED) || narrow || wide;
        objective_part(detail, "Fill the balloon with hot air", false, lifted);
        objective_part(detail, "Land on the Narrow Ledge", lifted, narrow);
        objective_part(detail, "Land on the Wide Ledge", narrow, wide);
    }
}
