#include "travel_rules.h"

#include <stddef.h>

#include "chapter.h"
#include "story/attributes.h"
#include "story/zork1/ids.h"
#include "story/zork2/ids.h"
#include "story/zork3/ids.h"
#include "visual_state.h"
#include "zmachine.h"

unsigned shore_swim_direction(unsigned chapter, unsigned room) {
    if (chapter == 2) {
        if (room == ZORK3_SOUTH_SHORE) return 0; // North
        if (room == ZORK3_WEST_SHORE) return 1;  // East
    }
    return GRAPH_DIR_OTHER;
}

// The story only ever answers these with a refusal message. The lake shores in
// Zork III look the same, but Paths swims from them.
bool always_refused(unsigned chapter, unsigned room, unsigned direction) {
    const uint8_t *exit;
    return z_property(room, path_properties[direction], &exit) == EXIT_REFUSED &&
           direction != shore_swim_direction(chapter, room);
}

// Refusals worth reading: a joke, a clue, or a piece of the story. Paths keeps these.
bool refusal_worth_reading(unsigned chapter, unsigned room, unsigned direction) {
    static const struct { uint8_t chapter, room, direction; } kept[] = {
        {0, ZORK1_TORCH_ROOM, 8},          // Torch Room: the rope is out of reach.
        {0, ZORK1_DAMP_CAVE, 2},           // Damp Cave: too narrow for most insects.
        {0, ZORK1_CELLAR, 3},              // Cellar: the ramp.
        {0, ZORK1_FALLS, 9},               // Aragain Falls: a long way down.
        {0, ZORK1_WEST_OF_HOUSE, 1},       // West of House: the boarded door.
        {0, ZORK1_FOREST_87, 3},           // Forest: needs a machete.
        {0, ZORK1_CHASM, 9},               // Chasm: are you out of your mind?
        {0, ZORK1_FRIGID_RIVER_174, 3},    // Frigid River: steering off the rocks.
        {0, ZORK1_SHAFT_ROOM, 9},          // Shaft Room: you wouldn't fit.
        {0, ZORK1_EAST_OF_CHASM, 9},       // East of Chasm: the infernal regions.
        {1, ZORK2_INSIDE_THE_BARROW, 11},  // Inside the Barrow: the door shut behind you.
        {1, ZORK2_NARROW_TUNNEL, 9},       // Narrow Tunnel: nearly a fatal fall.
        {1, ZORK2_TEA_ROOM, 1},            // Tea Room: the mouse hole.
        {1, ZORK2_DEPOSITORY, 0},          // Safety Depository: the curtain of light.
        {1, ZORK2_DEEP_FORD, 1},           // Deep Ford: nearly drowning.
        {1, ZORK2_DEEP_FORD, 3},           // Deep Ford: a drier route.
        {2, ZORK3_MUSEUM_ENTRANCE, 3},     // Museum Entrance, 776: the guards locked the door.
        {2, ZORK3_PARAPET, 0},             // Parapet: the fire pit.
        {2, ZORK3_MUSEUM_ENTRANCE_ALT, 3}, // Museum Entrance, 947: the door is rusted shut.
        {2, ZORK3_FLATHEAD_OCEAN_181, 3},  // Flathead Ocean: you wouldn't last a minute.
        {2, ZORK3_ROOM_8, 1},              // Room 8: a fierce wind.
        {2, ZORK3_AQUEDUCT, 8},            // Aqueduct: no way back up the manhole.
        {2, ZORK3_ENDLESS_STAIR, 8},       // Endless Stair: the stairs are endless.
        {2, ZORK3_CLIFF_LEDGE, 8},         // Cliff Ledge: no climbing back up the rope.
    };
    for (unsigned i = 0; i < sizeof(kept) / sizeof(*kept); i++)
        if (kept[i].chapter == chapter && kept[i].room == room && kept[i].direction == direction) return true;
    return false;
}

bool stream_boat_instruction(unsigned chapter, unsigned room, unsigned direction) {
    return chapter == 0 && room == ZORK1_STREAM && direction == 9;
}

const MuseumEra museum_eras[MUSEUM_ERA_COUNT] = {
    {776, ZORK3_MUSEUM_ENTRANCE, ZORK3_TECHNOLOGY_PAST, ZORK3_JEWEL_PAST, 0, 0},
    {947, ZORK3_MUSEUM_ENTRANCE_ALT, ZORK3_TECHNOLOGY_947, ZORK3_JEWEL_947,
     ZORK3_PUZZLE_ENTRANCE, ZORK3_SIDE_ROOM},
    {948, ZORK3_MUSEUM_ENTRANCE_PRESENT, ZORK3_TECHNOLOGY_PRESENT, ZORK3_JEWEL_PRESENT,
     ZORK3_PUZZLE_ENTRANCE_ALT, ZORK3_SIDE_ROOM_ALT},
};

bool carousel_room(unsigned chapter, unsigned room) { return chapter == 1 && room == ZORK2_CAROUSEL; }

bool carousel_stopped(unsigned chapter) {
    return chapter == 1 && z_global(ZORK2_CAROUSEL_STOPPED); // The Machine Room's field switch.
}

unsigned fixed_exit_destination(unsigned room, unsigned direction) {
    const uint8_t *exit;
    return z_property(room, path_properties[direction], &exit) == 1 ? exit[0] : 0;
}

