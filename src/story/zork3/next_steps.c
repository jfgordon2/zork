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

// The way to the Key Room: no light survives the lake, so fetch the grue
// repellent through the Scenic Vista's table (view II, Room 8), leave the torch
// in the Damp Passage through view III to light the way back, swim to the
// Southern Shore, dive for the dropped repellent, spray it on and walk through
// the dark to the Key Room. Its manhole leads along the aqueduct, which the
// earthquake will break.
static void zork3_key_room_steps(NextStepList *list, unsigned player) {
    static const char light[] = "How do I get a light source to the southern end of the lake?";
    static const char table[] = "What is the table with the \"Scenic Vista\" sign for?";
    static const char quake[] = "I'm trapped on the Aqueduct. What do I do?";
    if (!seen(list, ZORK3_SCENIC_VISTA)) return;
    unsigned room = list->room, view = z_global(ZORK3_VISTA_VIEW);
    unsigned repellent = z_parent(ZORK3_GRUE_REPELLENT), torch = z_parent(ZORK3_TORCH);
    bool quake_done = z_global(ZORK3_EARTHQUAKE_DONE) != 0;

    if (room == ZORK3_AQUEDUCT || room == ZORK3_HIGH_ARCH) {
        suggest(list, !quake_done, room, "Follow the aqueduct north, then slide down into the Damp Passage.", quake);
        return;
    }
    if (room == ZORK3_WATER_SLIDE) {
        suggest(list, true, room, "Slide down into the Damp Passage.", NULL);
        return;
    }
    if (seen(list, ZORK3_AQUEDUCT)) return;
    if (seen(list, ZORK3_KEY_ROOM)) {
        if (quake_done) return; // Paths warns that the manhole now leads nowhere.
        const char *text = z_parent(ZORK3_STRANGE_KEY) == ZORK3_KEY_ROOM
            ? "Take the strange key, then open the manhole cover."
            : !z_global(ZORK3_MANHOLE_OPEN) ? "Open the manhole cover and go down, before the earthquake."
            : "Go down the manhole now, before an earthquake breaks the aqueduct.";
        suggest(list, true, ZORK3_KEY_ROOM, text, quake);
        return;
    }

    // The grue repellent, from Room 8 through the table's view II.
    if (repellent == ZORK3_ROOM_8) {
        const char *text = room == ZORK3_ROOM_8 ? "Take the grue repellent before the view sends you back."
            : room != ZORK3_SCENIC_VISTA ? "Touch the Scenic Vista's table when it reads II, for the grue repellent."
            : view == 2 ? "Touch the viewing table now, while its indicator reads II."
            : "Wait for the table's indicator to read II, then touch the table.";
        suggest(list, true, room == ZORK3_ROOM_8 ? room : ZORK3_SCENIC_VISTA, text,
                room == ZORK3_ROOM_8 ? light : table);
        return;
    }

    // The torch, left in the Damp Passage through view III.
    if (torch != ZORK3_DAMP_PASSAGE && (carried_by(ZORK3_TORCH, player) || torch == ZORK3_SCENIC_VISTA)) {
        const char *text = room == ZORK3_DAMP_PASSAGE ? "Drop the torch here, to light your way back later."
            : room != ZORK3_SCENIC_VISTA ? "Bring the torch to the Scenic Vista and touch the table when it reads III."
            : torch == ZORK3_SCENIC_VISTA ? "Take the torch, then touch the table when it reads III."
            : view == 3 ? "Touch the viewing table now, while it reads III, to leave the torch there."
            : "Wait for the indicator to read III, then touch the table.";
        suggest(list, true, room == ZORK3_DAMP_PASSAGE ? room : ZORK3_SCENIC_VISTA, text,
                room == ZORK3_SCENIC_VISTA && torch != ZORK3_SCENIC_VISTA ? table : light);
        return;
    }

    // Across the lake: the cold water makes you drop everything.
    if (repellent == ZORK3_UNDERWATER) {
        const char *text = room == ZORK3_UNDERWATER ? "Take the grue repellent. It may slip away the first time."
            : room == ZORK3_LAKE ? "Dive down for the grue repellent you dropped."
            : "Swim back out on the lake and dive for the grue repellent.";
        suggest(list, true, room == ZORK3_UNDERWATER ? room : ZORK3_LAKE, text, light);
        return;
    }
    if (!carried_by(ZORK3_GRUE_REPELLENT, player)) return;
    const char *text;
    unsigned at = room;
    if (room == ZORK3_DARK_PLACE_177) text = "Go south, then east to the Key Room.";
    else if (room == ZORK3_DARK_PLACE_155) text = "Go east to the Key Room.";
    else if (room == ZORK3_SOUTH_SHORE) text = "Spray yourself with the grue repellent, then go south, south and east.";
    else if (room == ZORK3_LAKE) text = "Swim south to the Southern Shore.";
    else { text = "Swim to the Southern Shore, then dive for the repellent you drop."; at = ZORK3_SOUTH_SHORE; }
    suggest(list, true, at, text, light);
}

