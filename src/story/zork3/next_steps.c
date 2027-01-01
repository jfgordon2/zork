#include "rules.h"
#include "ids.h"
#include "../next_steps.h"

// Zork III's Next steps: each suggestion appears once its puzzle has been
// found and goes away when the story state shows it solved.

// The goals on Zork III's Objectives tracker, in story order.
enum {
    Z3_DARK, Z3_AMULET, Z3_DROPPED, Z3_CLIFF_UP, Z3_CHEST, Z3_SAILOR, Z3_FIGURE, Z3_ENGRAVINGS, Z3_IRON_DOOR,
    Z3_KEY_ROOM, Z3_VISTA, Z3_BOOK, Z3_PUZZLE_EXIT, Z3_JEWELS, Z3_BEAM, Z3_MIRROR, Z3_ENTRANCE, Z3_GEAR, Z3_PARAPET,
    Z3_CELL, Z3_BRONZE, Z3_OBJECTIVES
};
_Static_assert((int)Z3_OBJECTIVES <= (int)OBJECTIVE_MAX, "Zork III has too many objectives");

static const char light_topic[] = "How do I get a light source to the southern end of the lake?";
static const char vista_topic[] = "What is the table with the \"Scenic Vista\" sign for?";
static const char jewels_topic[] = "How do I take the royal jewels?";

// What the Dungeon Master wears and carries, which the player must gather to
// take his place.
static const uint8_t zork3_gear[] = {ZORK3_HOOD,         ZORK3_CLOAK,        ZORK3_GOLDEN_AMULET, ZORK3_GOLDEN_RING,
                                     ZORK3_STRANGE_KEY,  ZORK3_WOODEN_STAFF, ZORK3_ANCIENT_BOOK};
enum { ZORK3_GEAR_COUNT = sizeof zork3_gear };

static unsigned zork3_gear_carried(unsigned player) {
    unsigned count = 0;
    for (unsigned i = 0; i < ZORK3_GEAR_COUNT; i++) count += carried_by(zork3_gear[i], player);
    return count;
}

// The man at the cliff hasn't handed over the staff yet, and still can: the
// chest is on the ledge or with him, and he hasn't left for good.
static bool zork3_staff_to_find(void) {
    unsigned chest = z_parent(ZORK3_CHEST);
    return !z_parent(ZORK3_WOODEN_STAFF) && !z_parent(ZORK3_BROKEN_STAFF) &&
           (chest == ZORK3_CLIFF_LEDGE || chest == ZORK3_CLIFF_TOP_MAN) && !zork3_cliff_man_gone();
}