static bool bat_protected(void) {
    return z_parent(ZORK1_GARLIC) == chapters[0].player;
}

static bool frigid_river(unsigned room) {
    return room == ZORK1_FRIGID_RIVER_37 || room == ZORK1_FRIGID_RIVER_174 || room == ZORK1_FRIGID_RIVER_45 ||
        room == ZORK1_FRIGID_RIVER_182 || room == ZORK1_FRIGID_RIVER_53;
}

bool river_drift(unsigned chapter, unsigned from, unsigned to) {
    return chapter == 0 && frigid_river(from) && frigid_river(to) &&
           fixed_exit_destination(from, 9) == to;
}

bool requires_boat(unsigned chapter, unsigned from, unsigned to) {
    return chapter == 0 && to && (frigid_river(from) || frigid_river(to) ||
        (from == ZORK1_RESERVOIR && to == ZORK1_STREAM) ||
        ((from == ZORK1_RESERVOIR || to == ZORK1_RESERVOIR) && !z_global(ZORK1_RESERVOIR_DRAINED)));
}

bool boat_occupied_at(unsigned room) {
    return z_parent(chapters[0].player) == ZORK1_MAGIC_BOAT && z_parent(ZORK1_MAGIC_BOAT) == room;
}

static unsigned reservoir_shore_destination(unsigned room, unsigned direction) {
    if (room == ZORK1_RESERVOIR_SOUTH && direction == 0) return ZORK1_RESERVOIR;
    if (room == ZORK1_RESERVOIR_NORTH && direction == 2) return ZORK1_RESERVOIR;
    if (room == ZORK1_RESERVOIR) {
        if (direction == 0) return ZORK1_RESERVOIR_NORTH;
        if (direction == 2) return ZORK1_RESERVOIR_SOUTH;
    }
    return 0;
}

bool trapdoor_open(void) {
    return z_attr(ZORK1_TRAP_DOOR, ATTR_OPEN) && !z_attr(ZORK1_TRAP_DOOR, ZORK1_ATTR_INVISIBLE);
}

unsigned trapdoor_direction(unsigned chapter, unsigned from, unsigned to) {
    if (chapter == 0) {
        if (from == ZORK1_LIVING_ROOM && to == ZORK1_CELLAR) return 9;
        if (from == ZORK1_CELLAR && to == ZORK1_LIVING_ROOM) return 8;
    }
    return GRAPH_DIR_OTHER;
}

unsigned rainbow_exit(unsigned room, unsigned direction) {
    if (room == ZORK1_FALLS && (direction == 3 || direction == 8)) return ZORK1_RAINBOW;
    if (room == ZORK1_RAINBOW_END && (direction == 1 || direction == 4 || direction == 8))
        return ZORK1_RAINBOW;
    if (room == ZORK1_RAINBOW && (direction == 1 || direction == 3))
        return fixed_exit_destination(room, direction);
    return 0;
}

static unsigned guardian_passage_destination(unsigned room, unsigned direction) {
    bool north = direction == 0 || direction == 4 || direction == 7;
    bool south = direction == 2 || direction == 5 || direction == 6;
    if (north && room == ZORK3_GUARDIANS_SOUTH) return ZORK3_GUARDIANS_HALL;
    if (south && room == ZORK3_GUARDIANS_NORTH) return ZORK3_GUARDIANS_HALL;
    if (room == ZORK3_GUARDIANS_HALL) {
        if (north) return ZORK3_GUARDIANS_NORTH;
        if (south) return ZORK3_GUARDIANS_SOUTH;
    }
    if (fixed_exit_destination(room, direction) == ZORK3_GUARDIANS_HALL)
        return ZORK3_GUARDIANS_HALL;
    return 0;
}

static unsigned protected_guardian_destination(unsigned room, unsigned direction) {
    unsigned destination = guardian_passage_destination(room, direction);
    if (!destination) return 0;
    unsigned turns = z_guardian_protection_turns_remaining();
    unsigned current = z_global(Z_GLOBAL_LOCATION);
    if (room == current && turns) return destination;
    // A two-step crossing must enter the middle room immediately. Replan
    // after every turn instead of spending today's protection on a future leg.
    if (turns >= 2 && room == ZORK3_GUARDIANS_HALL &&
        (current == ZORK3_GUARDIANS_SOUTH || current == ZORK3_GUARDIANS_NORTH))
        return destination;
    return 0;
}

static unsigned museum_door_destination(unsigned room, unsigned direction) {
    unsigned active_year = z_global(ZORK3_ACTIVE_MUSEUM_YEAR);
    for (unsigned i = 0; i < sizeof(museum_eras) / sizeof(*museum_eras); i++) {
        if (museum_eras[i].year != active_year) continue;
        unsigned entrance = museum_eras[i].entrance;
        unsigned technology = museum_eras[i].technology;
        unsigned jewel = museum_eras[i].jewel;
        if ((room == entrance && direction == 0) ||
            (room == technology && (direction == 2 || direction == 11)))
            return z_attr(ZORK3_WOODEN_DOOR_82, ATTR_OPEN) ? (room == entrance ? technology : entrance) : 0;
        if ((room == entrance && direction == 1) ||
            (room == jewel && (direction == 3 || direction == 11)))
            return z_attr(ZORK3_STONE_DOOR, ATTR_OPEN) ? (room == entrance ? jewel : entrance) : 0;
        break;
    }
    return 0;
}