// The mirror box moves along the Guardians' hallway: lift the short pole,
// turn the box with the red wall until the arrow points north, lower the pole
// to steady it, push the mahogany wall to the north end, then turn it south
// and push the pine wall to leave.
static void zork3_mirror_steps(NextStepList *list) {
    static const char turn[] = "What is the significance of the different colored walls?";
    static const char move[] = "What is the significance of the mahogany wall?";
    static const char steady[] = "Is the wobble significant?";
    static const char out[] = "What is the significance of the pine wall?";
    if (!seen(list, ZORK3_MIRROR_INTERIOR) || seen(list, ZORK3_DUNGEON_ENTRANCE)) return;
    if (list->room != ZORK3_MIRROR_INTERIOR) {
        suggest(list, true, ZORK3_MIRROR_INTERIOR, "Go back into the mirror to move it.", NULL);
        return;
    }
    unsigned at = z_global(ZORK3_MIRROR_ROOM), angle = z_global(ZORK3_MIRROR_ANGLE);
    bool raised = zork3_mirror_pole_raised(), north_end = at == ZORK3_GUARDIANS_NORTH;
    unsigned facing = north_end ? 180 : 0;
    const char *text, *topic = turn;
    if (zork3_mirror_pine_open()) { text = "Go out through the open pine wall."; topic = NULL; }
    else if (angle != facing)
        text = north_end ? (raised ? "Push the red wall until the arrow points south."
                                   : "Lift the short pole, then push the red wall until the arrow points south.")
                         : (raised ? "Push the red wall until the arrow points north."
                                   : "Lift the short pole, then push the red wall until the arrow points north.");
    else if (raised) {
        text = north_end ? "Lower the short pole, then push the pine wall."
                         : "Lower the short pole to steady the box, then push the mahogany wall.";
        topic = steady;
    } else if (north_end) { text = "Push the pine wall to open the way out."; topic = out; }
    else {
        text = at == ZORK3_HALLWAY_113 ? "Push the mahogany wall three times to move north."
            : at == ZORK3_GUARDIANS_SOUTH ? "Push the mahogany wall twice more."
            : at == ZORK3_GUARDIANS_HALL ? "Push the mahogany wall once more."
            : "Push the mahogany wall to move the box north.";
        topic = move;
    }
    suggest(list, true, ZORK3_MIRROR_INTERIOR, text, topic);
}

// The bronze door is in cell 4's own place. Bring cell 4 up from the Parapet,
// step inside, and have the Dungeon Master send it home with you in it.
static void zork3_prison_steps(NextStepList *list) {
    static const char dial[] = "What are the sundial and button for?";
    static const char cell[] = "How do I get out of the cell?";
    if (!seen(list, ZORK3_PARAPET) || seen(list, ZORK3_PRISON_CELL_ALT)) return;
    unsigned room = list->room, in_place = z_global(ZORK3_CELL_IN_PLACE);
    const char *text, *topic = dial;
    if (room == ZORK3_PRISON_CELL) {
        text = in_place == 4 ? "Order the Dungeon Master to go north, set the dial to 1 and push the button."
                             : "This is the wrong cell. Bring up cell 4 from the Parapet.";
        topic = cell;
    } else if (in_place != 4) {
        text = z_global(ZORK3_PARAPET_DIAL) == 4 ? "Push the large button on the Parapet to bring up cell 4."
                                                 : "Turn the Parapet's dial to 4, then push the large button.";
        room = ZORK3_PARAPET;
    } else if (room == ZORK3_NORTH_CORRIDOR) {
        text = z_attr(ZORK3_CELL_DOOR, ATTR_OPEN) ? "Go south into the cell. Leave the Dungeon Master outside."
                                                    : "Open the cell door and go south into it.";
    } else {
        text = "Go south from the Parapet and into cell 4.";
        room = ZORK3_PARAPET;
    }
    suggest(list, true, room, text, topic);
}

