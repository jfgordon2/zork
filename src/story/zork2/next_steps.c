#include "rules.h"
#include "ids.h"
#include "../next_steps.h"

// Zork II's Next steps: each suggestion appears once its puzzle has been
// found and goes away when the story state shows it solved.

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

// Hot air lifts the balloon while something burns in the open receptacle.
static bool zork2_balloon_rising(void) {
    if (!z_attr(ZORK2_RECEPTACLE, ATTR_OPEN)) return false;
    for (unsigned item = z_child(ZORK2_RECEPTACLE); item; item = z_sibling(item))
        if (z_attr(item, ATTR_LIT)) return true;
    return false;
}

// Where the trip goes next, from the volcano floor (0) to the Narrow Ledge (1)
// and the Wide Ledge (2), and back down once both have been explored.
enum { BALLOON_FLOOR, BALLOON_NARROW, BALLOON_WIDE };
static const int balloon_heights[] = {0, 2, 4};

static unsigned zork2_balloon_goal(const NextStepList *list) {
    if (!seen(list, ZORK2_NARROW_LEDGE)) return BALLOON_NARROW;
    if (!seen(list, ZORK2_WIDE_LEDGE)) return BALLOON_WIDE;
    return BALLOON_FLOOR;
}

// The balloon trip: board with the newspaper and matches, burn the newspaper in
// the receptacle, land west beside each ledge, tie the wire to the hook before
// getting out, and close the receptacle to sink back to the floor.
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
    if (!aboard && on_ledge && balloon != list->room) {
        const char *text = z_global(ZORK2_VOLCANO_ESCAPE_OPEN) ? "Follow the gnome west through his door."
            : z_parent(ZORK2_VOLCANO_GNOME) == list->room ? "Give the gnome a treasure, and he will show you a way out."
            : "Wait on the ledge. A gnome comes to help stranded travelers.";
        suggest(list, true, list->room, text, gnome);
        return;
    }

    // Until the balloon first lifts off, the goal is the original one.
    if (!seen(list, ZORK2_NARROW_LEDGE) && !seen(list, ZORK2_WIDE_LEDGE) &&
        !(aboard && (zork2_balloon_rising() || balloon != ZORK2_VOLCANO_BOTTOM))) {
        suggest(list, true, ZORK2_VOLCANO_BOTTOM, "Find a way up the volcano.", "What are the basket and canvas for?");
        return;
    }
    int height = zork2_balloon_height(balloon);
    if (height < 0) return; // Lost over the rim.
    unsigned goal = zork2_balloon_goal(list);
    int goal_height = balloon_heights[goal];
    bool rising = zork2_balloon_rising();
    bool docked = balloon == ZORK2_NARROW_LEDGE || balloon == ZORK2_WIDE_LEDGE;
    bool tied = z_global(ZORK2_BALLOON_TIED) != 0;
    unsigned ledge_exit = balloon == ZORK2_NARROW_LEDGE ? ZORK2_LIBRARY : ZORK2_DUSTY_ROOM;

    if (!aboard) {
        if (balloon == ZORK2_VOLCANO_BOTTOM && goal != BALLOON_FLOOR) {
            bool fuel = carried_by(ZORK2_NEWSPAPER, player) || z_child(ZORK2_RECEPTACLE);
            bool matches = carried_by(ZORK2_MATCHBOOK, player);
            // Both start on the Gazebo's table.
            bool gazebo = (fuel || z_parent(ZORK2_NEWSPAPER) == ZORK2_TABLE_178) &&
                (matches || z_parent(ZORK2_MATCHBOOK) == ZORK2_TABLE_178);
            const char *text = fuel && matches ? "Get in the basket at Volcano Bottom."
                : fuel ? (gazebo ? "Bring the matchbook from the Gazebo to the basket."
                                 : "Bring the matchbook to the basket.")
                : matches ? (gazebo ? "Bring the newspaper from the Gazebo to the basket."
                                    : "Bring the newspaper to the basket.")
                : gazebo ? "Bring the newspaper and matchbook from the Gazebo to the basket."
                         : "Bring the newspaper and matchbook to the basket.";
            suggest(list, true, balloon, text, inflate);
        } else if (docked && !tied && list->room == balloon) {
            suggest(list, true, balloon, "Get back in the basket now, or the balloon floats away.", fly);
        } else if (docked && tied && seen(list, ledge_exit)) {
            suggest(list, true, balloon, board_for[goal], fly);
        }
        return;
    }

    // Untied at a ledge, the balloon leaves on the next turn: tie up on arrival,
    // and once the ledge is explored, untying is the way to fly on.
    if (docked && (tied || !seen(list, ledge_exit))) {
        const char *text;
        if (!tied) text = "Tie the braided wire to the hook before you get out.";
        else if (!seen(list, ledge_exit)) text = "Stand up to leave the basket, then explore south.";
        else if (goal_height > height) text = rising ? untie_up[goal] : reopen_untie_up[goal];
        else text = rising ? close_untie_down[goal] : untie_down[goal];
        suggest(list, true, balloon, text, fly);
        return;
    }

    const char *text = NULL, *topic = fly;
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
        else if (!z_child(ZORK2_RECEPTACLE))
            text = z_attr(ZORK2_RECEPTACLE, ATTR_OPEN) ? "Put the newspaper in the receptacle."
                                                        : "Open the receptacle and put the newspaper in it.";
        else if (!z_attr(z_child(ZORK2_RECEPTACLE), ATTR_LIT))
            text = z_attr(ZORK2_RECEPTACLE, ATTR_OPEN) ? "Light a match and burn the newspaper in the receptacle."
                                                        : "Open the receptacle, then burn the newspaper with a match.";
        else text = reopen_to[goal];
    } else if (rising) {
        text = height == 4 ? "Close the receptacle now, or the balloon leaves the volcano." : close_to[goal];
    } else {
        text = sink_to[goal];
    }
    suggest(list, true, balloon, text, topic);
}