static unsigned squeeze_destination(unsigned room, unsigned direction) {
    if (room == ZORK1_DRAFTY_ROOM && (direction == 1 || direction == 11)) return ZORK1_TIMBER_ROOM;
    if (room == ZORK1_TIMBER_ROOM && direction == 3) return ZORK1_DRAFTY_ROOM;
    return 0;
}

bool player_carries_through_containers(unsigned chapter, unsigned object) {
    for (unsigned depth = 0, parent = z_parent(object); parent && depth < TARGET_LIMIT;
         depth++, parent = z_parent(parent))
        if (parent == chapters[chapter].player) return true;
    return false;
}

static bool bank_alarm_blocks_exit(unsigned chapter) {
    return player_carries_through_containers(chapter, ZORK2_BANK_BILLS) ||
           player_carries_through_containers(chapter, ZORK2_BANK_PORTRAIT);
}

bool bank_teller_connection(unsigned chapter, unsigned from, unsigned to) {
    if (chapter != 1 || (from != ZORK2_DEPOSITORY && to != ZORK2_DEPOSITORY)) return false;
    unsigned teller = from == ZORK2_DEPOSITORY ? to : from;
    return teller == ZORK2_EAST_TELLER || teller == ZORK2_WEST_TELLER;
}

static unsigned white_cliffs_footpath_destination(unsigned room, unsigned direction) {
    if (room == ZORK1_WHITE_CLIFFS_BEACH) {
        if (direction == 2) return ZORK1_WHITE_CLIFFS_SHORE;
        if (direction == 3) return ZORK1_DAMP_CAVE;
    }
    if (room == ZORK1_WHITE_CLIFFS_SHORE && direction == 0) return ZORK1_WHITE_CLIFFS_BEACH;
    return 0;
}

static const char *white_cliffs_footpath_restriction(unsigned room) {
    if (boat_occupied_at(room)) return "Leave boat";
    // The story checks whether the player is carrying the inflated boat.
    if (z_parent(ZORK1_MAGIC_BOAT) == chapters[0].player) return "Too bulky";
    return NULL;
}

bool dome_descent(unsigned chapter, unsigned room, unsigned direction) {
    return chapter == 0 && room == ZORK1_DOME_ROOM && direction == 9;
}

bool altar_descent(unsigned chapter, unsigned room, unsigned direction) {
    return chapter == 0 && room == ZORK1_ALTAR && direction == 9;
}

const char *path_restriction(unsigned chapter, unsigned room, unsigned direction, unsigned fixed) {
    if (chapter == 0) {
        if (dome_descent(chapter, room, direction) && !z_global(ZORK1_DOME_ROPE_TIED))
            return dome_rope_available(chapter) ? "Tie rope" : "Need rope";
        if (altar_descent(chapter, room, direction) && z_parent(ZORK1_COFFIN) == chapters[0].player)
            return "Drop coffin";
        if (white_cliffs_footpath_destination(room, direction))
            return white_cliffs_footpath_restriction(room);
        if (squeeze_destination(room, direction) && !story_drafty_squeeze_fits()) return "Too bulky";
        if (room == ZORK1_DAM_BASE && fixed == ZORK1_DAM && boat_occupied_at(room))
            return "Leave boat";
        if (room == ZORK1_RESERVOIR && fixed == ZORK1_STREAM) {
            if (!boat_occupied_at(room)) return "Need boat";
            if (direction == 8) return "Use West";
        }
    } else if (chapter == 1) {
        if ((room == ZORK2_WIDE_LEDGE && direction == 2) ||
            (room == ZORK2_DUSTY_ROOM && direction == 0)) {
            if (z_attr(ZORK2_DUSTY_ROOM, ZORK2_ATTR_ROOM_COLLAPSED) ||
                z_attr(ZORK2_WIDE_LEDGE, ZORK2_ATTR_ROOM_COLLAPSED))
                return "Debris";
            if (room == ZORK2_WIDE_LEDGE && z_dusty_room_collapse_turns_remaining() == 1)
                return "Collapse due";
        }
        if (room == ZORK2_DEPOSITORY && (direction == 1 || direction == 3) &&
            bank_alarm_blocks_exit(chapter)) return "Bank alarm";
        if (room == ZORK2_STONE_BRIDGE && direction == 0 && z_parent(ZORK2_DRAGON) == room)
            return "Dragon";
        if (room == ZORK2_AQUARIUM_ROOM && direction == 10) return "Dangerous";
    } else if (chapter == 2) {
        if (room == ZORK3_UNDERWATER && direction == 8 && z_lake_roc_pending()) return "Dangerous";
        if ((fixed == ZORK3_GUARDIANS_HALL || room == ZORK3_GUARDIANS_HALL ||
             room == ZORK3_GUARDIANS_SOUTH || room == ZORK3_GUARDIANS_NORTH) &&
            guardian_passage_destination(room, direction) && !protected_guardian_destination(room, direction))
            return "Guardians";
        if (z_parent(ZORK3_HOODED_FIGURE) == room &&
            z_global(ZORK3_HOOD_BLOCKED_PROPERTY) == path_properties[direction])
            return "Blocked";
    }
    return NULL;
}

