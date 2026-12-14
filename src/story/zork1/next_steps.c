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
        suggest(list, true, boat, ride, control);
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

// Goals that are easy to miss. Each row names the goal only; the InvisiClue it
// opens keeps the original first clue and gives the specific answer next.
static void zork1_hidden_goals(NextStepList *list, unsigned player, bool carrying_treasure) {
    // With the trap door shut behind them and no other way open yet, only the
    // Studio's chimney leads up, and it takes the lantern and one other thing.
    bool other_way = trapdoor_open() || z_global(ZORK1_CYCLOPS_FLED) || z_attr(ZORK1_GRATING, ATTR_OPEN);
    suggest(list, carrying_treasure && !other_way && seen(list, ZORK1_CELLAR) && !zork1_above_ground(list->room),
            ZORK1_STUDIO, "Find a way back up with your treasure.", "Can the trapdoor be opened from below?");
    suggest(list, carried_by(ZORK1_COFFIN, player) && zork1_temple_area(list->room), ZORK1_ALTAR,
            "Find a way out of the Temple area with the coffin.", "How do I get out of the Temple area?");
    // A flame below the Shaft Room ignites the Gas Room.
    unsigned room = list->room;
    unsigned diamond = z_parent(ZORK1_DIAMOND);
    suggest(list, (room == ZORK1_SHAFT_ROOM || room == ZORK1_SMELLY_ROOM) &&
        (!diamond || diamond == ZORK1_MACHINE) && zork1_carrying_flame(player), room,
            "Think about your flame before you go any lower.", "Is the gas of any use?");
    suggest(list, seen(list, ZORK1_GAS_ROOM) && !seen(list, ZORK1_LADDER_TOP), ZORK1_GAS_ROOM,
            "Find your way through the coal mine.", "How do I find my way through the coal mine?");
    // The diamond is too heavy for the Timber Room's squeeze.
    bool far_side = room == ZORK1_DRAFTY_ROOM || room == ZORK1_MACHINE_ROOM;
    bool lowered = z_parent(ZORK1_SHAFT_BASKET) == ZORK1_DRAFTY_ROOM;
    suggest(list, (diamond == player && far_side) || (diamond == ZORK1_SHAFT_BASKET && lowered),
            far_side ? ZORK1_DRAFTY_ROOM : ZORK1_SHAFT_ROOM, "Find a way to bring the diamond back up.",
            "How do I get through the narrow passage from the Timber Room?");
    suggest(list, z_global(ZORK1_SLUICES_OPEN) && z_parent(ZORK1_TRUNK_OF_JEWELS) == ZORK1_RESERVOIR,
            ZORK1_RESERVOIR_SOUTH, "See what draining the reservoir uncovers.", NULL);
}

