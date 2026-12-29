#include "rules.h"
#include "ids.h"
#include "../next_steps.h"

// Zork I's Next steps: each suggestion appears once its puzzle has been
// found and goes away when the story state shows it solved.

static const uint8_t zork1_treasures[] = {
    ZORK1_EGG,              ZORK1_BROKEN_EGG,       ZORK1_CANARY,           ZORK1_BROKEN_CANARY,
    ZORK1_BAUBLE,           ZORK1_BAG_OF_COINS,     ZORK1_TRUNK_OF_JEWELS,  ZORK1_CRYSTAL_TRIDENT,
    ZORK1_CHALICE,          ZORK1_PAINTING,         ZORK1_PLATINUM_BAR,     ZORK1_POT_OF_GOLD,
    ZORK1_COFFIN,           ZORK1_SCEPTRE,          ZORK1_CRYSTAL_SKULL,    ZORK1_TORCH,
    ZORK1_JADE_FIGURINE,    ZORK1_BRACELET,         ZORK1_DIAMOND,          ZORK1_LARGE_EMERALD,
    ZORK1_SCARAB,
};

// Release 119 punctures the boat when the player boards it holding one of these.
static const struct { uint8_t object; const char *step; } zork1_sharp_items[] = {
    {ZORK1_SWORD, "Drop the sword before you board the boat."},
    {ZORK1_NASTY_KNIFE, "Drop the nasty knife before you board the boat."},
    {ZORK1_RUSTY_KNIFE, "Drop the rusty knife before you board the boat."},
    {ZORK1_STILETTO, "Drop the stiletto before you board the boat."},
    {ZORK1_BLOODY_AXE, "Drop the axe before you board the boat."},
    {ZORK1_SCEPTRE, "Drop the sceptre before you board the boat."},
};

// What to say about boarding: the plain step, or a warning about the first sharp thing in hand.
static const char *zork1_board_step(unsigned player, const char *step) {
    for (unsigned i = 0; i < sizeof zork1_sharp_items / sizeof *zork1_sharp_items; i++)
        if (z_parent(zork1_sharp_items[i].object) == player) return zork1_sharp_items[i].step;
    return step;
}

static bool zork1_on_river(unsigned room) {
    return room == ZORK1_FRIGID_RIVER_37 || room == ZORK1_FRIGID_RIVER_174 || room == ZORK1_FRIGID_RIVER_45 ||
        room == ZORK1_FRIGID_RIVER_182 || room == ZORK1_FRIGID_RIVER_53;
}

// Shores where LAUNCH puts the boat on the river above the red buoy.
static bool zork1_upstream_shore(unsigned room) {
    return room == ZORK1_DAM_BASE || room == ZORK1_WHITE_CLIFFS_BEACH || room == ZORK1_WHITE_CLIFFS_SHORE ||
        room == ZORK1_SANDY_BEACH;
}

// The boat trip: inflate, board without anything sharp, launch, take the red
// buoy at the fourth stretch of river, and land east at Sandy Beach. The
// current moves the boat every turn or two and the last stretch ends at the falls.
static void zork1_river_steps(NextStepList *list, unsigned player) {
    static const char control[] = "How do I control the boat?";
    unsigned boat = z_parent(ZORK1_MAGIC_BOAT);
    bool aboard = z_parent(player) == ZORK1_MAGIC_BOAT;
    bool buoy_floating = z_parent(ZORK1_RED_BUOY) == ZORK1_FRIGID_RIVER_182;

    unsigned punctured = z_parent(ZORK1_PUNCTURED_BOAT);
    if (punctured) {
        const char *patch = z_parent(ZORK1_VISCOUS_MATERIAL) == player
            ? "Patch the punctured boat with the gunk in your hand."
            : carried_by(ZORK1_TUBE, player) ? "Open the tube and squeeze it, then patch the boat with the gunk."
                                             : "Get the tube in the Maintenance Room to patch the boat.";
        suggest(list, true, punctured, patch, "What do I do with the object which looks like a tube of toothpaste?");
    }

    if (aboard && zork1_on_river(boat)) {
        const char *ride;
        if (boat == ZORK1_FRIGID_RIVER_182)
            ride = buoy_floating ? "Take the red buoy, then land east at Sandy Beach at once."
                                 : "Land east at Sandy Beach now, before the falls.";
        else if (boat == ZORK1_FRIGID_RIVER_53)
            ride = "Land east right away. The falls are just downstream.";
        else
            ride = buoy_floating ? "Wait and let the current carry you to the red buoy."
                                 : "Wait and let the current carry you to Sandy Beach.";
        // Near the falls, landing cannot wait.
        (boat == ZORK1_FRIGID_RIVER_182 || boat == ZORK1_FRIGID_RIVER_53 ? warn : suggest)(list, true, boat, ride,
                                                                                         control);
        return;
    }

    // The rest only matters while the buoy still floats or Sandy Beach is unexplored.
    if (!boat || (!buoy_floating && seen(list, ZORK1_SANDY_BEACH))) return;
    const char *launch = buoy_floating ? "Launch the boat from Room actions to reach the red buoy."
                                       : "Launch the boat from Room actions to ride the river.";
    if (boat == player) {
        suggest(list, true, 0, "Drop the boat at Dam Base or Sandy Beach, then board it.", control);
    } else if (boat == ZORK1_SHORE) {
        suggest(list, true, ZORK1_SHORE, "Carry the boat north to Sandy Beach and launch it there.", control);
    } else if (zork1_upstream_shore(boat)) {
        if (aboard) suggest(list, true, boat, launch, control);
        else if (boat == ZORK1_SANDY_BEACH)
            suggest(list, true, boat, zork1_board_step(player, "Board the boat at Sandy Beach and launch it."),
                    control);
        else if (boat != ZORK1_DAM_BASE)
            suggest(list, true, boat, zork1_board_step(player, "Board the boat at White Cliffs Beach and launch it."),
                    control);
    }
}