unsigned zork1_maze_descent(unsigned chapter, unsigned room, unsigned direction) {
    if (chapter != 0 || direction != 9) return 0;
    // Release 119's MAZE-DIODES routine has four fixed, one-way descents.
    switch (room) {
        case ZORK1_MAZE_19: return ZORK1_MAZE_193;
        case ZORK1_MAZE_42: return ZORK1_MAZE_218;
        case ZORK1_MAZE_81: return ZORK1_MAZE_152;
        case ZORK1_MAZE_158: return ZORK1_DEAD_END_147;
        default: return 0;
    }
}

unsigned stateful_passage_destination(unsigned chapter, unsigned room, unsigned direction) {
    if (direction >= GRAPH_DIR_OTHER) return 0;
    if (chapter == 0) {
        if (dome_descent(chapter, room, direction) && z_global(ZORK1_DOME_ROPE_TIED))
            return ZORK1_TORCH_ROOM;
        // The altar routine checks the coffin's parent on every command.
        if (altar_descent(chapter, room, direction) && z_parent(ZORK1_COFFIN) != chapters[0].player)
            return ZORK1_CAVE_BELOW_ALTAR;
        unsigned descent = zork1_maze_descent(chapter, room, direction);
        if (descent) return descent;
        unsigned cliff = white_cliffs_footpath_destination(room, direction);
        if (cliff) return white_cliffs_footpath_restriction(room) ? 0 : cliff;
        unsigned squeeze = squeeze_destination(room, direction);
        if (squeeze && story_drafty_squeeze_fits()) return squeeze;
        if (((room == ZORK1_GRATING_CLEARING && direction == 9) ||
             (room == ZORK1_GRATING_ROOM && direction == 8)) &&
            !z_attr(ZORK1_GRATING, ZORK1_ATTR_INVISIBLE) && z_attr(ZORK1_GRATING, ATTR_OPEN))
            return room == ZORK1_GRATING_CLEARING ? ZORK1_GRATING_ROOM : ZORK1_GRATING_CLEARING;
        if (room == ZORK1_LIVING_ROOM && direction == 9 && trapdoor_open()) return ZORK1_CELLAR;
        if (room == ZORK1_CELLAR && direction == 8 && trapdoor_open()) return ZORK1_LIVING_ROOM;
        if (room == ZORK1_HADES_GATE && (direction == 2 || direction == 10) &&
            z_global(ZORK1_HADES_CLEARED))
            return ZORK1_LAND_OF_THE_DEAD;
        if (room == ZORK1_TROLL_ROOM && z_global(ZORK1_TROLL_PASSAGE_CLEAR)) {
            if (direction == 1) return ZORK1_EAST_WEST_PASSAGE;
            if (direction == 3) return ZORK1_MAZE_ENTRANCE;
        }
        unsigned shore = reservoir_shore_destination(room, direction);
        if (shore && z_global(ZORK1_RESERVOIR_DRAINED)) return shore;
        unsigned rainbow = rainbow_exit(room, direction);
        if (rainbow && z_global(ZORK1_RAINBOW_SOLID)) return rainbow; // The sceptre can toggle solidity.
        unsigned fixed = fixed_exit_destination(room, direction);
        // The Dome Room pulls ghosts over the railing on entry.
        if (fixed == ZORK1_DOME_ROOM && z_zork1_player_is_ghost()) return ZORK1_TORCH_ROOM;
        if (room == ZORK1_DAM_BASE && fixed == ZORK1_DAM && !boat_occupied_at(room))
            return fixed;
        if (room == ZORK1_RESERVOIR && fixed == ZORK1_STREAM)
            return direction == 3 && boat_occupied_at(room) ? fixed : 0;
        if (requires_boat(chapter, room, fixed) && !(direction == 9 && frigid_river(room)) &&
            boat_occupied_at(room))
            return fixed;
        if (room == ZORK1_BEHIND_HOUSE && direction == 10 && z_attr(ZORK1_KITCHEN_WINDOW, ATTR_OPEN))
            return ZORK1_KITCHEN;
        if (room == ZORK1_KITCHEN && direction == 11 && z_attr(ZORK1_KITCHEN_WINDOW, ATTR_OPEN))
            return ZORK1_BEHIND_HOUSE;
        if (room == ZORK1_CYCLOPS_ROOM && direction == 8 && z_global(ZORK1_CYCLOPS_PASSABLE))
            return ZORK1_TREASURE_ROOM;
        if (((room == ZORK1_CYCLOPS_ROOM && direction == 1) ||
             (room == ZORK1_LIVING_ROOM && direction == 3)) && z_global(ZORK1_CYCLOPS_FLED))
            return ZORK1_STRANGE_PASSAGE;
        if (fixed == ZORK1_BAT_ROOM && bat_protected())
            return ZORK1_BAT_ROOM;
    } else if (chapter == 1) {
        if (room == ZORK2_NARROW_LEDGE && direction == 3 && zork2_volcano_escape_open())
            return ZORK2_VOLCANO_BOTTOM;
        if (room == ZORK2_DEPOSITORY && (direction == 1 || direction == 3) &&
            !bank_alarm_blocks_exit(chapter))
            return direction == 1 ? ZORK2_EAST_TELLER : ZORK2_WEST_TELLER;
        if ((room == ZORK2_EAST_TELLER && direction == 1) ||
            (room == ZORK2_WEST_TELLER && direction == 3))
            return ZORK2_DEPOSITORY;
        if (room == ZORK2_LOW_ROOM && !carousel_stopped(chapter)) {
            if (direction == 1) return ZORK2_MACHINE_ROOM;
            if (direction == 5 || direction == 11) return ZORK2_TEA_ROOM;
        }
        if (room == ZORK2_GUARDED_ROOM && (direction == 2 || direction == 10) &&
            z_attr(ZORK2_COBWEB_DOOR, ATTR_OPEN))
            return ZORK2_WORKSHOP;
        if (room == ZORK2_WORKSHOP && (direction == 0 || direction == 11) &&
            z_attr(ZORK2_COBWEB_DOOR, ATTR_OPEN))
            return ZORK2_GUARDED_ROOM;
        if (room == ZORK2_CERBERUS_ROOM && (direction == 1 || direction == 10) &&
            z_global(ZORK2_CERBERUS_COLLARED))
            return ZORK2_CRYPT_ANTEROOM;
        if (z_global(ZORK2_MENHIR_POSITION)) {
            if (room == ZORK2_MENHIR_ROOM && direction == 6) return ZORK2_KENNEL;
            if (room == ZORK2_KENNEL && (direction == 4 || direction == 11)) return ZORK2_MENHIR_ROOM;
        }
        if (room == ZORK2_ANGLED_ENTRY && direction == 9 && z_global(ZORK2_DIAMOND_SOLVED))
            return ZORK2_CERBERUS_ROOM;
        if (z_global(ZORK2_MARBLE_SHORTCUT_OPEN)) {
            if (room == ZORK2_MARBLE_HALL && direction == 1) return ZORK2_PATH_NEAR_STREAM;
            if (room == ZORK2_PATH_NEAR_STREAM && direction == 3) return ZORK2_MARBLE_HALL;
        }
        if (room == ZORK2_RIDDLE_ROOM && direction == 1 && z_attr(ZORK2_RIDDLE_DOOR, ATTR_OPEN))
            return ZORK2_PEARL_ROOM;
        if (room == ZORK2_ICE_ROOM && direction == 3 && z_global(ZORK2_GLACIER_MELTED))
            return ZORK2_LAVA_ROOM;
        if (z_attr(ZORK2_CRYPT_DOOR, ATTR_OPEN)) {
            if (room == ZORK2_CRYPT_ANTEROOM && (direction == 2 || direction == 10))
                return ZORK2_CRYPT;
            if (room == ZORK2_CRYPT && direction == 0) return ZORK2_CRYPT_ANTEROOM;
        }
        if (room == ZORK2_TINY_ROOM && direction == 10 && z_attr(ZORK2_OAK_DOOR, ATTR_OPEN)) return ZORK2_DREARY_ROOM;
        if (room == ZORK2_DREARY_ROOM && direction == 11 && z_attr(ZORK2_OAK_DOOR, ATTR_OPEN)) return ZORK2_TINY_ROOM;
        if (carousel_room(chapter, room) && carousel_stopped(chapter) && direction < 8)
            return fixed_exit_destination(room, direction);
    } else if (chapter == 2) {
        unsigned guarded = protected_guardian_destination(room, direction);
        if (guarded) return guarded;
        if (room == ZORK3_DUNGEON_ENTRANCE && direction == 2)
            return ZORK3_GUARDIANS_NORTH;
        if (z_global(ZORK3_AQUEDUCT_LINK_OPEN)) {
            if (room == ZORK3_HIGH_ARCH && direction == 0) return ZORK3_WATER_SLIDE;
            if (room == ZORK3_WATER_SLIDE && direction == 2) return ZORK3_HIGH_ARCH;
        }
        if (z_attr(ZORK3_ENGRAVINGS_SECRET_DOOR, ATTR_OPEN)) {
            if (room == ZORK3_BUTTON_ROOM && (direction == 8 || direction == 2))
                return ZORK3_ENGRAVINGS_ROOM;
            if (room == ZORK3_ENGRAVINGS_ROOM && (direction == 9 || direction == 0))
                return ZORK3_BUTTON_ROOM;
        }
        if (room == ZORK3_CLIFF_TOP && direction == 9 && story_cliff_rope_lowered())
            return ZORK3_CLIFF_LEDGE;
        if (zork3_great_door_cleft_open()) {
            if (room == ZORK3_GREAT_DOOR && direction == 1) return ZORK3_MUSEUM_ENTRANCE_PRESENT;
            if (room == ZORK3_MUSEUM_ENTRANCE_PRESENT && direction == 3) return ZORK3_GREAT_DOOR;
        }
        if (z_attr(ZORK3_CELL_DOOR, ATTR_OPEN)) {
            if (room == ZORK3_NORTH_CORRIDOR && direction == 2) return ZORK3_PRISON_CELL;
            if (room == ZORK3_PRISON_CELL && (direction == 0 || direction == 11))
                return ZORK3_NORTH_CORRIDOR;
        }
        // The story keeps the encounter room after clearing the blocked exit.
        if (room == z_global(ZORK3_HOOD_ENCOUNTER_ROOM) && !z_global(ZORK3_HOOD_BLOCKED_PROPERTY))
            return fixed_exit_destination(room, direction);
        return museum_door_destination(room, direction);
    }
    return 0;
}

