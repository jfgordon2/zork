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
            "Find a safe home for the treasures you're carrying.", "Where do I put the treasures I find?");
    suggest(list, seen(list, ZORK1_TROLL_ROOM) && z_parent(ZORK1_TROLL) == ZORK1_TROLL_ROOM, ZORK1_TROLL_ROOM,
            "Get past the troll in the Troll Room.", "How do I negotiate with the Troll?");
    suggest(list, seen(list, ZORK1_DOME_ROOM) && !z_global(ZORK1_DOME_ROPE_TIED) &&
        !seen(list, ZORK1_TORCH_ROOM), ZORK1_DOME_ROOM,
            "Find a way down from the Dome Room.", "Can I get anywhere from the Dome Room?");
    suggest(list, book_unread && book == player, 0,
            "Something in your bag may help with the cyclops.", "How do I get past the Cyclops?");
    suggest(list, book_unread && (book == ZORK1_ALTAR || (book == ZORK1_TEMPLE_ALTAR &&
        z_parent(ZORK1_TEMPLE_ALTAR) == ZORK1_ALTAR)), ZORK1_ALTAR,
            "Look closely at what lies on the Altar.", "How do I get past the Cyclops?");
    suggest(list, seen(list, ZORK1_CYCLOPS_ROOM) && z_parent(ZORK1_CYCLOPS) == ZORK1_CYCLOPS_ROOM &&
        !seen(list, ZORK1_TREASURE_ROOM) && !seen(list, ZORK1_STRANGE_PASSAGE), ZORK1_CYCLOPS_ROOM,
            "Get past the cyclops in the Cyclops Room.", "How do I get past the Cyclops?");
    suggest(list, z_parent(ZORK1_EGG) == player && !z_attr(ZORK1_EGG, ATTR_OPEN) && z_parent(ZORK1_THIEF), 0,
            "Find a way to open the jeweled egg without breaking it.", "How do I open the egg without damaging it?");
    suggest(list, seen(list, ZORK1_TREASURE_ROOM) && z_parent(ZORK1_THIEF), ZORK1_TREASURE_ROOM,
            "Defeat the thief in the Treasure Room when you're ready.", "How do I kill the Thief?");
    suggest(list, seen(list, ZORK1_GRATING_ROOM) && z_parent(ZORK1_SKELETON_KEY) == player &&
        !z_attr(ZORK1_GRATING, ATTR_OPEN), ZORK1_GRATING_ROOM,
            "Find a way through the grating in the Grating Room.", "How do I open the grating?");
    suggest(list, seen(list, ZORK1_DAM) && !z_global(ZORK1_SLUICES_OPEN), ZORK1_DAM,
            "Find a way to open the gates of the dam.", "How is the control panel operated?");
    suggest(list, seen(list, ZORK1_LOUD_ROOM) && z_parent(ZORK1_PLATINUM_BAR) == ZORK1_LOUD_ROOM &&
        !z_global(ZORK1_LOUD_ROOM_QUIET), ZORK1_LOUD_ROOM,
            "Find a way to claim the platinum bar in the Loud Room.", "How do I get the platinum bar?");
    suggest(list, z_parent(ZORK1_CANARY) == player && !z_parent(ZORK1_BAUBLE), 0,
            "Find a use for the golden canary.",
            "Once I have the canary in an undamaged state, what do I do with it?");
    suggest(list, seen(list, ZORK1_HADES_GATE) && !z_global(ZORK1_HADES_CLEARED), ZORK1_HADES_GATE,
            "Find a way past the spirits at the Entrance to Hades.", "How do I enter Hades?");
    suggest(list, (seen(list, ZORK1_RAINBOW_END) || seen(list, ZORK1_FALLS)) &&
        !z_global(ZORK1_RAINBOW_SOLID), ZORK1_RAINBOW_END,
            "Find a way to make the rainbow solid.", "What is the significance of the rainbow?");
    suggest(list, seen(list, ZORK1_TIMBER_ROOM) && !seen(list, ZORK1_DRAFTY_ROOM), ZORK1_TIMBER_ROOM,
            "Find a way through the narrow passage in the Timber Room.",
            "How do I get through the narrow passage from the Timber Room?");
    suggest(list, seen(list, ZORK1_MACHINE_ROOM) && !z_parent(ZORK1_DIAMOND), ZORK1_MACHINE_ROOM,
            "Figure out the machine in the Machine Room.", "How do I use the machine?");
    suggest(list, seen(list, ZORK1_DAM_BASE) && z_parent(ZORK1_PILE_OF_PLASTIC) == ZORK1_DAM_BASE, ZORK1_DAM_BASE,
            "Find a use for the pile of plastic at Dam Base.", "What is the pile of plastic good for?");
    suggest(list, seen(list, ZORK1_DAM_BASE) && z_parent(ZORK1_MAGIC_BOAT) == ZORK1_DAM_BASE &&
        z_parent(player) != ZORK1_MAGIC_BOAT, ZORK1_DAM_BASE,
            "Find a way down the river from Dam Base.", "How do I control the boat?");
    suggest(list, z_parent(ZORK1_RED_BUOY) == player &&
        !z_attr(ZORK1_RED_BUOY, ATTR_OPEN), 0, "Take a closer look at the red buoy you're carrying.",
            "What is the red buoy for?");
    suggest(list, seen(list, ZORK1_SANDY_CAVE) && z_attr(ZORK1_SCARAB, ZORK1_ATTR_INVISIBLE), ZORK1_SANDY_CAVE,
            "Find what the Sandy Cave is hiding.", "Where can I use the shovel?");
    suggest(list, z_global(ZORK1_ALL_TREASURES_IN_CASE) &&
        z_parent(ZORK1_ANCIENT_MAP) == ZORK1_TROPHY_CASE, ZORK1_LIVING_ROOM,
            "Something new has appeared in the trophy case.", "How do I get into the Stone Barrow?");
    suggest(list, z_global(ZORK1_ALL_TREASURES_IN_CASE) && z_parent(ZORK1_ANCIENT_MAP) == player &&
        !seen(list, ZORK1_STONE_BARROW_244), 0,
            "Find where the ancient map leads.", "How do I get into the Stone Barrow?");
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