// Rooms above ground, where the trap door's way back down starts.
static bool zork1_above_ground(unsigned room) {
    static const uint8_t rooms[] = {
        ZORK1_WEST_OF_HOUSE, ZORK1_NORTH_OF_HOUSE, ZORK1_SOUTH_OF_HOUSE, ZORK1_BEHIND_HOUSE, ZORK1_KITCHEN,
        ZORK1_LIVING_ROOM,   ZORK1_ATTIC,          ZORK1_UP_A_TREE,      ZORK1_FOREST_32,    ZORK1_FOREST_87,
        ZORK1_FOREST_167,    ZORK1_FOREST_221,     ZORK1_FOREST_PATH,    ZORK1_CLEARING_128, ZORK1_GRATING_CLEARING,
        ZORK1_CANYON_VIEW,   ZORK1_ROCKY_LEDGE,    ZORK1_CANYON_BOTTOM,  ZORK1_RAINBOW_END,  ZORK1_RAINBOW,
        ZORK1_FALLS,         ZORK1_STONE_BARROW_244,
    };
    for (unsigned i = 0; i < sizeof rooms; i++)
        if (rooms[i] == room) return true;
    return false;
}

// The Temple and the rooms around it, which the coffin can only leave by prayer.
static bool zork1_temple_area(unsigned room) {
    return room == ZORK1_TORCH_ROOM || room == ZORK1_TEMPLE || room == ZORK1_EGYPTIAN_ROOM || room == ZORK1_ALTAR;
}

static bool zork1_carrying_flame(unsigned player) {
    return (carried_by(ZORK1_TORCH, player) && z_attr(ZORK1_TORCH, ATTR_LIT)) ||
           (carried_by(ZORK1_CANDLES, player) && z_attr(ZORK1_CANDLES, ATTR_LIT));
}

// The goals on Zork I's Objectives tracker, in story order. Filling the trophy
// case is the chapter's goal, so it has no row of its own; the goal band counts
// the treasures in it instead.
enum {
    Z1_GHOST, Z1_HOUSE, Z1_WAY_DOWN, Z1_TREASURE_HOME, Z1_TROLL, Z1_WAY_UP, Z1_EGG, Z1_CANARY, Z1_DOME,
    Z1_BOOK, Z1_MIRRORS, Z1_MAZE, Z1_CYCLOPS, Z1_THIEF, Z1_GRATING, Z1_COFFIN, Z1_HADES, Z1_DAM, Z1_RESERVOIR, Z1_LOUD_ROOM,
    Z1_PLASTIC, Z1_RIVER, Z1_BUOY, Z1_SANDY_CAVE, Z1_RAINBOW, Z1_BAT, Z1_FLAME, Z1_COAL_MINE, Z1_TIMBER,
    Z1_MACHINE, Z1_DIAMOND_UP, Z1_MAP, Z1_OBJECTIVES
};
_Static_assert((int)Z1_OBJECTIVES <= (int)OBJECTIVE_MAX, "Zork I has too many objectives");

// The maze's rooms; its dead ends are left out, since every way into them passes
// through one of these.
static const uint8_t zork1_maze[] = {
    ZORK1_MAZE_19,  ZORK1_MAZE_34,  ZORK1_MAZE_42,  ZORK1_MAZE_50,  ZORK1_MAZE_51,  ZORK1_MAZE_54,
    ZORK1_MAZE_81,  ZORK1_MAZE_ENTRANCE, ZORK1_MAZE_134, ZORK1_MAZE_152, ZORK1_MAZE_158, ZORK1_MAZE_161,
    ZORK1_MAZE_170, ZORK1_MAZE_193, ZORK1_MAZE_218,
};

static const char river_topic[] = "How do I control the boat?";