bool movable_container(unsigned chapter, unsigned container) {
    return (chapter == 1 && (container == ZORK2_BUCKET || container == ZORK2_BALLOON)) ||
           (chapter == 2 && (container == ZORK3_GOLD_MACHINE || container == ZORK3_MACHINE_SEAT));
}

bool balloon_flight_room(unsigned room) {
    return room == ZORK2_VOLCANO_CORE || room == ZORK2_VOLCANO_BY_VIEWING_LEDGE ||
        room == ZORK2_VOLCANO_NEAR_SMALL_LEDGE || room == ZORK2_VOLCANO_NEAR_WIDE_LEDGE;
}

bool mirror_interior(unsigned chapter, unsigned room) { return chapter == 2 && room == ZORK3_MIRROR_INTERIOR; }

bool zork1_mirror_crossing(unsigned chapter, unsigned from, unsigned to) {
    return chapter == 0 &&
           ((from == ZORK1_MIRROR_NORTH && to == ZORK1_MIRROR_SOUTH) ||
            (from == ZORK1_MIRROR_SOUTH && to == ZORK1_MIRROR_NORTH));
}

bool cage_transfer(unsigned chapter, unsigned from, unsigned to) {
    return chapter == 1 &&
           ((from == ZORK2_DINGY_CLOSET && to == ZORK2_GAS_CAGE) ||
            (from == ZORK2_GAS_CAGE && to == ZORK2_DINGY_CLOSET));
}