// The man at the cliff takes the chest up first and comes back for you.
static void zork3_cliff_steps(NextStepList *list) {
    static const char topic[] = "Can the man at the cliff be trusted?";
    if (!seen(list, ZORK3_CLIFF_LEDGE)) return;
    unsigned chest = z_parent(ZORK3_CHEST);
    bool rope = zork3_cliff_man_visible() && zork3_cliff_rope_lowered();
    if (chest == ZORK3_CLIFF_LEDGE)
        suggest(list, true, ZORK3_CLIFF_LEDGE, rope ? "Tie the rope to the chest."
                                                    : "Wait on the Cliff Ledge until a man lowers a rope.", topic);
    else if (chest == ZORK3_CLIFF_TOP_MAN && list->room == ZORK3_CLIFF_LEDGE)
        suggest(list, true, ZORK3_CLIFF_LEDGE, rope ? "Grab the rope." : "Wait here. The man comes back for you.",
                topic);
}

// The old man in the Engravings Room appears only now and then as you enter.
static void zork3_old_man_steps(NextStepList *list, unsigned player) {
    if (!seen(list, ZORK3_ENGRAVINGS_ROOM) || z_attr(ZORK3_ENGRAVINGS_SECRET_DOOR, ATTR_OPEN)) return;
    if (!z_attr(ZORK3_ENGRAVINGS_SECRET_DOOR, ZORK3_ATTR_INVISIBLE)) {
        suggest(list, true, ZORK3_ENGRAVINGS_ROOM, "Open the secret door in the north wall.", NULL);
        return;
    }
    bool here = z_parent(ZORK3_OLD_MAN) == ZORK3_ENGRAVINGS_ROOM;
    bool bread = carried_by(ZORK3_WAYBREAD, player);
    const char *text, *topic;
    if (here && !z_global(ZORK3_OLD_MAN_AWAKE)) {
        text = "Wake the old man.";
        topic = "How do I waken the old and wizened man?";
    } else if (here) {
        text = bread ? "Give the old man the waybread." : "Bring the old man the waybread from the Cliff.";
        topic = "What do I do about the old and wizened man?";
    } else if (!bread && z_parent(ZORK3_WAYBREAD) == ZORK3_CLIFF_TOP) {
        text = "Bring the waybread from the Cliff, then visit the Engravings Room.";
        topic = "What do I do about the old and wizened man?";
    } else {
        text = "Leave and come back in. An old man sometimes appears as you enter.";
        topic = "Where do I find the old and wizened man?";
    }
    suggest(list, true, ZORK3_ENGRAVINGS_ROOM, text, topic);
}

void zork3_next_steps(NextStepList *list, unsigned player) {
    bool mirror_reached = seen(list, ZORK3_MIRROR_INTERIOR);
    suggest(list, seen(list, ZORK3_LAKE_SHORE) && !z_parent(ZORK3_GOLDEN_AMULET), ZORK3_LAKE_SHORE,
            "Search beneath the surface of the lake.", "How can I get the shiny object?");
    zork3_key_room_steps(list, player);
    zork3_cliff_steps(list);
    suggest(list, list->room == ZORK3_FLATHEAD_OCEAN_181 && !z_attr(ZORK3_VIKING_SHIP, ZORK3_ATTR_INVISIBLE) &&
        !z_parent(ZORK3_VIAL), ZORK3_FLATHEAD_OCEAN_181,
            "Hail the sailor now, while his ship is in sight.", "How do I get to the ship?");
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
    zork3_old_man_steps(list, player);
    suggest(list, !mirror_reached && seen(list, ZORK3_BEAM_ROOM) && z_parent(ZORK3_SWORD) == player, ZORK3_BEAM_ROOM,
            "Bring the sword to the Beam Room.", "What do I do about the red beam of light?");
    suggest(list, !mirror_reached && seen(list, ZORK3_BUTTON_ROOM) && z_parent(ZORK3_SWORD) == ZORK3_BEAM_ROOM &&
            !zork3_mirror_panel_open(), ZORK3_BUTTON_ROOM,
            "Check the controls in the Button Room.", "What does the red button do?");
    zork3_mirror_steps(list);
    suggest(list, seen(list, ZORK3_DUNGEON_ENTRANCE) && !seen(list, ZORK3_NARROW_CORRIDOR), ZORK3_DUNGEON_ENTRANCE,
            "Find a way through the door at the Dungeon Entrance.",
            "How do I open the large wooden door with the barred panel?");
    zork3_prison_steps(list);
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