static const Objective zork3_objective_list[Z3_OBJECTIVES] = {
    [Z3_DARK] = {ZORK3_SOUTH_SHORE, false, "Afraid of the dark?", "Find a way past the darkness south of the lake.",
                 light_topic},
    [Z3_AMULET] = {ZORK3_LAKE_SHORE, false, "Take the plunge", "Search beneath the surface of the lake.",
                   "How can I get the shiny object?"},
    [Z3_DROPPED] = {ZORK3_LAKE, true, "Find what you dropped in the lake", "Find what you dropped in the lake.",
                    light_topic},
    [Z3_CLIFF_UP] = {ZORK3_CLIFF_LEDGE, false, "Cliffhanger", "Find a way up from the Cliff Ledge.",
                     "Can the man at the cliff be trusted?"},
    [Z3_CHEST] = {ZORK3_CLIFF_LEDGE, false, "Get the chest off the ledge",
                  "Find a way to get the chest off the Cliff Ledge.", "How do I open the chest?"},
    [Z3_SAILOR] = {ZORK3_FLATHEAD_OCEAN_181, false, "Ahoy there!",
                   "Watch the Flathead Ocean for a passing ship.", "How do I get to the ship?"},
    [Z3_FIGURE] = {ZORK3_LAND_OF_SHADOW_30, false, "Taking a look under the hood",
                   "Unmask the hooded figure in the Land of Shadow.", "What do I do about the hooded figure?"},
    [Z3_ENGRAVINGS] = {ZORK3_ENGRAVINGS_ROOM, false, "Learn the Engravings Room's secret",
                       "Uncover the secret of the Engravings Room.", "What do I do about the old and wizened man?"},
    [Z3_IRON_DOOR] = {ZORK3_GREAT_DOOR, false, "Good things come to those who wait", "Find a way past the great iron door.",
                      "How can I open the Great Iron Door?"},
    [Z3_KEY_ROOM] = {ZORK3_KEY_ROOM, false, "Key to success",
                     "Find the way on from the Key Room, and don't take too long.",
                     "I'm trapped on the Aqueduct. What do I do?"},
    [Z3_VISTA] = {ZORK3_SCENIC_VISTA, false, "Turn the tables",
                  "Find out what the table at the Scenic Vista does.", vista_topic},
    [Z3_BOOK] = {ZORK3_ROYAL_PUZZLE_ROOM, false, "Find the book in the Royal Puzzle",
                 "Find the book hidden in the Royal Puzzle.",
                 "Is there anything I can do when I'm trapped in the small square room with marble and sandstone walls?"},
    [Z3_PUZZLE_EXIT] = {ZORK3_ROYAL_PUZZLE_ROOM, false, "Think inside the box",
                        "Find your way out of the Royal Puzzle.", "I'm lost in the puzzle. How do I get out?"},
    [Z3_JEWELS] = {ZORK3_JEWEL_PRESENT, false, "The heist",
                   "Recover the treasure stolen from the Jewel Room.", jewels_topic},
    [Z3_BEAM] = {ZORK3_BEAM_ROOM, false, "Deal with the red beam", "Find a way to deal with the red beam of light.",
                 "What do I do about the red beam of light?"},
    [Z3_MIRROR] = {ZORK3_BUTTON_ROOM, false, "Work the mirror's controls", "Check the controls in the Button Room.",
                   "What does the red button do?"},
    [Z3_ENTRANCE] = {ZORK3_DUNGEON_ENTRANCE, false, "Get through the Dungeon Entrance",
                     "Find a way through the door at the Dungeon Entrance.",
                     "How do I open the large wooden door with the barred panel?"},
    [Z3_GEAR] = {0, false, "Dress for the job you want",
                 "Carry everything the old man at the Dungeon Entrance wears and holds.",
                 "What must I do to satisfy the old man at the large door?"},
    [Z3_PARAPET] = {ZORK3_PARAPET, false, "Work the Parapet's dial and button",
                    "Work out the dial and button on the Parapet.", "What are the sundial and button for?"},
    [Z3_CELL] = {ZORK3_PRISON_CELL, false, "Get out of jail free", "Find a way out of the Prison Cell.",
                 "How do I get out of the cell?"},
    [Z3_BRONZE] = {ZORK3_PRISON_CELL_ALT, false, "Open the bronze door",
                   "Find a way to open the bronze door in the Prison Cell.", "How do I unlock the bronze door?"},
};