bool volcano_escape(unsigned chapter, unsigned from, unsigned to) {
    return chapter == 1 && from == ZORK2_NARROW_LEDGE && to == ZORK2_VOLCANO_BOTTOM;
}

bool bank_portal(unsigned chapter, unsigned from, unsigned to) {
    if (chapter != 1 || (from != 200 && to != 200)) return false;
    unsigned other = from == 200 ? to : from;
    return other == 2 || other == 64 || other == 102 || other == 204;
}

bool banker_escort(unsigned chapter, unsigned from, unsigned to) {
    return chapter == 1 && from == ZORK2_BANK_SMALL_ROOM && to == ZORK2_BANK_ENTRANCE;
}

static unsigned museum_year(unsigned room) {
    for (unsigned i = 0; i < sizeof(museum_eras) / sizeof(*museum_eras); i++) {
        if (room == museum_eras[i].entrance || room == museum_eras[i].technology ||
            room == museum_eras[i].jewel) return museum_eras[i].year;
    }
    return 0;
}

bool museum_time_jump(unsigned chapter, unsigned from, unsigned to) {
    if (chapter != 2) return false;
    unsigned start = museum_year(from), end = museum_year(to);
    return start && end && start != end;
}

bool scenic_vista_return_edge(unsigned chapter, const GraphEdge *edge) {
    if (chapter != 2 || edge->to != ZORK3_SCENIC_VISTA) return false;
    // Older saves could record a compass command for the timed return.
    unsigned direction = edge->dir_flags & GRAPH_DIRECTION_MASK;
    return (edge->dir_flags & GRAPH_TRANSFER) || direction >= GRAPH_DIR_OTHER ||
           fixed_exit_destination(edge->from, direction) != ZORK3_SCENIC_VISTA;
}

bool cliff_rope_lift(unsigned chapter, unsigned from, unsigned to) {
    return chapter == 2 && from == ZORK3_CLIFF_LEDGE && to == ZORK3_CLIFF_TOP;
}

bool rotating_prison_cell(unsigned room) {
    return room == ZORK3_PRISON_CELL || room == ZORK3_PRISON_CELL_ALT ||
           room == ZORK3_PRISON_CELL_ISOLATED;
}

bool prison_rotation(unsigned chapter, unsigned from, unsigned to) {
    return chapter == 2 && from != to && rotating_prison_cell(from) && rotating_prison_cell(to);
}

bool dungeon_admission(unsigned chapter, unsigned from, unsigned to) {
    return chapter == 2 && from == ZORK3_DUNGEON_ENTRANCE && to == ZORK3_NARROW_CORRIDOR;
}

bool observed_transfer(unsigned chapter, const GraphEdge *edge) {
    if (!edge->to) return false;
    if ((edge->dir_flags & GRAPH_TRANSFER) || river_drift(chapter, edge->from, edge->to) ||
        mirror_interior(chapter, edge->from) || mirror_interior(chapter, edge->to) ||
        bank_portal(chapter, edge->from, edge->to) || banker_escort(chapter, edge->from, edge->to) ||
        museum_time_jump(chapter, edge->from, edge->to) ||
        scenic_vista_return_edge(chapter, edge) || cliff_rope_lift(chapter, edge->from, edge->to) ||
        zork1_mirror_crossing(chapter, edge->from, edge->to) || cage_transfer(chapter, edge->from, edge->to) ||
        prison_rotation(chapter, edge->from, edge->to) ||
        (dungeon_admission(chapter, edge->from, edge->to) &&
         (edge->dir_flags & GRAPH_DIRECTION_MASK) == GRAPH_DIR_OTHER))
        return true;
    // Older saves recorded the well ride without a compass direction.
    return chapter == 1 && ((edge->from == 8 && edge->to == 119) ||
                            (edge->from == 119 && edge->to == 8) ||
                            balloon_flight_room(edge->from) || balloon_flight_room(edge->to));
}