static const Objective zork1_objective_list[Z1_OBJECTIVES] = {
    [Z1_GHOST] = {0, true, "Not dead yet", "Find a way to resurrect yourself.",
                  "What happens when you die in Zork I?"},
    [Z1_HOUSE] = {0, false, "Nobody's home", "Find a way into the white house.",
                  "How do I get into the house?"},
    [Z1_WAY_DOWN] = {ZORK1_LIVING_ROOM, false, "Going underground", "Search the Living Room for a way down.",
                     "How do I get into the dungeons?"},
    [Z1_TREASURE_HOME] = {ZORK1_LIVING_ROOM, false, "Trophy case (350 to finish)",
                          "Collect all 19 treasures. The ending needs 350 points.",
                          "Where do I put the treasures I find?"},
    [Z1_TROLL] = {ZORK1_TROLL_ROOM, false, "Don't feed the troll", "Get past the troll in the Troll Room.",
                  "How do I negotiate with the Troll?"},
    [Z1_WAY_UP] = {0, false, "Find another way up", "Find a way back up with your treasure.",
                   "Can the trapdoor be opened from below?"},
    [Z1_EGG] = {0, false, "More than one way to crack an egg", "Find someone skilled enough to open the jeweled egg.",
                "How do I open the egg without damaging it?"},
    [Z1_CANARY] = {0, false, "A little bird told me", "Wind the golden canary somewhere in the forest.",
                   "Once I have the canary in an undamaged state, what do I do with it?"},
    [Z1_DOME] = {ZORK1_DOME_ROOM, false, "Get down from the Dome Room", "Find a way down from the Dome Room.",
                 "Can I get anywhere from the Dome Room?"},
    [Z1_BOOK] = {ZORK1_ALTAR, false, "Read the black book", "Find the black book again and read it.",
                 "How do I get past the Cyclops?"},
    [Z1_MIRRORS] = {ZORK1_MIRROR_NORTH, false, "Mirror, mirror",
                    "Find out what is special about the mirror in the Mirror Room.",
                    "Is there anything special about the mirror?"},
    [Z1_MAZE] = {ZORK1_MAZE_ENTRANCE, false, "Twisty little passages", "Find the exit on the far side of the maze.",
                 "How do I get through the Maze?"},
    [Z1_CYCLOPS] = {ZORK1_CYCLOPS_ROOM, false, "It's all Greek to the cyclops", "Get past the cyclops in the Cyclops Room.",
                    "How do I get past the Cyclops?"},
    [Z1_THIEF] = {ZORK1_TREASURE_ROOM, false, "Stop, thief!",
                  "Defeat the thief in the Treasure Room when you're ready.", "How do I kill the Thief?"},
    [Z1_GRATING] = {ZORK1_GRATING_ROOM, false, "Open the grating", "Find a way to open the grating overhead.",
                    "How do I open the grating?"},
    [Z1_COFFIN] = {0, false, "Leave the Temple with the coffin", "Find a way out of the Temple area with the coffin.",
                   "How do I get out of the Temple area?"},
    [Z1_HADES] = {ZORK1_HADES_GATE, false, "Give up the ghosts",
                  "Find a way past the spirits at the Entrance to Hades.", "How do I enter Hades?"},
    [Z1_DAM] = {ZORK1_DAM, false, "Dam busters", "Find a way to open the gates of the dam.",
                "How is the control panel operated?"},
    [Z1_RESERVOIR] = {ZORK1_RESERVOIR_SOUTH, false, "Search the drained reservoir",
                      "See what draining the reservoir uncovers.", NULL},
    [Z1_LOUD_ROOM] = {ZORK1_LOUD_ROOM, false, "Can you hear me now?",
                      "Quiet the Loud Room to claim the platinum bar.", "How do I get the platinum bar?"},
    [Z1_PLASTIC] = {ZORK1_DAM_BASE, false, "Full of hot air",
                    "Find a way to inflate the pile of plastic at Dam Base.", "What is the pile of plastic good for?"},
    [Z1_RIVER] = {ZORK1_DAM_BASE, false, "Go with the flow", "Board the boat and ride the river.", river_topic},
    [Z1_BUOY] = {0, false, "Find a use for the red buoy", NULL, "What is the red buoy for?"},
    [Z1_SANDY_CAVE] = {ZORK1_SANDY_CAVE, false, "Dig deep", "Search the sand in the Sandy Cave.",
                       "Where can I use the shovel?"},
    [Z1_RAINBOW] = {ZORK1_RAINBOW_END, false, "Take the rainbow road", "Find a way to cross Aragain Falls.",
                    "What is the significance of the rainbow?"},
    [Z1_BAT] = {ZORK1_BAT_ROOM, false, "Don't get carried away", "Find a way to keep the bat from carrying you off.",
                "What do I do about the bat?"},
    [Z1_FLAME] = {0, true, "Mind your flame", "Think about your flame before you go any lower.",
                  "Is the gas of any use?"},
    [Z1_COAL_MINE] = {ZORK1_GAS_ROOM, false, "Get through the coal mine", "Find your way through the coal mine.",
                      "How do I find my way through the coal mine?"},
    [Z1_TIMBER] = {ZORK1_TIMBER_ROOM, false, "Tight squeeze",
                   "Find a way through the narrow passage in the Timber Room.",
                   "How do I get through the narrow passage from the Timber Room?"},
    [Z1_MACHINE] = {ZORK1_MACHINE_ROOM, false, "Under pressure", "Figure out the machine in the Machine Room.",
                    "How do I use the machine?"},
    [Z1_DIAMOND_UP] = {0, false, "Diamond in the rough", "Find a way to bring the diamond back up.",
                       "How do I get through the narrow passage from the Timber Room?"},
    [Z1_MAP] = {0, false, "X marks the spot", "Follow the ancient map.", "How do I get into the Stone Barrow?"},
};