void zork1_next_steps(NextStepList *list, unsigned player) {
    // A spirit can do nothing else until it returns to life.
    if (zork1_player_is_ghost()) {
        suggest(list, true, ZORK1_ALTAR, "Find a way to resurrect yourself.", "What happens when you die in Zork I?");
        return;
    }
    bool carrying_treasure = false;
    for (unsigned i = 0; i < sizeof zork1_treasures; i++)
        if (carried_by(zork1_treasures[i], player)) carrying_treasure = true;
    unsigned book = z_parent(ZORK1_BLACK_BOOK);
    bool book_unread = seen(list, ZORK1_ALTAR) && !zork1_cyclops_clue_read();

    suggest(list, !seen(list, ZORK1_KITCHEN) && !seen(list, ZORK1_LIVING_ROOM), 0,
            "Find a way into the white house.", "How do I get into the house?");
    suggest(list, seen(list, ZORK1_LIVING_ROOM) && !seen(list, ZORK1_CELLAR), ZORK1_LIVING_ROOM,
            "Search the Living Room for a way down.", "How do I get into the dungeons?");
    suggest(list, carrying_treasure && seen(list, ZORK1_LIVING_ROOM), ZORK1_LIVING_ROOM,
            NULL, "Where do I put the treasures I find?");
    zork1_hidden_goals(list, player, carrying_treasure);
    suggest(list, seen(list, ZORK1_TROLL_ROOM) && z_parent(ZORK1_TROLL) == ZORK1_TROLL_ROOM, ZORK1_TROLL_ROOM,
            "Get past the troll in the Troll Room.", "How do I negotiate with the Troll?");
    suggest(list, seen(list, ZORK1_DOME_ROOM) && !z_global(ZORK1_DOME_ROPE_TIED) &&
        !seen(list, ZORK1_TORCH_ROOM), ZORK1_DOME_ROOM,
            "Find a way down from the Dome Room.", "Can I get anywhere from the Dome Room?");
    suggest(list, book_unread && book == player, 0,
            "Read the black book in your bag.", "How do I get past the Cyclops?");
    suggest(list, book_unread && (book == ZORK1_ALTAR || (book == ZORK1_TEMPLE_ALTAR &&
        z_parent(ZORK1_TEMPLE_ALTAR) == ZORK1_ALTAR)), ZORK1_ALTAR,
            "Read the black book at the Altar.", "How do I get past the Cyclops?");
    suggest(list, seen(list, ZORK1_CYCLOPS_ROOM) && z_parent(ZORK1_CYCLOPS) == ZORK1_CYCLOPS_ROOM &&
        !seen(list, ZORK1_TREASURE_ROOM) && !seen(list, ZORK1_STRANGE_PASSAGE), ZORK1_CYCLOPS_ROOM,
            "Get past the cyclops in the Cyclops Room.", "How do I get past the Cyclops?");
    suggest(list, z_parent(ZORK1_EGG) == player && !z_attr(ZORK1_EGG, ATTR_OPEN) && z_parent(ZORK1_THIEF), 0,
            "Find someone skilled enough to open the jeweled egg.", "How do I open the egg without damaging it?");
    suggest(list, seen(list, ZORK1_TREASURE_ROOM) && z_parent(ZORK1_THIEF), ZORK1_TREASURE_ROOM,
            "Defeat the thief in the Treasure Room when you're ready.", "How do I kill the Thief?");
    suggest(list, seen(list, ZORK1_GRATING_ROOM) && z_parent(ZORK1_SKELETON_KEY) == player &&
        !z_attr(ZORK1_GRATING, ATTR_OPEN), ZORK1_GRATING_ROOM,
            "Revisit the Grating Room with the skeleton key.", "How do I open the grating?");
    suggest(list, seen(list, ZORK1_DAM) && !z_global(ZORK1_SLUICES_OPEN), ZORK1_DAM,
            "Find a way to open the gates of the dam.", "How is the control panel operated?");
    suggest(list, seen(list, ZORK1_LOUD_ROOM) && z_parent(ZORK1_PLATINUM_BAR) == ZORK1_LOUD_ROOM &&
        !z_global(ZORK1_LOUD_ROOM_QUIET), ZORK1_LOUD_ROOM,
            "Quiet the Loud Room to claim the platinum bar.", "How do I get the platinum bar?");
    suggest(list, z_parent(ZORK1_CANARY) == player && !z_parent(ZORK1_BAUBLE), 0,
            "Wind the golden canary somewhere in the forest.",
            "Once I have the canary in an undamaged state, what do I do with it?");
    suggest(list, seen(list, ZORK1_HADES_GATE) && !z_global(ZORK1_HADES_CLEARED), ZORK1_HADES_GATE,
            "Find a way past the spirits at the Entrance to Hades.", "How do I enter Hades?");
    suggest(list, (seen(list, ZORK1_RAINBOW_END) || seen(list, ZORK1_FALLS)) &&
        !z_global(ZORK1_RAINBOW_SOLID), ZORK1_RAINBOW_END,
            "Find a way to make the rainbow solid.", "What is the significance of the rainbow?");
    suggest(list, seen(list, ZORK1_TIMBER_ROOM) && !seen(list, ZORK1_DRAFTY_ROOM), ZORK1_TIMBER_ROOM,
            "Find a way through the narrow passage in the Timber Room.",
            "How do I get through the narrow passage from the Timber Room?");
    // Without the garlic, the bat carries the player off before they can pass its room. That
    // happens within one turn, so the room is marked touched without ever counting as seen.
    suggest(list, z_attr(ZORK1_BAT_ROOM, ZORK1_ATTR_TOUCHED) && !carried_by(ZORK1_GARLIC, player) &&
        !seen(list, ZORK1_SHAFT_ROOM),
        ZORK1_SQUEAKY_ROOM, "Find a way to keep the bat from carrying you off.", "What do I do about the bat?");
    suggest(list, seen(list, ZORK1_MACHINE_ROOM) && !z_parent(ZORK1_DIAMOND), ZORK1_MACHINE_ROOM,
            "Figure out the machine in the Machine Room.", "How do I use the machine?");
    suggest(list, seen(list, ZORK1_DAM_BASE) && z_parent(ZORK1_PILE_OF_PLASTIC) == ZORK1_DAM_BASE, ZORK1_DAM_BASE,
            "Find a way to inflate the pile of plastic at Dam Base.", "What is the pile of plastic good for?");
    suggest(list, seen(list, ZORK1_DAM_BASE) && z_parent(ZORK1_MAGIC_BOAT) == ZORK1_DAM_BASE &&
        z_parent(player) != ZORK1_MAGIC_BOAT, ZORK1_DAM_BASE,
            zork1_board_step(player, "Board the boat at Dam Base."), "How do I control the boat?");
    zork1_river_steps(list, player);
    suggest(list, z_parent(ZORK1_RED_BUOY) == player &&
        !z_attr(ZORK1_RED_BUOY, ATTR_OPEN), 0, NULL, "What is the red buoy for?");
    suggest(list, seen(list, ZORK1_SANDY_CAVE) && z_attr(ZORK1_SCARAB, ZORK1_ATTR_INVISIBLE), ZORK1_SANDY_CAVE,
            "Search the sand in the Sandy Cave.", "Where can I use the shovel?");
    suggest(list, z_global(ZORK1_ALL_TREASURES_IN_CASE) &&
        z_parent(ZORK1_ANCIENT_MAP) == ZORK1_TROPHY_CASE, ZORK1_LIVING_ROOM,
            "Take the ancient map from the trophy case.", "How do I get into the Stone Barrow?");
    suggest(list, z_global(ZORK1_ALL_TREASURES_IN_CASE) && z_parent(ZORK1_ANCIENT_MAP) == player &&
        !seen(list, ZORK1_STONE_BARROW_244), 0,
            "Follow the ancient map.", "How do I get into the Stone Barrow?");
}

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
        "Send ECHO from Choose command words, then take the platinum bar."}},
};

const StoryHints zork1_hints = {zork1_room_hints, sizeof(zork1_room_hints) / sizeof(zork1_room_hints[0])};
