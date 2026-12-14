#include "rules.h"
#include "ids.h"
#include "../next_steps.h"

// Zork III's Next steps: each suggestion appears once its puzzle has been
// found and goes away when the story state shows it solved.

void zork3_next_steps(NextStepList *list, unsigned player) {
    bool mirror_reached = seen(list, ZORK3_MIRROR_INTERIOR);
    suggest(list, seen(list, ZORK3_LAKE_SHORE) && !z_parent(ZORK3_GOLDEN_AMULET), ZORK3_LAKE_SHORE,
            "Find a way to reach the shiny object in the lake.", "How can I get the shiny object?");
    suggest(list, seen(list, ZORK3_CLIFF_LEDGE) && z_parent(ZORK3_CHEST) == ZORK3_CLIFF_LEDGE, ZORK3_CLIFF_LEDGE,
            "Find a way to get the chest off the Cliff Ledge.", "How do I open the chest?");
    suggest(list, seen(list, ZORK3_JEWEL_PRESENT) && z_parent(ZORK3_GOLDEN_RING) == ZORK3_PEDESTAL, ZORK3_JEWEL_PRESENT,
            "Recover the treasure stolen from the Jewel Room.", "How do I take the royal jewels?");
    suggest(list, z_parent(ZORK3_GOLDEN_RING) == player && z_global(ZORK3_ACTIVE_MUSEUM_YEAR) == 776, 0,
            "Find a way to get the golden ring out of the past.", "How do I take the royal jewels?");
    suggest(list, !z_parent(ZORK3_GOLDEN_RING) && z_global(ZORK3_RING_HIDDEN) &&
        z_global(ZORK3_ACTIVE_MUSEUM_YEAR) == 948, ZORK3_TECHNOLOGY_PRESENT,
            "Retrieve the golden ring from where you hid it.", "How do I take the royal jewels?");
    suggest(list, seen(list, ZORK3_ROYAL_PUZZLE_ROOM) && (!z_parent(ZORK3_ANCIENT_BOOK) ||
        z_parent(ZORK3_ANCIENT_BOOK) == ZORK3_ROYAL_PUZZLE_ROOM),
            ZORK3_ROYAL_PUZZLE_ROOM, "Find the book hidden in the Royal Puzzle.",
            "Is there anything I can do when I'm trapped in the small square room with marble and sandstone walls?");
    suggest(list, z_parent(ZORK3_ANCIENT_BOOK) == player &&
        list->room == ZORK3_ROYAL_PUZZLE_ROOM, ZORK3_ROYAL_PUZZLE_ROOM,
            "Find your way out of the Royal Puzzle.", "I'm lost in the puzzle. How do I get out?");
    suggest(list, seen(list, ZORK3_LAND_OF_SHADOW_30) &&
        z_parent(ZORK3_CLOAK) == ZORK3_HOODED_FIGURE, ZORK3_LAND_OF_SHADOW_30,
            "Deal with the hooded figure in the Land of Shadow.", "What do I do about the hooded figure?");
    suggest(list, z_parent(ZORK3_CLOAK) == ZORK3_LAND_OF_SHADOW_30, ZORK3_LAND_OF_SHADOW_30,
        "Don't leave the Land of Shadow empty-handed.", "What is the cloak for?");
    suggest(list, seen(list, ZORK3_ENGRAVINGS_ROOM) &&
        !z_attr(ZORK3_ENGRAVINGS_SECRET_DOOR, ATTR_OPEN), ZORK3_ENGRAVINGS_ROOM,
            "Uncover the secret of the Engravings Room.", "What do I do about the old and wizened man?");
    suggest(list, !mirror_reached && seen(list, ZORK3_BEAM_ROOM) && z_parent(ZORK3_SWORD) == player, ZORK3_BEAM_ROOM,
            "Find a way past the red beam in the Beam Room.", "What do I do about the red beam of light?");
    suggest(list, !mirror_reached && seen(list, ZORK3_BUTTON_ROOM) && z_parent(ZORK3_SWORD) == ZORK3_BEAM_ROOM &&
            !zork3_mirror_panel_open(), ZORK3_BUTTON_ROOM,
            "Check the controls in the Button Room.", "What does the red button do?");
    suggest(list, mirror_reached && !seen(list, ZORK3_DUNGEON_ENTRANCE), ZORK3_MIRROR_INTERIOR,
            "Work the controls to move the mirror.", "What is the significance of the different colored walls?");
    suggest(list, seen(list, ZORK3_DUNGEON_ENTRANCE) && !seen(list, ZORK3_NARROW_CORRIDOR), ZORK3_DUNGEON_ENTRANCE,
            "Find a way through the door at the Dungeon Entrance.",
            "How do I open the large wooden door with the barred panel?");
    suggest(list, seen(list, ZORK3_PARAPET) && !seen(list, ZORK3_PRISON_CELL), ZORK3_PARAPET,
            "Work out the dial and button on the Parapet.", "What are the sundial and button for?");
    suggest(list, seen(list, ZORK3_PRISON_CELL) && !seen(list, ZORK3_PRISON_CELL_ALT), ZORK3_PRISON_CELL,
            "Find a way out of the Prison Cell.", "How do I get out of the cell?");
    suggest(list, seen(list, ZORK3_PRISON_CELL_ALT) && z_parent(ZORK3_STRANGE_KEY) == player &&
        !z_attr(ZORK3_BRONZE_DOOR, ATTR_OPEN),
            ZORK3_PRISON_CELL_ALT,
            "Find a way through the bronze door in the Prison Cell.", "How do I unlock the bronze door?");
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