// Goals that are easy to miss. Each row names the goal only; the InvisiClue it
// opens keeps the original first clue and gives the specific answer next.
static void zork1_hidden_goals(NextStepList *list, unsigned player, bool carrying_treasure) {
    // With the trap door shut behind them and no other way open yet, only the
    // Studio's chimney leads up, and it takes the lantern and one other thing.
    // Once found, getting above ground again, or opening another way, solves it.
    unsigned room = list->room;
    bool other_way = trapdoor_open() || z_global(ZORK1_CYCLOPS_FLED) || z_attr(ZORK1_GRATING, ATTR_OPEN);
    track(list, Z1_WAY_UP, false, other_way || zork1_above_ground(room));
    suggest(list, carrying_treasure && !other_way && seen(list, ZORK1_CELLAR) && !zork1_above_ground(room),
            ZORK1_STUDIO, "Find a way back up with your treasure.", "Can the trapdoor be opened from below?");
    // The coffin counts as out once it is carried beyond the Temple area or stored.
    unsigned coffin = z_parent(ZORK1_COFFIN);
    track(list, Z1_COFFIN, false, (carried_by(ZORK1_COFFIN, player) && !zork1_temple_area(room)) ||
                                      coffin == ZORK1_TROPHY_CASE);
    suggest(list, carried_by(ZORK1_COFFIN, player) && zork1_temple_area(room), ZORK1_ALTAR,
            "Find a way out of the Temple area with the coffin.", "How do I get out of the Temple area?");
    // A flame below the Shaft Room ignites the Gas Room.
    unsigned diamond = z_parent(ZORK1_DIAMOND);
    track(list, Z1_FLAME, false, false);
    warn(list, (room == ZORK1_SHAFT_ROOM || room == ZORK1_SMELLY_ROOM) &&
        (!diamond || diamond == ZORK1_MACHINE) && zork1_carrying_flame(player), room,
            "Think about your flame before you go any lower.", "Is the gas of any use?");
    track(list, Z1_COAL_MINE, seen(list, ZORK1_GAS_ROOM), seen(list, ZORK1_LADDER_TOP));
    suggest(list, seen(list, ZORK1_GAS_ROOM) && !seen(list, ZORK1_LADDER_TOP), ZORK1_GAS_ROOM,
            "Find your way through the coal mine.", "How do I find my way through the coal mine?");
    // The diamond is too heavy for the Timber Room's squeeze. It is up once it
    // has left the far side, in hand or in the raised basket.
    bool far_side = room == ZORK1_DRAFTY_ROOM || room == ZORK1_MACHINE_ROOM;
    bool lowered = z_parent(ZORK1_SHAFT_BASKET) == ZORK1_DRAFTY_ROOM;
    bool stuck = (diamond == player && far_side) || (diamond == ZORK1_SHAFT_BASKET && lowered);
    bool below = diamond == ZORK1_MACHINE || diamond == ZORK1_DRAFTY_ROOM || diamond == ZORK1_MACHINE_ROOM;
    track(list, Z1_DIAMOND_UP, false, diamond && !stuck && !below);
    suggest(list, stuck, far_side ? ZORK1_DRAFTY_ROOM : ZORK1_SHAFT_ROOM, "Find a way to bring the diamond back up.",
            "How do I get through the narrow passage from the Timber Room?");
    unsigned trunk = z_parent(ZORK1_TRUNK_OF_JEWELS);
    track(list, Z1_RESERVOIR, z_global(ZORK1_SLUICES_OPEN), trunk != ZORK1_RESERVOIR);
    suggest(list, z_global(ZORK1_SLUICES_OPEN) && trunk == ZORK1_RESERVOIR,
            ZORK1_RESERVOIR_SOUTH, "See what draining the reservoir uncovers.", NULL);
}