bool reachable_in_bag(unsigned chapter, unsigned object) {
    unsigned player = chapters[chapter].player;
    for (unsigned depth = 0, parent = z_parent(object); parent && depth < TARGET_LIMIT;
         depth++, parent = z_parent(parent)) {
        if (parent == player) return true;
        if (!z_attr(parent, ATTR_OPEN)) return false;
    }
    return false;
}

bool dome_rope_available(unsigned chapter) {
    return z_parent(ZORK1_ROPE) == ZORK1_DOME_ROOM || reachable_in_bag(chapter, ZORK1_ROPE);
}

unsigned scenic_vista_turns_remaining(unsigned chapter, unsigned room) {
    return chapter == 2 && room != ZORK3_SCENIC_VISTA
        ? z_scenic_vista_turns_remaining() : 0;
}

// Story object order gives each maze room a stable label across exploration and saves.
static const uint8_t zork1_maze_rooms[] = {
    19, 34, 42, 50, 51, 54, 81, 104, 134, 152, 158, 161, 170, 193, 218
};

const uint8_t zork2_angled_rooms[ZORK2_ANGLED_ROOM_COUNT] = {ZORK2_ANGLED_ENTRY, 75, 95, 121, 142, 185, 202, 226, 242};

unsigned room_list_number(const uint8_t *rooms, unsigned count, unsigned room) {
    if (!room) return 0;
    for (unsigned i = 0; i < count; i++)
        if (rooms[i] == room) return i + 1;
    return 0;
}

unsigned angled_room_number(unsigned chapter, unsigned room) {
    return chapter == 1 ? room_list_number(zork2_angled_rooms, sizeof(zork2_angled_rooms), room) : 0;
}

unsigned maze_room_index(unsigned chapter, unsigned room) {
    return chapter == 0 ? room_list_number(zork1_maze_rooms, sizeof(zork1_maze_rooms), room) : 0;
}

unsigned known_travel_destination(unsigned chapter, unsigned room, unsigned direction) {
    if (direction >= GRAPH_DIR_OTHER || stream_boat_instruction(chapter, room, direction) ||
        (chapter != 0 && room == z_global(Z_GLOBAL_LOCATION) &&
            movable_container(chapter, z_parent(chapters[chapter].player))) ||
        mirror_interior(chapter, room) || (carousel_room(chapter, room) && !carousel_stopped(chapter)))
        return 0;
    unsigned destination = fixed_exit_destination(room, direction);
    if (destination == room) return 0;
    if (path_restriction(chapter, room, direction, destination)) return 0;
    if (direction == shore_swim_direction(chapter, room)) return ZORK3_LAKE;
    unsigned passage = stateful_passage_destination(chapter, room, direction);
    if (passage) return passage;
    // Maze observations stay historical. Only the entry's stable stairs are routable.
    if (angled_room_number(chapter, room) && !(room == ZORK2_ANGLED_ENTRY && direction == 8)) return 0;
    if (chapter == 0 && (destination == ZORK1_BAT_ROOM || rainbow_exit(room, direction) ||
                         requires_boat(chapter, room, destination)))
        return 0;
    return destination;
}

static unsigned path_exit_rank(unsigned chapter, unsigned room, unsigned direction, unsigned destination) {
    if (chapter == 2 && room == ZORK3_WATER_SLIDE && direction == 9) return 0;
    unsigned opposite = world_graph_opposite(direction);
    unsigned axis = direction < opposite ? direction : opposite;
    const uint8_t *exit;
    bool returns = z_property(destination, path_properties[opposite], &exit) == 1 &&
                   exit[0] == room;
    // Prefer reversible directions, then a real Up/Down pair over a compass
    // shortcut. Opposite directions share a rank so both ends of a tie agree.
    if (returns && axis == 8) return 0;
    return axis + (returns ? 1 : 13);
}

static bool fixed_path_alias_allowed(unsigned chapter, unsigned room, unsigned destination) {
    // These cases shared a listed destination but did not produce successful
    // equivalent moves in the audit. Preserve both story choices.
    return !(chapter == 0 && room == ZORK1_RESERVOIR && destination == ZORK1_STREAM) &&
           !(chapter == 2 && ((room == ZORK3_DARK_PLACE_177 && destination == ZORK3_DARK_PLACE_155) ||
                             (room == ZORK3_DRAFTY_ROOM && destination == ZORK3_TIMBER_ROOM)));
}

unsigned canonical_fixed_path(unsigned chapter, unsigned room, unsigned direction, unsigned destination) {
    if (!destination || destination == room || !fixed_path_alias_allowed(chapter, room, destination))
        return direction;
    unsigned best = direction, best_rank = path_exit_rank(chapter, room, direction, destination);
    for (unsigned candidate = 0; candidate < 12; candidate++) {
        if (candidate == direction || stream_boat_instruction(chapter, room, candidate)) continue;
        const uint8_t *exit;
        if (z_property(room, path_properties[candidate], &exit) != 1 || exit[0] != destination)
            continue;
        unsigned rank = path_exit_rank(chapter, room, candidate, destination);
        if (rank < best_rank || (rank == best_rank && candidate < best)) {
            best = candidate;
            best_rank = rank;
        }
    }
    return best;
}