// Clues the story shows, kept on their objectives' Notes pages in its own words.
static const ObjectiveNote zork3_notes[] = {
    {Z3_PUZZLE_EXIT, true, "Royal Puzzle Entrance, the note", "The Royal Puzzle is dangerous",
     "Warning:\n"
     "    The Royal Puzzle is dangerous and it is possible to become trapped within its confines. Please do not "
     "enter the puzzle after hours when museum personnel are not present.", NULL},
    {Z3_JEWELS, false, "Jewel Room, the bronze plaque", "Presented To The Royal Museum",
     "Crown Jewels\n"
     "Presented To The Royal Museum\n"
     "By His Gracious Lord\n"
     "DIMWIT FLATHEAD\n"
     "Dedicated\n"
     "* 777 GUE *",
     "GUE counts the years of the Great Underground Empire. The museum opened in 777, and the cage went up "
     "around the jewels with it."},
    {Z3_JEWELS, true, "Jewel Room, the plaque", "The plaque explains that this room was to be the home",
     "The plaque explains that this room was to be the home of the Crown Jewels of the Empire. However, following "
     "the unexplained disappearance of a priceless ring during the final stages of construction, Lord Flathead "
     "decided to place the remaining jewels in a safer location. Interestingly, he placed his most prized "
     "possesion, an incredibly gaudy crown, in a locked safe in a volcano specifically hollowed out for that "
     "purpose.", NULL},
    {Z3_PARAPET, true, "The lore book", "The Dungeon and Treasury of Zork.",
     "The book seems to will itself open to a specific page. It shows a picture of eight small rooms located around "
     "a great circle of flame. All are identical save one, which has a bronze door leading to a room bathed in "
     "golden light. A legend beneath the picture says \"The Dungeon and Treasury of Zork.\"", NULL},
};
enum { Z3_NOTES = sizeof zork3_notes / sizeof *zork3_notes };
_Static_assert((unsigned)Z3_NOTES <= (unsigned)OBJECTIVE_NOTE_MAX, "Zork III has too many notes");

static void zork3_objective_detail(unsigned objective, const uint8_t visited[VISITED_BYTES], ObjectiveDetail *detail);
const StoryObjectives zork3_objectives = {zork3_objective_list, Z3_OBJECTIVES,
                                          "Learn the Dungeon Master's purpose", 7, zork3_objective_detail,
                                          zork3_notes, Z3_NOTES, NULL};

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
    static const char *const jewels = jewels_topic;
    unsigned ring = z_parent(ZORK3_GOLDEN_RING);
    unsigned year = z_global(ZORK3_ACTIVE_MUSEUM_YEAR);
    bool hidden = z_global(ZORK3_RING_HIDDEN) != 0;
    // The ring counts once it is in hand back in the player's own time.
    track(list, Z3_JEWELS, seen(list, ZORK3_JEWEL_PRESENT), carried_by(ZORK3_GOLDEN_RING, player) && year == 948);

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
    unsigned repellent = z_parent(ZORK3_GRUE_REPELLENT);
    bool key_room = seen(list, ZORK3_KEY_ROOM);
    // No light survives the lake; the way past the dark starts at the Scenic Vista's table.
    track(list, Z3_VISTA, seen(list, ZORK3_SCENIC_VISTA), repellent != ZORK3_ROOM_8);
    suggest(list, seen(list, ZORK3_SCENIC_VISTA) && repellent == ZORK3_ROOM_8, ZORK3_SCENIC_VISTA,
            "Find out what the table at the Scenic Vista does.", vista_topic);
    // The table can also carry the torch to the Damp Passage, ahead of the dark beyond the lake.
    suggest(list, seen(list, ZORK3_SCENIC_VISTA) && repellent != ZORK3_ROOM_8 &&
        z_parent(ZORK3_TORCH) != ZORK3_DAMP_PASSAGE && !key_room, ZORK3_SCENIC_VISTA,
            "Save, then see where else the Scenic Vista's table leads.", vista_topic);
    track(list, Z3_DARK, seen(list, ZORK3_SOUTH_SHORE), key_room);
    suggest(list, seen(list, ZORK3_SOUTH_SHORE) && !key_room, ZORK3_SOUTH_SHORE,
            "Find a way past the darkness south of the lake.", light_topic);
    track(list, Z3_DROPPED, false, false);
    suggest(list, repellent == ZORK3_UNDERWATER && !key_room, ZORK3_LAKE, "Find what you dropped in the lake.",
            light_topic);
    // An earthquake soon breaks the aqueduct beyond the Key Room's manhole.
    track(list, Z3_KEY_ROOM, key_room, seen(list, ZORK3_AQUEDUCT));
    warn(list, key_room && !seen(list, ZORK3_AQUEDUCT) && !z_global(ZORK3_EARTHQUAKE_DONE), ZORK3_KEY_ROOM,
            "Find the way on from the Key Room, and don't take too long.", "I'm trapped on the Aqueduct. What do I do?");
    // The man at the cliff takes the chest up first and comes back for you.
    track(list, Z3_CLIFF_UP, false, list->room == ZORK3_CLIFF_TOP);
    // He waits only a few turns with the rope.
    bool rope_back = z_global(ZORK3_CLIFF_MAN_HERE);
    (rope_back ? warn : suggest)(
        list, z_parent(ZORK3_CHEST) == ZORK3_CLIFF_TOP_MAN && list->room == ZORK3_CLIFF_LEDGE, ZORK3_CLIFF_LEDGE,
            rope_back ? "Grab the rope before the man leaves." : "Find a way up from the Cliff Ledge.", "Can the man at the cliff be trusted?");
    // The Viking ship passes once, a while after the player arrives, and is in sight only briefly.
    // The sailor's gift is the vial.
    track(list, Z3_SAILOR, seen(list, ZORK3_FLATHEAD_OCEAN_181), z_parent(ZORK3_VIAL) != 0);
    suggest(list, list->room == ZORK3_FLATHEAD_OCEAN_181 && z_attr(ZORK3_VIKING_SHIP, ZORK3_ATTR_INVISIBLE) &&
        !z_global(ZORK3_SAILOR_DONE) && !z_parent(ZORK3_VIAL), ZORK3_FLATHEAD_OCEAN_181,
            "Watch the Flathead Ocean for a passing ship.", "How do I get to the ship?");
    warn(list, list->room == ZORK3_FLATHEAD_OCEAN_181 && !z_attr(ZORK3_VIKING_SHIP, ZORK3_ATTR_INVISIBLE) &&
        !z_parent(ZORK3_VIAL), ZORK3_FLATHEAD_OCEAN_181,
            "Get the sailor's attention before his ship sails away.", "How do I get to the ship?");
}