void zork1_next_steps(NextStepList *list, unsigned player) {
    // A spirit can do nothing else until it returns to life.
    track(list, Z1_GHOST, false, false);
    if (zork1_player_is_ghost()) {
        warn(list, true, ZORK1_ALTAR, "Find a way to resurrect yourself.", "What happens when you die in Zork I?");
        return;
    }
    bool carrying_treasure = false;
    for (unsigned i = 0; i < sizeof zork1_treasures; i++)
        if (carried_by(zork1_treasures[i], player)) carrying_treasure = true;
    unsigned book = z_parent(ZORK1_BLACK_BOOK);
    bool book_unread = seen(list, ZORK1_ALTAR) && !zork1_cyclops_clue_read();
    bool house = seen(list, ZORK1_KITCHEN) || seen(list, ZORK1_LIVING_ROOM);

    track(list, Z1_HOUSE, true, house);
    suggest(list, !house, 0, "Find a way into the white house.", "How do I get into the house?");
    track(list, Z1_WAY_DOWN, seen(list, ZORK1_LIVING_ROOM), seen(list, ZORK1_CELLAR));
    suggest(list, seen(list, ZORK1_LIVING_ROOM) && !seen(list, ZORK1_CELLAR), ZORK1_LIVING_ROOM,
            "Search the Living Room for a way down.", "How do I get into the dungeons?");
    bool case_full = z_global(ZORK1_ALL_TREASURES_IN_CASE);
    track(list, Z1_TREASURE_HOME, carrying_treasure || case_full, case_full);
    suggest(list, !case_full && carrying_treasure && seen(list, ZORK1_LIVING_ROOM), ZORK1_LIVING_ROOM,
            NULL, "Where do I put the treasures I find?");
    zork1_hidden_goals(list, player, carrying_treasure);
    track(list, Z1_TROLL, seen(list, ZORK1_TROLL_ROOM), z_parent(ZORK1_TROLL) != ZORK1_TROLL_ROOM);
    suggest(list, seen(list, ZORK1_TROLL_ROOM) && z_parent(ZORK1_TROLL) == ZORK1_TROLL_ROOM, ZORK1_TROLL_ROOM,
            "Get past the troll in the Troll Room.", "How do I negotiate with the Troll?");
    track(list, Z1_DOME, seen(list, ZORK1_DOME_ROOM), z_global(ZORK1_DOME_ROPE_TIED) || seen(list, ZORK1_TORCH_ROOM));
    suggest(list, seen(list, ZORK1_DOME_ROOM) && !z_global(ZORK1_DOME_ROPE_TIED) &&
        !seen(list, ZORK1_TORCH_ROOM), ZORK1_DOME_ROOM,
            "Find a way down from the Dome Room.", "Can I get anywhere from the Dome Room?");
    // The two Mirror Rooms are far apart on foot, so arriving in one straight
    // from the other means the mirror carried you. A smashed mirror ends it.
    bool mirror_north = seen(list, ZORK1_MIRROR_NORTH), mirror_south = seen(list, ZORK1_MIRROR_SOUTH);
    bool mirror_ride = (list->room == ZORK1_MIRROR_NORTH && list->came_from == ZORK1_MIRROR_SOUTH) ||
                       (list->room == ZORK1_MIRROR_SOUTH && list->came_from == ZORK1_MIRROR_NORTH);
    bool mirror_over = mirror_ride || z_global(ZORK1_MIRROR_BROKEN);
    track(list, Z1_MIRRORS, mirror_north || mirror_south, mirror_over);
    // Once both rooms are known the step has done its job; the row keeps it.
    suggest(list, (list->room == ZORK1_MIRROR_NORTH || list->room == ZORK1_MIRROR_SOUTH) &&
                      !(mirror_north && mirror_south) && !z_global(ZORK1_MIRROR_BROKEN), list->room,
            "Find out what is special about the mirror in the Mirror Room.", "Is there anything special about the mirror?");
    track(list, Z1_BOOK, seen(list, ZORK1_ALTAR), zork1_cyclops_clue_read());
    suggest(list, book_unread && book == player, 0,
            "Read the black book in your bag.", "How do I get past the Cyclops?");
    suggest(list, book_unread && (book == ZORK1_ALTAR || (book == ZORK1_TEMPLE_ALTAR &&
        z_parent(ZORK1_TEMPLE_ALTAR) == ZORK1_ALTAR)), ZORK1_ALTAR,
            "Read the black book at the Altar.", "How do I get past the Cyclops?");
    // The maze opens onto the Cyclops Room, and onto the Grating Room by its other way out.
    bool maze_found = false, in_maze = false;
    for (unsigned i = 0; i < sizeof zork1_maze; i++) {
        maze_found |= seen(list, zork1_maze[i]);
        in_maze |= list->room == zork1_maze[i];
    }
    bool maze_done = seen(list, ZORK1_CYCLOPS_ROOM) || seen(list, ZORK1_GRATING_ROOM);
    track(list, Z1_MAZE, maze_found, maze_done);
    suggest(list, maze_found && !maze_done, in_maze ? list->room : ZORK1_MAZE_ENTRANCE,
            "Find the exit on the far side of the maze.", "How do I get through the Maze?");
    bool cyclops_here = z_parent(ZORK1_CYCLOPS) == ZORK1_CYCLOPS_ROOM;
    bool cyclops_passed = seen(list, ZORK1_TREASURE_ROOM) || seen(list, ZORK1_STRANGE_PASSAGE);
    track(list, Z1_CYCLOPS, seen(list, ZORK1_CYCLOPS_ROOM), !cyclops_here || cyclops_passed);
    suggest(list, seen(list, ZORK1_CYCLOPS_ROOM) && cyclops_here && !cyclops_passed, ZORK1_CYCLOPS_ROOM,
            "Get past the cyclops in the Cyclops Room.", "How do I get past the Cyclops?");
    // The egg counts as opened even if forced open and broken.
    bool egg_open = z_attr(ZORK1_EGG, ATTR_OPEN) || z_parent(ZORK1_BROKEN_EGG);
    track(list, Z1_EGG, z_attr(ZORK1_EGG, ZORK1_ATTR_TOUCHED), egg_open);
    suggest(list, z_parent(ZORK1_EGG) == player && !z_attr(ZORK1_EGG, ATTR_OPEN) && z_parent(ZORK1_THIEF), 0,
            "Find someone skilled enough to open the jeweled egg.", "How do I open the egg without damaging it?");
    track(list, Z1_THIEF, seen(list, ZORK1_TREASURE_ROOM), !z_parent(ZORK1_THIEF));
    // The step doesn't say who has the missing thing. The Cyclops Room leads to his lair.
    bool thief_too_soon = zork1_thief_has_needed();
    suggest(list, thief_too_soon && (seen(list, ZORK1_CYCLOPS_ROOM) || seen(list, ZORK1_TREASURE_ROOM)), 0,
            "Find what's gone missing before you fight the thief.", "The thief keeps taking my things. What can I do?");
    suggest(list, seen(list, ZORK1_TREASURE_ROOM) && z_parent(ZORK1_THIEF) && !thief_too_soon, ZORK1_TREASURE_ROOM,
            "Defeat the thief in the Treasure Room when you're ready.", "How do I kill the Thief?");
    bool grating_open = z_attr(ZORK1_GRATING, ATTR_OPEN) || z_global(ZORK1_GRATE_UNLOCKED);
    track(list, Z1_GRATING, seen(list, ZORK1_GRATING_ROOM), grating_open);
    suggest(list, seen(list, ZORK1_GRATING_ROOM) && z_parent(ZORK1_SKELETON_KEY) == player &&
        !z_attr(ZORK1_GRATING, ATTR_OPEN), ZORK1_GRATING_ROOM,
            "Revisit the Grating Room with the skeleton key.", "How do I open the grating?");
    track(list, Z1_DAM, seen(list, ZORK1_DAM), z_global(ZORK1_SLUICES_OPEN));
    suggest(list, seen(list, ZORK1_DAM) && !z_global(ZORK1_SLUICES_OPEN), ZORK1_DAM,
            "Find a way to open the gates of the dam.", "How is the control panel operated?");
    bool bar_here = z_parent(ZORK1_PLATINUM_BAR) == ZORK1_LOUD_ROOM;
    track(list, Z1_LOUD_ROOM, seen(list, ZORK1_LOUD_ROOM), !bar_here || z_global(ZORK1_LOUD_ROOM_QUIET));
    suggest(list, seen(list, ZORK1_LOUD_ROOM) && bar_here && !z_global(ZORK1_LOUD_ROOM_QUIET), ZORK1_LOUD_ROOM,
            "Quiet the Loud Room to claim the platinum bar.", "How do I get the platinum bar?");
    // A broken canary can no longer be wound, so its goal is over either way.
    // The broken canary waits inside the broken egg, which exists only once the egg breaks.
    track(list, Z1_CANARY, z_attr(ZORK1_CANARY, ZORK1_ATTR_TOUCHED),
          z_parent(ZORK1_BAUBLE) || z_parent(ZORK1_BROKEN_EGG));
    suggest(list, z_parent(ZORK1_CANARY) == player && !z_parent(ZORK1_BAUBLE), 0,
            "Wind the golden canary somewhere in the forest.",
            "Once I have the canary in an undamaged state, what do I do with it?");
    track(list, Z1_HADES, seen(list, ZORK1_HADES_GATE), z_global(ZORK1_HADES_CLEARED));
    suggest(list, seen(list, ZORK1_HADES_GATE) && !z_global(ZORK1_HADES_CLEARED), ZORK1_HADES_GATE,
            "Find a way past the spirits at the Entrance to Hades.", "How do I enter Hades?");
    bool rainbow = seen(list, ZORK1_RAINBOW_END) || seen(list, ZORK1_FALLS);
    track(list, Z1_RAINBOW, rainbow, z_global(ZORK1_RAINBOW_SOLID));
    suggest(list, rainbow && !z_global(ZORK1_RAINBOW_SOLID), ZORK1_RAINBOW_END,
            "Find a way to cross Aragain Falls.", "What is the significance of the rainbow?");
    track(list, Z1_TIMBER, seen(list, ZORK1_TIMBER_ROOM), seen(list, ZORK1_DRAFTY_ROOM));
    suggest(list, seen(list, ZORK1_TIMBER_ROOM) && !seen(list, ZORK1_DRAFTY_ROOM), ZORK1_TIMBER_ROOM,
            "Find a way through the narrow passage in the Timber Room.",
            "How do I get through the narrow passage from the Timber Room?");
    // Without the garlic, the bat carries the player off before they can pass its room. That
    // happens within one turn, so the room is marked touched without ever counting as seen.
    bool bat_met = z_attr(ZORK1_BAT_ROOM, ZORK1_ATTR_TOUCHED);
    track(list, Z1_BAT, bat_met, seen(list, ZORK1_SHAFT_ROOM));
    suggest(list, bat_met && !carried_by(ZORK1_GARLIC, player) && !seen(list, ZORK1_SHAFT_ROOM),
        ZORK1_SQUEAKY_ROOM, "Find a way to keep the bat from carrying you off.", "What do I do about the bat?");
    track(list, Z1_MACHINE, seen(list, ZORK1_MACHINE_ROOM), z_parent(ZORK1_DIAMOND) != 0);
    suggest(list, seen(list, ZORK1_MACHINE_ROOM) && !z_parent(ZORK1_DIAMOND), ZORK1_MACHINE_ROOM,
            "Figure out the machine in the Machine Room.", "How do I use the machine?");
    bool boat = z_parent(ZORK1_MAGIC_BOAT) || z_parent(ZORK1_PUNCTURED_BOAT);
    track(list, Z1_PLASTIC, seen(list, ZORK1_DAM_BASE), boat);
    suggest(list, seen(list, ZORK1_DAM_BASE) && z_parent(ZORK1_PILE_OF_PLASTIC) == ZORK1_DAM_BASE, ZORK1_DAM_BASE,
            "Find a way to inflate the pile of plastic at Dam Base.", "What is the pile of plastic good for?");
    track(list, Z1_RIVER, boat, seen(list, ZORK1_SANDY_BEACH));
    suggest(list, seen(list, ZORK1_DAM_BASE) && z_parent(ZORK1_MAGIC_BOAT) == ZORK1_DAM_BASE &&
        z_parent(player) != ZORK1_MAGIC_BOAT, ZORK1_DAM_BASE,
            zork1_board_step(player, "Board the boat at Dam Base."), river_topic);
    zork1_river_steps(list, player);
    track(list, Z1_BUOY, z_attr(ZORK1_RED_BUOY, ZORK1_ATTR_TOUCHED), z_attr(ZORK1_RED_BUOY, ATTR_OPEN));
    suggest(list, z_parent(ZORK1_RED_BUOY) == player &&
        !z_attr(ZORK1_RED_BUOY, ATTR_OPEN), 0, NULL, "What is the red buoy for?");
    bool scarab_hidden = z_attr(ZORK1_SCARAB, ZORK1_ATTR_INVISIBLE);
    track(list, Z1_SANDY_CAVE, seen(list, ZORK1_SANDY_CAVE), !scarab_hidden);
    suggest(list, seen(list, ZORK1_SANDY_CAVE) && scarab_hidden, ZORK1_SANDY_CAVE,
            "Search the sand in the Sandy Cave.", "Where can I use the shovel?");
    track(list, Z1_MAP, case_full, seen(list, ZORK1_STONE_BARROW_244));
    suggest(list, case_full && z_parent(ZORK1_ANCIENT_MAP) == ZORK1_TROPHY_CASE, ZORK1_LIVING_ROOM,
            "Take the ancient map from the trophy case.", "How do I get into the Stone Barrow?");
    suggest(list, case_full && z_parent(ZORK1_ANCIENT_MAP) == player &&
        !seen(list, ZORK1_STONE_BARROW_244), 0,
            "Follow the ancient map.", "How do I get into the Stone Barrow?");
}