unsigned canonical_routine_path(unsigned chapter, unsigned room, unsigned direction) {
    static const struct {
        uint8_t chapter, room, primary;
        uint16_t aliases;
    } groups[] = {
        {0, ZORK1_KITCHEN, 11, 1 << 1},               // Kitchen window: Out.
        {0, ZORK1_HADES_GATE, 2, 1 << 10},            // Gate: South.
        {0, ZORK1_FALLS, 8, 1 << 3},                  // Aragain Falls: Up onto the rainbow.
        {0, ZORK1_RAINBOW_END, 8, (1 << 1) | (1 << 4)},
        {0, ZORK1_BEHIND_HOUSE, 10, 1 << 3},          // Behind House window: In.
        {0, ZORK1_DRAFTY_ROOM, 1, 1 << 11},           // Drafty Room: East.
        {1, ZORK2_GUARDED_ROOM, 2, 1 << 10},          // Cobwebbed door: South.
        {1, ZORK2_WORKSHOP, 0, 1 << 11},              // Wizard's Workshop: North.
        {1, ZORK2_TINY_ROOM, 10, 1 << 0},             // Tiny Room door: In.
        {1, ZORK2_DREARY_ROOM, 11, 1 << 2},           // Dreary Room door: Out.
        {1, ZORK2_KENNEL, 4, 1 << 11},                // Kennel: Northeast.
        {1, ZORK2_CRYPT_ANTEROOM, 2, 1 << 10},        // Crypt door: South.
        {1, ZORK2_CERBERUS_ROOM, 1, 1 << 10},         // Crypt Anteroom entrance: East.
        {1, ZORK2_LOW_ROOM, 5, 1 << 11},              // Tea Room exit: Southeast.
        {2, ZORK3_GUARDIANS_SOUTH, 0, (1 << 4) | (1 << 7)},
        {2, ZORK3_GUARDIANS_HALL, 0, (1 << 4) | (1 << 7)},
        {2, ZORK3_GUARDIANS_HALL, 2, (1 << 5) | (1 << 6)},
        {2, ZORK3_GUARDIANS_NORTH, 2, (1 << 5) | (1 << 6)},
        {2, ZORK3_BEAM_ROOM, 0, (1 << 4) | (1 << 7)}, // Beam Room: North.
        {2, ZORK3_PRISON_CELL, 0, 1 << 11},           // Prison Cell: North.
        {2, ZORK3_TECHNOLOGY_PAST, 2, 1 << 11},
        {2, ZORK3_TECHNOLOGY_947, 2, 1 << 11},
        {2, ZORK3_JEWEL_PAST, 3, 1 << 11},
        {2, ZORK3_JEWEL_947, 3, 1 << 11},
        {2, ZORK3_BUTTON_ROOM, 8, 1 << 2},            // Button Room: Up.
        {2, ZORK3_ENGRAVINGS_ROOM, 9, 1 << 0},        // Engravings Room: Down.
        {2, ZORK3_JEWEL_PRESENT, 11, 1 << 3},         // Jewel Room: Out.
        {2, ZORK3_TECHNOLOGY_PRESENT, 11, 1 << 2},    // Technology Museum: Out.
    };
    if (chapter == 2 && room == ZORK3_ENGRAVINGS_ROOM &&
        !z_attr(ZORK3_ENGRAVINGS_SECRET_DOOR, ATTR_OPEN))
        return direction;
    if (chapter == 1 && room == ZORK2_LOW_ROOM && carousel_stopped(chapter)) return direction;
    for (unsigned i = 0; i < sizeof(groups) / sizeof(*groups); i++) {
        if (groups[i].chapter != chapter || groups[i].room != room ||
            !(groups[i].aliases & (1u << direction))) continue;
        unsigned primary = groups[i].primary;
        const uint8_t *property, *other;
        size_t size = z_property(room, path_properties[primary], &property);
        if (size < 2 || z_property(room, path_properties[direction], &other) != size) continue;
        size_t equal = 0;
        while (equal < size && property[equal] == other[equal]) equal++;
        if (equal == size) return primary;
    }
    return direction;
}

unsigned canonical_traversal_direction(unsigned chapter, unsigned room, unsigned direction, unsigned destination) {
    if (direction >= GRAPH_DIR_OTHER || !destination || angled_room_number(chapter, room) ||
        carousel_room(chapter, room) || (chapter == 2 && room == ZORK3_ROYAL_PUZZLE_ROOM))
        return direction;
    if (chapter == 1 && room == ZORK2_LOW_ROOM) {
        if (destination == ZORK2_MACHINE_ROOM) return 1;
        if (destination == ZORK2_TEA_ROOM) return 5;
    }
    const uint8_t *exit;
    if (z_property(room, path_properties[direction], &exit) == 1)
        return exit[0] == destination ? canonical_fixed_path(chapter, room, direction, destination) : direction;
    unsigned primary = canonical_routine_path(chapter, room, direction);
    unsigned known = primary != direction ? known_travel_destination(chapter, room, primary) : 0;
    return known && known != destination ? direction : primary;
}
