#include "rules.h"
#include "ids.h"
#include "../next_steps.h"

// Zork III's Next steps: each suggestion appears once its puzzle has been
// found and goes away when the story state shows it solved.

// Something the player carried before the time machine left them empty-handed.
static bool zork3_left_in_jewel_room(void) {
    for (unsigned item = z_child(ZORK3_JEWEL_PRESENT); item; item = z_sibling(item))
        if (z_attr(item, ATTR_PORTABLE) && z_attr(item, ZORK3_ATTR_TOUCHED)) return true;
    return false;
}

// The golden ring: ride the gold machine to 776, take the ring before the cage
// is built, hide it under the machine's seat (nothing can be carried through
// time), ride back to 948 and look under the seat. The trip leaves everything
// carried in the Jewel Room.
static void zork3_time_machine_steps(NextStepList *list, unsigned player) {
    static const char jewels[] = "How do I take the royal jewels?";
    unsigned ring = z_parent(ZORK3_GOLDEN_RING);
    unsigned year = z_global(ZORK3_ACTIVE_MUSEUM_YEAR);
    bool hidden = z_global(ZORK3_RING_HIDDEN) != 0;

    suggest(list, seen(list, ZORK3_JEWEL_PRESENT) && ring == ZORK3_PEDESTAL, ZORK3_JEWEL_PRESENT,
            "Recover the treasure stolen from the Jewel Room.", jewels);
    suggest(list, ring == player && year == 776, 0, "Bring the golden ring back to your own time.", jewels);
    suggest(list, !ring && hidden && year == 948, ZORK3_TECHNOLOGY_PRESENT,
            "Retrieve the golden ring from where you hid it.", jewels);
    // With the ring hidden in 776, the next thing is the ride home.
    suggest(list, !ring && hidden && year == 776, z_parent(ZORK3_GOLD_MACHINE),
            z_parent(player) == ZORK3_GOLD_MACHINE ? "Set the dial to 948 and push the button."
                                                   : "Sit in the gold machine, set the dial to 948 and push the button.",
            "What does pushing the button on the gold machine do?");
    suggest(list, seen(list, ZORK3_JEWEL_PAST) && zork3_left_in_jewel_room(), ZORK3_JEWEL_PRESENT,
            "Pick up what you left in the Jewel Room.", NULL);
}

// Goals that are easy to miss. Each row names the goal only; the InvisiClue it
// opens keeps the original first clue and gives the specific answer next.
static void zork3_hidden_goals(NextStepList *list) {
    static const char light[] = "How do I get a light source to the southern end of the lake?";
    unsigned repellent = z_parent(ZORK3_GRUE_REPELLENT);
    bool key_room = seen(list, ZORK3_KEY_ROOM);
    // No light survives the lake; the way past the dark starts at the Scenic Vista's table.
    suggest(list, seen(list, ZORK3_SCENIC_VISTA) && repellent == ZORK3_ROOM_8, ZORK3_SCENIC_VISTA,
            "Find out what the table at the Scenic Vista does.", "What is the table with the \"Scenic Vista\" sign for?");
    // The table can also carry the torch to the Damp Passage, ahead of the dark beyond the lake.
    suggest(list, seen(list, ZORK3_SCENIC_VISTA) && repellent != ZORK3_ROOM_8 &&
        z_parent(ZORK3_TORCH) != ZORK3_DAMP_PASSAGE && !key_room, ZORK3_SCENIC_VISTA,
            "See where else the Scenic Vista's table can take you.",
            "What is the table with the \"Scenic Vista\" sign for?");
    suggest(list, seen(list, ZORK3_SOUTH_SHORE) && !key_room, ZORK3_SOUTH_SHORE,
            "Find a way past the darkness south of the lake.", light);
    suggest(list, repellent == ZORK3_UNDERWATER && !key_room, ZORK3_LAKE, "Find what you dropped in the lake.", light);
    // An earthquake soon breaks the aqueduct beyond the Key Room's manhole.
    suggest(list, key_room && !seen(list, ZORK3_AQUEDUCT) && !z_global(ZORK3_EARTHQUAKE_DONE), ZORK3_KEY_ROOM,
            "Find the way on from the Key Room, and don't take too long.", "I'm trapped on the Aqueduct. What do I do?");
    // The man at the cliff takes the chest up first and comes back for you.
    suggest(list, z_parent(ZORK3_CHEST) == ZORK3_CLIFF_TOP_MAN && list->room == ZORK3_CLIFF_LEDGE, ZORK3_CLIFF_LEDGE,
            "Find a way up from the Cliff Ledge.", "Can the man at the cliff be trusted?");
    // The Viking ship passes once, a while after the player arrives, and is in sight only briefly.
    suggest(list, list->room == ZORK3_FLATHEAD_OCEAN_181 && z_attr(ZORK3_VIKING_SHIP, ZORK3_ATTR_INVISIBLE) &&
        !z_global(ZORK3_SAILOR_DONE) && !z_parent(ZORK3_VIAL), ZORK3_FLATHEAD_OCEAN_181,
            "Watch the Flathead Ocean for a passing ship.", "How do I get to the ship?");
    suggest(list, list->room == ZORK3_FLATHEAD_OCEAN_181 && !z_attr(ZORK3_VIKING_SHIP, ZORK3_ATTR_INVISIBLE) &&
        !z_parent(ZORK3_VIAL), ZORK3_FLATHEAD_OCEAN_181,
            "Get the sailor's attention before his ship sails away.", "How do I get to the ship?");
}