// The treasures in the trophy case, and the parts of the dam's gates and the
// spirits of Hades. The dam's own description shows its bolt and green bubble;
// the steps of the Hades ritual show only once taken.
static void zork1_objective_detail(unsigned objective, const uint8_t visited[VISITED_BYTES],
                                   ObjectiveDetail *detail) {
    (void)visited;
    if (objective == NO_OBJECTIVE) {
        // A treasure counts inside another one in the case, like the canary in its egg.
        for (unsigned i = 0; i < sizeof zork1_treasures; i++) {
            unsigned holder = z_parent(zork1_treasures[i]);
            while (holder && holder != ZORK1_TROPHY_CASE && holder != ZORK1_LIVING_ROOM) holder = z_parent(holder);
            detail->counted += holder == ZORK1_TROPHY_CASE;
        }
        detail->total = ZORK1_TREASURE_COUNT;
    } else if (objective == Z1_DAM) {
        objective_part(detail, "Light the green bubble", true, z_global(ZORK1_DAM_BUTTON_ON));
        objective_part(detail, "Turn the bolt", true, z_global(ZORK1_SLUICES_OPEN));
    } else if (objective == Z1_HADES) {
        objective_part(detail, "Ring the bell", false, z_global(ZORK1_HADES_BELL_RUNG));
        objective_part(detail, "Light the candles", false, z_global(ZORK1_HADES_CANDLES_LIT));
        objective_part(detail, "Read the prayer", false, z_global(ZORK1_HADES_CLEARED));
    }
}

