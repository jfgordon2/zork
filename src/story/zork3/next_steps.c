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

// The golden ring: push the gold machine into the Jewel Room, ride it to 776,
// take the ring before the cage is built, hide it under the machine's seat in
// the Technology Museum (nothing can be carried through time), ride back to
// 948 and look under the seat. The trip leaves everything carried in the Jewel Room.
static void zork3_time_machine_steps(NextStepList *list, unsigned player) {
    static const char jewels[] = "How do I take the royal jewels?";
    static const char machine_topic[] = "What does pushing the button on the gold machine do?";
    unsigned ring = z_parent(ZORK3_GOLDEN_RING);
    unsigned machine = z_parent(ZORK3_GOLD_MACHINE);
    bool seated = z_parent(player) == ZORK3_GOLD_MACHINE;
    bool past = z_global(ZORK3_ACTIVE_MUSEUM_YEAR) == 776;
    bool hidden = z_global(ZORK3_RING_HIDDEN) != 0;

    if (past) {
        if (ring == ZORK3_PEDESTAL) {
            suggest(list, true, ZORK3_JEWEL_PAST, "Take the golden ring from the pedestal.", jewels);
        } else if (ring == player) {
            suggest(list, true, list->room == ZORK3_JEWEL_PAST ? ZORK3_JEWEL_PAST : machine,
                    list->room == ZORK3_JEWEL_PAST
                        ? "Once the guards leave, take the ring to the gold machine in the Technology Museum."
                        : "Hide the golden ring under the seat of the gold machine.", jewels);
        } else if (!ring && hidden) {
            suggest(list, true, machine, seated ? "Set the dial to 948 and push the button."
                                                : "Sit in the gold machine, set the dial to 948 and push the button.",
                    machine_topic);
        }
        return;
    }

    if (!ring && hidden) {
        suggest(list, true, machine, seated ? "Get out of the gold machine and look under its seat."
                                            : "Look under the seat of the gold machine.", jewels);
    } else if (ring == ZORK3_PEDESTAL && seen(list, ZORK3_JEWEL_PRESENT)) {
        unsigned room = machine;
        const char *text;
        if (machine == ZORK3_JEWEL_PRESENT)
            text = seated ? "Set the dial to 776 and push the button. What you carry stays here."
                          : "Sit in the gold machine, set the dial to 776 and push the button.";
        else if (machine == ZORK3_MUSEUM_ENTRANCE_PRESENT) text = "Push the gold machine east into the Jewel Room.";
        else if (machine == ZORK3_TECHNOLOGY_PRESENT && seen(list, ZORK3_TECHNOLOGY_PRESENT))
            text = "Push the gold machine south, then east into the Jewel Room.";
        else {
            room = ZORK3_JEWEL_PRESENT;
            text = "Recover the treasure stolen from the Jewel Room.";
        }
        suggest(list, true, room, text, jewels);
    }
    suggest(list, seen(list, ZORK3_JEWEL_PAST) && zork3_left_in_jewel_room(), ZORK3_JEWEL_PRESENT,
            "Pick up what you left in the Jewel Room.", NULL);
}

void zork3_next_steps(NextStepList *list, unsigned player) {
    bool mirror_reached = seen(list, ZORK3_MIRROR_INTERIOR);
    suggest(list, seen(list, ZORK3_LAKE_SHORE) && !z_parent(ZORK3_GOLDEN_AMULET), ZORK3_LAKE_SHORE,
            "Search beneath the surface of the lake.", "How can I get the shiny object?");
    suggest(list, seen(list, ZORK3_CLIFF_LEDGE) && z_parent(ZORK3_CHEST) == ZORK3_CLIFF_LEDGE, ZORK3_CLIFF_LEDGE,
            "Find a way to get the chest off the Cliff Ledge.", "How do I open the chest?");
    zork3_time_machine_steps(list, player);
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
    suggest(list, seen(list, ZORK3_PARAPET) && !seen(list, ZORK3_PRISON_CELL), ZORK3_PARAPET,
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