// Goals that are easy to miss. Each row names the goal only; the InvisiClue it
// opens keeps the original first clue and gives the specific answer next.
static void zork2_hidden_goals(NextStepList *list, unsigned player) {
    // The Oddly-angled Rooms open a passage once walked like a baseball diamond.
    bool solved = z_global(ZORK2_DIAMOND_SOLVED);
    suggest(list, seen(list, ZORK2_ANGLED_ENTRY) && !solved, ZORK2_ANGLED_ENTRY,
            "Find the way through the Oddly-angled Rooms.", "What in the world do I do in the Oddly Angled Room?");
    suggest(list, solved && !seen(list, ZORK2_CERBERUS_ROOM), ZORK2_ANGLED_ENTRY,
            "See where the new passage in the Oddly-angled Rooms leads.", NULL);
    // The alarm stops anyone who walks out past the tellers with the bank's treasures.
    unsigned room = list->room;
    bool in_bank = room == ZORK2_VAULT || room == ZORK2_BANK_SMALL_ROOM || room == ZORK2_DEPOSITORY ||
        room == ZORK2_EAST_TELLER || room == ZORK2_WEST_TELLER;
    bool loot = carried_by(ZORK2_BANK_BILLS, player) || carried_by(ZORK2_BANK_PORTRAIT, player) ||
        z_parent(ZORK2_BANK_BILLS) == ZORK2_DEPOSITORY || z_parent(ZORK2_BANK_PORTRAIT) == ZORK2_DEPOSITORY;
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

    suggest(list, seen(list, ZORK2_RIDDLE_ROOM) && !z_attr(ZORK2_RIDDLE_DOOR, ATTR_OPEN), ZORK2_RIDDLE_ROOM,
            "Try an answer to the riddle in the Riddle Room.", "What is the solution to the riddle?");
    zork2_well_steps(list, player, full_teapot);
    suggest(list, seen(list, ZORK2_TEA_ROOM) && !seen(list, ZORK2_POSTS_ROOM), ZORK2_TEA_ROOM,
            "Sample the cakes in the Tea Room.", "What do the cakes do?");
    suggest(list, seen(list, ZORK2_POOL_ROOM) && z_parent(ZORK2_POOL_OF_TEARS) == ZORK2_POOL_ROOM, ZORK2_POOL_ROOM,
            "Find a way to deal with the pool in the Pool Room.", "How can I get the object under the water?");
    suggest(list, list->room == ZORK2_GAS_CAGE, ZORK2_GAS_CAGE, "Get someone to lift the cage.",
        "How can I take the red sphere?");
    suggest(list, seen(list, ZORK2_DINGY_CLOSET) && z_parent(ZORK2_RUBY_SPHERE) == ZORK2_DINGY_CLOSET &&
        list->room != ZORK2_GAS_CAGE, ZORK2_DINGY_CLOSET,
            "Find a safe way to take the red sphere in the Dingy Closet.", "How can I take the red sphere?");
    suggest(list, seen(list, ZORK2_CAROUSEL) && !z_global(ZORK2_CAROUSEL_STOPPED), ZORK2_CAROUSEL,
            "Find a way to stop the Carousel Room from spinning.",
            "I'm getting tired of the carousel; can it be stopped?");
    suggest(list, z_global(ZORK2_CAROUSEL_STOPPED) &&
        z_parent(ZORK2_VIOLIN) == ZORK2_STEEL_BOX, ZORK2_CAROUSEL,
            "Open the steel box in the Carousel Room.", "What is in the steel box in the Carousel Room?");
    suggest(list, seen(list, ZORK2_TINY_ROOM) && !z_global(ZORK2_OAK_DOOR_UNLOCKED), ZORK2_TINY_ROOM,
            "Find a way through the locked door in the Tiny Room.", "How do I open the door in the Tiny Room?");
    suggest(list, seen(list, ZORK2_DRAGON_ROOM) && !z_global(ZORK2_GLACIER_MELTED), ZORK2_DRAGON_ROOM,
            "Find a way past the dragon in the Dragon Room.", "How do I kill the dragon?");
    suggest(list, seen(list, ZORK2_DRAGONS_LAIR) && z_parent(ZORK2_PRINCESS) == ZORK2_DRAGONS_LAIR &&
        !z_global(ZORK2_PRINCESS_AWAKE), ZORK2_DRAGONS_LAIR,
            "Help the princess in the Dragon's Lair.", "How do I wake the princess?");
    suggest(list, z_global(ZORK2_PRINCESS_AWAKE) && z_parent(ZORK2_PRINCESS), z_parent(ZORK2_PRINCESS),
            "Follow the princess.", "How do I catch the unicorn and get the golden key?");
    suggest(list, seen(list, ZORK2_DRAGONS_LAIR) &&
        z_parent(ZORK2_DRAGON_STATUETTE) == ZORK2_WOODEN_CHEST, ZORK2_DRAGONS_LAIR,
            "Look around the Dragon's Lair for another treasure.", "Is there anything else in the Dragon's Lair?");
    suggest(list, seen(list, ZORK2_GUARDED_ROOM) && !z_global(ZORK2_LIZARD_ASLEEP) &&
        !z_attr(ZORK2_COBWEB_DOOR, ATTR_OPEN), ZORK2_GUARDED_ROOM,
            "Get past the lizard in the Guarded Room.", "What do I do about the lizard doorkeeper?");
    suggest(list, seen(list, ZORK2_GUARDED_ROOM) && z_parent(ZORK2_GOLD_KEY) == player &&
        !z_attr(ZORK2_COBWEB_DOOR, ATTR_OPEN), ZORK2_GUARDED_ROOM,
            "Try the delicate gold key on the door in the Guarded Room.",
            "How do I open the door in the Guarded Room?");
    if (seen(list, ZORK2_AQUARIUM_ROOM)) {
        suggest(list, z_parent(ZORK2_SERPENT) == ZORK2_AQUARIUM && z_parent(ZORK2_SWORD) == player, ZORK2_AQUARIUM_ROOM,
                "Bring the sword to the Aquarium Room.", "How do I kill the serpent?");
        suggest(list, z_parent(ZORK2_DIAMOND_SPHERE) == ZORK2_AQUARIUM_ROOM, ZORK2_AQUARIUM_ROOM,
                NULL, "What was in the aquarium?");
    }
    suggest(list, seen(list, ZORK2_WORKROOM) && !z_parent(ZORK2_OBSIDIAN_STAND) && holding_sphere, ZORK2_WORKROOM,
            "Set the crystal spheres on the stands in the Wizard's Workroom.", "What are the stands for?");
    suggest(list, z_parent(ZORK2_OBSIDIAN_SPHERE) == player && !z_parent(ZORK2_DEMON) &&
        seen(list, ZORK2_PENTAGRAM_ROOM), ZORK2_PENTAGRAM_ROOM,
            "Try the black sphere in the Pentagram Room.", "What do I do with the black sphere?");
    suggest(list, z_parent(ZORK2_DEMON) == ZORK2_PENTAGRAM_ROOM &&
        z_parent(ZORK2_WAND) == ZORK2_WIZARD, ZORK2_PENTAGRAM_ROOM,
            "Win the demon's help in the Pentagram Room.", "How do I satisfy the demon?");
    suggest(list, z_parent(ZORK2_WAND) == player && !seen(list, ZORK2_MENHIR_ROOM), 0,
            "Find a use for the Wizard's wand.", "What is the Wizard's wand for?");
    suggest(list, z_parent(ZORK2_WAND) == player && seen(list, ZORK2_MENHIR_ROOM) &&
        !seen(list, ZORK2_KENNEL), ZORK2_MENHIR_ROOM,
            "Use the wand on the menhir in the Menhir Room.", "How do I move the menhir?");
    suggest(list, seen(list, ZORK2_CERBERUS_ROOM) && z_parent(ZORK2_DOG_COLLAR) != ZORK2_CERBERUS, ZORK2_CERBERUS_ROOM,
            "Calm the three-headed dog in the Cerberus Room.", "How do I get past Cerberus?");
    suggest(list, seen(list, ZORK2_CRYPT) && !z_attr(ZORK2_CRYPT_SECRET_DOOR, ATTR_OPEN), ZORK2_CRYPT,
            "Search the Crypt for a way onward.",
            "I have all the points but somehow don't feel finished.  What do I do?");
    zork2_balloon_steps(list, player);
    suggest(list, seen(list, ZORK2_DUSTY_ROOM) && z_parent(ZORK2_GAUDY_CROWN) == ZORK2_BOX &&
        zork2_box_step(list->room), ZORK2_DUSTY_ROOM,
            zork2_box_step(list->room), "How can I open or remove the rusty old box?");
    suggest(list, (seen(list, ZORK2_DEPOSITORY) || seen(list, ZORK2_BANK_SMALL_ROOM)) &&
        z_parent(ZORK2_BANK_BILLS) == ZORK2_VAULT, 0,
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