void zork3_next_steps(NextStepList *list, unsigned player) {
    bool mirror_reached = seen(list, ZORK3_MIRROR_INTERIOR);
    suggest(list, seen(list, ZORK3_LAKE_SHORE) && !z_parent(ZORK3_GOLDEN_AMULET), ZORK3_LAKE_SHORE,
            "Search beneath the surface of the lake.", "How can I get the shiny object?");
    suggest(list, seen(list, ZORK3_CLIFF_LEDGE) && z_parent(ZORK3_CHEST) == ZORK3_CLIFF_LEDGE, ZORK3_CLIFF_LEDGE,
            "Find a way to get the chest off the Cliff Ledge.", "How do I open the chest?");
    // The iron door never opens; the earthquake that follows the Key Room opens a cleft beside it.
    suggest(list, seen(list, ZORK3_GREAT_DOOR) && !seen(list, ZORK3_MUSEUM_ENTRANCE_PRESENT), ZORK3_GREAT_DOOR,
            "Find a way past the great iron door.", "How can I open the Great Iron Door?");
    zork3_time_machine_steps(list, player);
    zork3_hidden_goals(list);
    suggest(list, seen(list, ZORK3_ROYAL_PUZZLE_ROOM) && (!z_parent(ZORK3_ANCIENT_BOOK) ||
        z_parent(ZORK3_ANCIENT_BOOK) == ZORK3_ROYAL_PUZZLE_ROOM),
            ZORK3_ROYAL_PUZZLE_ROOM, "Find the book hidden in the Royal Puzzle.",
            "Is there anything I can do when I'm trapped in the small square room with marble and sandstone walls?");
    suggest(list, z_parent(ZORK3_ANCIENT_BOOK) == player &&
        list->room == ZORK3_ROYAL_PUZZLE_ROOM, ZORK3_ROYAL_PUZZLE_ROOM,
            "Find your way out of the Royal Puzzle.", "I'm lost in the puzzle. How do I get out?");
    suggest(list, seen(list, ZORK3_LAND_OF_SHADOW_30) &&
        z_parent(ZORK3_CLOAK) == ZORK3_HOODED_FIGURE, ZORK3_LAND_OF_SHADOW_30,
            "Unmask the hooded figure in the Land of Shadow.", "What do I do about the hooded figure?");
    suggest(list, z_parent(ZORK3_CLOAK) == ZORK3_LAND_OF_SHADOW_30, ZORK3_LAND_OF_SHADOW_30,
        NULL, "What is the cloak for?");
    suggest(list, seen(list, ZORK3_ENGRAVINGS_ROOM) &&
        !z_attr(ZORK3_ENGRAVINGS_SECRET_DOOR, ATTR_OPEN), ZORK3_ENGRAVINGS_ROOM,
            "Uncover the secret of the Engravings Room.", "What do I do about the old and wizened man?");
    suggest(list, !mirror_reached && seen(list, ZORK3_BEAM_ROOM) && z_parent(ZORK3_SWORD) == player, ZORK3_BEAM_ROOM,
            "Bring the sword to the Beam Room.", "What do I do about the red beam of light?");
    suggest(list, !mirror_reached && seen(list, ZORK3_BUTTON_ROOM) && z_parent(ZORK3_SWORD) == ZORK3_BEAM_ROOM &&
            !zork3_mirror_panel_open(), ZORK3_BUTTON_ROOM,
            "Check the controls in the Button Room.", "What does the red button do?");
    suggest(list, mirror_reached && !seen(list, ZORK3_DUNGEON_ENTRANCE), ZORK3_MIRROR_INTERIOR,
            "Work the controls to move the mirror.", "What is the significance of the different colored walls?");
    suggest(list, seen(list, ZORK3_DUNGEON_ENTRANCE) && !seen(list, ZORK3_NARROW_CORRIDOR), ZORK3_DUNGEON_ENTRANCE,
            "Find a way through the door at the Dungeon Entrance.",
            "How do I open the large wooden door with the barred panel?");
    // Cell 4 is the one that leads on; once it is up, the way on is through the cell door.
    suggest(list, seen(list, ZORK3_PARAPET) && !seen(list, ZORK3_PRISON_CELL) && z_global(ZORK3_ACTIVE_CELL) != 4,
            ZORK3_PARAPET,
            "Work out the dial and button on the Parapet.", "What are the sundial and button for?");
    suggest(list, seen(list, ZORK3_PRISON_CELL) && !seen(list, ZORK3_PRISON_CELL_ALT), ZORK3_PRISON_CELL,
            "Find a way out of the Prison Cell.", "How do I get out of the cell?");
    suggest(list, seen(list, ZORK3_PRISON_CELL_ALT) && z_parent(ZORK3_STRANGE_KEY) == player &&
        !z_attr(ZORK3_BRONZE_DOOR, ATTR_OPEN),
            ZORK3_PRISON_CELL_ALT,
            "Revisit the bronze door in the Prison Cell with the strange key.", "How do I unlock the bronze door?");
}

// Graded hints for the room puzzles that Hints offers on the spot.
static const RoomHint zork3_room_hints[] = {
    {ZORK3_FLATHEAD_OCEAN_181, {"Watch the water for someone who might hear you.",
        "When the ship comes in sight, try getting the sailor's attention.",
        "Use Hail sailor while the ship is visible. Take what the sailor throws you."}},
    {ZORK3_BEAM_ROOM, {"The light beam is part of a mechanism.",
        "Leave something solid in the beam, then try the controls nearby.",
        "Use the sword to interrupt the beam. Press the red button in the Button Room, "
        "then go north into the mirror."}},
    {ZORK3_ROYAL_PUZZLE_ROOM, {"Look to survey the square around you.",
        "Sandstone walls can slide. Marble walls stay put.",
        "At the starting square, push the east wall, then use Paths to move south."}},
};

const StoryHints zork3_hints = {zork3_room_hints, sizeof(zork3_room_hints) / sizeof(zork3_room_hints[0])};