void zork3_next_steps(NextStepList *list, unsigned player) {
    bool mirror_reached = seen(list, ZORK3_MIRROR_INTERIOR);
    bool amulet = z_parent(ZORK3_GOLDEN_AMULET) != 0;
    track(list, Z3_AMULET, seen(list, ZORK3_LAKE_SHORE), amulet);
    suggest(list, seen(list, ZORK3_LAKE_SHORE) && !amulet, ZORK3_LAKE_SHORE,
            "Search beneath the surface of the lake.", "How can I get the shiny object?");
    bool chest_on_ledge = z_parent(ZORK3_CHEST) == ZORK3_CLIFF_LEDGE;
    track(list, Z3_CHEST, seen(list, ZORK3_CLIFF_LEDGE), !chest_on_ledge);
    suggest(list, seen(list, ZORK3_CLIFF_LEDGE) && chest_on_ledge, ZORK3_CLIFF_LEDGE,
            "Find a way to get the chest off the Cliff Ledge.", "How do I open the chest?");
    // The iron door never opens; the earthquake opens a cleft beside it.
    bool museum = seen(list, ZORK3_MUSEUM_ENTRANCE_PRESENT);
    track(list, Z3_IRON_DOOR, seen(list, ZORK3_GREAT_DOOR), museum);
    suggest(list, seen(list, ZORK3_GREAT_DOOR) && !museum, ZORK3_GREAT_DOOR,
            "Find a way past the great iron door.", "How can I open the Great Iron Door?");
    zork3_time_machine_steps(list, player);
    zork3_hidden_goals(list);
    unsigned book = z_parent(ZORK3_ANCIENT_BOOK);
    track(list, Z3_BOOK, seen(list, ZORK3_ROYAL_PUZZLE_ROOM), book && book != ZORK3_ROYAL_PUZZLE_ROOM);
    suggest(list, seen(list, ZORK3_ROYAL_PUZZLE_ROOM) && (!book || book == ZORK3_ROYAL_PUZZLE_ROOM),
            ZORK3_ROYAL_PUZZLE_ROOM, "Find the book hidden in the Royal Puzzle.",
            "Is there anything I can do when I'm trapped in the small square room with marble and sandstone walls?");
    track(list, Z3_PUZZLE_EXIT, false, list->room != ZORK3_ROYAL_PUZZLE_ROOM);
    suggest(list, book == player && list->room == ZORK3_ROYAL_PUZZLE_ROOM, ZORK3_ROYAL_PUZZLE_ROOM,
            "Find your way out of the Royal Puzzle.", "I'm lost in the puzzle. How do I get out?");
    unsigned cloak = z_parent(ZORK3_CLOAK);
    track(list, Z3_FIGURE, seen(list, ZORK3_LAND_OF_SHADOW_30), cloak != ZORK3_HOODED_FIGURE);
    suggest(list, seen(list, ZORK3_LAND_OF_SHADOW_30) && cloak == ZORK3_HOODED_FIGURE, ZORK3_LAND_OF_SHADOW_30,
            "Unmask the hooded figure in the Land of Shadow.", "What do I do about the hooded figure?");
    suggest(list, cloak == ZORK3_LAND_OF_SHADOW_30, ZORK3_LAND_OF_SHADOW_30, NULL, "What is the cloak for?");
    bool engravings_open = z_attr(ZORK3_ENGRAVINGS_SECRET_DOOR, ATTR_OPEN);
    track(list, Z3_ENGRAVINGS, seen(list, ZORK3_ENGRAVINGS_ROOM), engravings_open);
    suggest(list, seen(list, ZORK3_ENGRAVINGS_ROOM) && !engravings_open, ZORK3_ENGRAVINGS_ROOM,
            "Uncover the secret of the Engravings Room.", "What do I do about the old and wizened man?");
    // The beam is broken while the sword lies in it, and for good once the mirror is reached.
    bool sword_in_beam = z_parent(ZORK3_SWORD) == ZORK3_BEAM_ROOM;
    track(list, Z3_BEAM, seen(list, ZORK3_BEAM_ROOM), mirror_reached || sword_in_beam);
    suggest(list, !mirror_reached && seen(list, ZORK3_BEAM_ROOM) && z_parent(ZORK3_SWORD) == player, ZORK3_BEAM_ROOM,
            "Bring the sword to the Beam Room.", "What do I do about the red beam of light?");
    track(list, Z3_MIRROR, seen(list, ZORK3_BUTTON_ROOM) || mirror_reached, seen(list, ZORK3_DUNGEON_ENTRANCE));
    suggest(list, !mirror_reached && seen(list, ZORK3_BUTTON_ROOM) && sword_in_beam && !zork3_mirror_panel_open(),
            ZORK3_BUTTON_ROOM, "Check the controls in the Button Room.", "What does the red button do?");
    suggest(list, mirror_reached && !seen(list, ZORK3_DUNGEON_ENTRANCE), ZORK3_MIRROR_INTERIOR,
            "Work the controls to move the mirror.", "What is the significance of the different colored walls?");
    track(list, Z3_ENTRANCE, seen(list, ZORK3_DUNGEON_ENTRANCE), seen(list, ZORK3_NARROW_CORRIDOR));
    suggest(list, seen(list, ZORK3_DUNGEON_ENTRANCE) && !seen(list, ZORK3_NARROW_CORRIDOR), ZORK3_DUNGEON_ENTRANCE,
            "Find a way through the door at the Dungeon Entrance.",
            "How do I open the large wooden door with the barred panel?");
    // The old man at the Dungeon Entrance is the first plain sight of what
    // the Dungeon Master wears and holds.
    unsigned gear = zork3_gear_carried(player);
    track(list, Z3_GEAR, seen(list, ZORK3_DUNGEON_ENTRANCE), gear == ZORK3_GEAR_COUNT);
    // Every other piece has a goal of its own; the staff comes only from the
    // man at the cliff, who hands it over once he has the chest.
    suggest(list, seen(list, ZORK3_DUNGEON_ENTRANCE) && zork3_staff_to_find(), 0,
            "Find a wooden staff like the one the old man leans on.", "Where can I find the wooden staff?");
    suggest(list, seen(list, ZORK3_DUNGEON_ENTRANCE) && gear < ZORK3_GEAR_COUNT, 0,
            "Carry everything the old man at the Dungeon Entrance wears and holds.",
            "What must I do to satisfy the old man at the large door?");
    // Cell 4 is the one that leads on; once it is up, the way on is through the cell door.
    track(list, Z3_PARAPET, seen(list, ZORK3_PARAPET), seen(list, ZORK3_PRISON_CELL));
    suggest(list, seen(list, ZORK3_PARAPET) && !seen(list, ZORK3_PRISON_CELL) && z_global(ZORK3_ACTIVE_CELL) != 4,
            ZORK3_PARAPET,
            "Work out the dial and button on the Parapet.", "What are the sundial and button for?");
    track(list, Z3_CELL, seen(list, ZORK3_PRISON_CELL), seen(list, ZORK3_PRISON_CELL_ALT));
    suggest(list, seen(list, ZORK3_PRISON_CELL) && !seen(list, ZORK3_PRISON_CELL_ALT), ZORK3_PRISON_CELL,
            "Find a way out of the Prison Cell.", "How do I get out of the cell?");
    bool bronze_open = z_attr(ZORK3_BRONZE_DOOR, ATTR_OPEN);
    track(list, Z3_BRONZE, seen(list, ZORK3_PRISON_CELL_ALT), bronze_open);
    suggest(list, seen(list, ZORK3_PRISON_CELL_ALT) && z_parent(ZORK3_STRANGE_KEY) == player && !bronze_open,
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
    {ZORK3_MIRROR_INTERIOR, {"The arrow on the T-bar shows which way the mahogany panel faces. "
        "Pushing that panel moves the box.",
        "Lift the short pole to turn the box with the painted panels. Lower it into the channel "
        "before pushing the mahogany panel.",
        "Lift the short pole and push the red panel twice, so the arrow points north. Lower the pole "
        "and push the mahogany panel three times. Then lift it, push red four times, lower it and "
        "push the pine panel."}},
    {ZORK3_ROYAL_PUZZLE_ROOM, {"Look to survey the square around you.",
        "Sandstone walls can slide. Marble walls stay put.",
        "At the starting square, push the east wall, then use Paths to move south."}},
};

const StoryHints zork3_hints = {zork3_room_hints, sizeof(zork3_room_hints) / sizeof(zork3_room_hints[0])};

// The mirror's trip: step inside, move it north past the guardians, and leave it
// at the Dungeon Entrance. Each shows only once done.
static void zork3_objective_detail(unsigned objective, const uint8_t visited[VISITED_BYTES], ObjectiveDetail *detail) {
    if (objective == Z3_GEAR) {
        detail->counted = zork3_gear_carried(ZORK3_PLAYER);
        detail->total = ZORK3_GEAR_COUNT;
        return;
    }
    if (objective != Z3_MIRROR) return;
    objective_part(detail, "Step inside the mirror", false, visited_has(visited, ZORK3_MIRROR_INTERIOR));
    objective_part(detail, "Move it past the guardians", false,
                   z_global(ZORK3_MIRROR_HALLWAY) == ZORK3_GUARDIANS_NORTH ||
                       visited_has(visited, ZORK3_DUNGEON_ENTRANCE));
    objective_part(detail, "Get out at the Dungeon Entrance", false, visited_has(visited, ZORK3_DUNGEON_ENTRANCE));
}