// Clues the story shows, kept on their objectives' Notes pages in its own words.
static const ObjectiveNote zork1_notes[] = {
    // The commandment's allusions name the cyclops's old enemy; reading it in the
    // Temple shows nothing of a cyclops the player may not have met.
    {Z1_CYCLOPS, false, "The black book", "Commandment #12592",
     "Commandment #12592\n"
     "Oh ye who go about saying unto each:  \"Hello sailor\":\n"
     "Dost thou know the magnitude of thy sin before the gods?\n"
     "Yea, verily, thou shalt be ground between two stones.\n"
     "Shall the angry gods cast thy body into the whirlpool?\n"
     "Surely, thy eye shall be put out with a sharp stick!\n"
     "Even unto the ends of the earth shalt thou wander and\n"
     "Unto the land of the dead shalt thou be sent at last.\n"
     "Surely thou shalt repent of thy cunning.", NULL},
    {Z1_DAM, true, "Dam", "Directly above the bolt is a small green plastic bubble.",
     "There is a control panel here, on which a large metal bolt is mounted. Directly above the bolt is a small "
     "green plastic bubble.", NULL},
    {Z1_DAM, true, "Maintenance Room", "a group of buttons colored blue, yellow, brown, and red",
     "On the wall in front of you is a group of buttons colored blue, yellow, brown, and red.", NULL},
    {Z1_RIVER, true, "The tan label", "FROBOZZ MAGIC BOAT COMPANY",
     "Instructions for use:\n"
     "   To get into a body of water, say \"Launch\".\n"
     "   To get to shore, say \"Land\" or the direction in which you want to maneuver the boat.", NULL},
    {Z1_MACHINE, true, "Machine Room", "On its face is a switch which is labelled \"START\".",
     "On its face is a switch which is labelled \"START\". The switch does not appear to be manipulable by any "
     "human hand (unless the fingers are about 1/16 by 1/4 inch).", NULL},
    {Z1_MAP, true, "The ancient map", "The map shows a forest with three clearings.",
     "The map shows a forest with three clearings. The largest clearing contains a house. Three paths leave the "
     "large clearing. One of these paths, leading southwest, is marked \"To Stone Barrow\".", NULL},
    // Fed the lunch, the cyclops says what else would satisfy him.
    {Z1_CYCLOPS, true, "Cyclops Room, after the lunch", "But oh, could I use a drink.",
     "The cyclops says \"Mmm Mmm. I love hot peppers! But oh, could I use a drink. Perhaps I could drink the blood "
     "of that thing.\"", NULL},
};
enum { Z1_NOTES = sizeof zork1_notes / sizeof *zork1_notes };
_Static_assert((unsigned)Z1_NOTES <= (unsigned)OBJECTIVE_NOTE_MAX, "Zork I has too many notes");

const StoryObjectives zork1_objectives = {zork1_objective_list, Z1_OBJECTIVES, "Fill the trophy case", 350,
                                          zork1_objective_detail, zork1_notes, Z1_NOTES, NULL};

// Graded hints for the room puzzles that Hints offers on the spot.
static const RoomHint zork1_room_hints[] = {
    {ZORK1_CYCLOPS_ROOM, {"The Cyclops pays attention to what you carry.",
        "Offer him lunch, then think about what he asks for.",
        "Give him lunch and then the open bottle of water. He will fall asleep and leave the stairs unguarded."}},
    {ZORK1_ALTAR, {"The book on the altar is worth reading closely.",
        "Pay attention to where the original lines of the commandment begin.",
        "Read the first letters of the commandment's lines. They spell a name that frightens the Cyclops."}},
    {ZORK1_LOUD_ROOM, {"Try a harmless command and notice what comes back to you.",
        "The sound in this room is part of the puzzle.",
        "Choose Speak, say ECHO, then take the platinum bar."}},
};

const StoryHints zork1_hints = {zork1_room_hints, sizeof(zork1_room_hints) / sizeof(zork1_room_hints[0])};
