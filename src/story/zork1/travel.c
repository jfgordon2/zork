#include "rules.h"
#include "ids.h"
#include "../../chapter.h"
#include "../../travel_rules.h"
#include "../../zmachine.h"

// Zork I's travel rules: exits that depend on the story's state, moves that
// carry the player somewhere the exit does not say, and how Paths names them.

static bool bat_protected(void) {
    return z_parent(ZORK1_GARLIC) == chapters[0].player;
}

static bool frigid_river(unsigned room) {
    return room == ZORK1_FRIGID_RIVER_37 || room == ZORK1_FRIGID_RIVER_174 || room == ZORK1_FRIGID_RIVER_45 ||
        room == ZORK1_FRIGID_RIVER_182 || room == ZORK1_FRIGID_RIVER_53;
}

static bool stream_boat_instruction(unsigned chapter, unsigned room, unsigned direction) {
    return chapter == 0 && room == ZORK1_STREAM && direction == GRAPH_DIR_DOWN;
}

bool river_drift(unsigned chapter, unsigned from, unsigned to) {
    return chapter == 0 && frigid_river(from) && frigid_river(to) &&
           fixed_exit_destination(from, 9) == to;
}

static bool requires_boat(unsigned chapter, unsigned from, unsigned to) {
    return chapter == 0 && to && (frigid_river(from) || frigid_river(to) ||
        (from == ZORK1_RESERVOIR && to == ZORK1_STREAM) ||
        ((from == ZORK1_RESERVOIR || to == ZORK1_RESERVOIR) && !z_global(ZORK1_RESERVOIR_DRAINED)));
}

bool boat_occupied_at(unsigned room) {
    return z_parent(chapters[0].player) == ZORK1_MAGIC_BOAT && z_parent(ZORK1_MAGIC_BOAT) == room;
}

// What stands between the player and riding the boat from room. The story
// only lets the player board a boat that sits on the ground.
static const char *boat_needed(unsigned room) {
    unsigned boat = z_parent(ZORK1_MAGIC_BOAT);
    if (boat == room) return "Board boat";
    if (boat == chapters[0].player) return "Drop boat";
    return "Need boat";
}

// Release 119's RIVER-LAUNCH table: the water LAUNCH puts the boat on from each shore.
static unsigned zork1_launch_destination(unsigned room) {
    static const uint8_t launches[][2] = {
        {ZORK1_DAM_BASE, ZORK1_FRIGID_RIVER_37},          {ZORK1_WHITE_CLIFFS_BEACH, ZORK1_FRIGID_RIVER_45},
        {ZORK1_WHITE_CLIFFS_SHORE, ZORK1_FRIGID_RIVER_182}, {ZORK1_SHORE, ZORK1_FRIGID_RIVER_53},
        {ZORK1_SANDY_BEACH, ZORK1_FRIGID_RIVER_182},       {ZORK1_RESERVOIR_SOUTH, ZORK1_RESERVOIR},
        {ZORK1_RESERVOIR_NORTH, ZORK1_RESERVOIR},          {ZORK1_STREAM_VIEW, ZORK1_STREAM},
    };
    for (unsigned i = 0; i < sizeof(launches) / sizeof(*launches); i++)
        if (launches[i][0] == room) return launches[i][1];
    return 0;
}

bool boat_launch(unsigned chapter, unsigned from, unsigned to) {
    return chapter == 0 && to && zork1_launch_destination(from) == to;
}

static unsigned zork1_command_exit(unsigned room, const char **name, const char **command) {
    // The barrow's routine takes West and In with no exit property, and the
    // story ends inside, so the row leads nowhere on the map.
    if (room == ZORK1_STONE_BARROW_244) {
        *name = "Enter barrow";
        *command = "enter barrow";
        return ZORK1_STONE_BARROW_244;
    }
    if (room == ZORK1_ALTAR) {
        *name = "Pray";
        *command = "pray";
        return ZORK1_FOREST_87;
    }
    *name = "Launch";
    *command = "launch";
    return zork1_launch_destination(room);
}

static unsigned reservoir_shore_destination(unsigned room, unsigned direction) {
    if (room == ZORK1_RESERVOIR_SOUTH && direction == GRAPH_DIR_NORTH) return ZORK1_RESERVOIR;
    if (room == ZORK1_RESERVOIR_NORTH && direction == GRAPH_DIR_SOUTH) return ZORK1_RESERVOIR;
    if (room == ZORK1_RESERVOIR) {
        if (direction == GRAPH_DIR_NORTH) return ZORK1_RESERVOIR_NORTH;
        if (direction == GRAPH_DIR_SOUTH) return ZORK1_RESERVOIR_SOUTH;
    }
    return 0;
}

bool trapdoor_open(void) {
    return z_attr(ZORK1_TRAP_DOOR, ATTR_OPEN) && !z_attr(ZORK1_TRAP_DOOR, ZORK1_ATTR_INVISIBLE);
}

static unsigned trapdoor_direction(unsigned chapter, unsigned from, unsigned to) {
    if (chapter == 0) {
        if (from == ZORK1_LIVING_ROOM && to == ZORK1_CELLAR) return GRAPH_DIR_DOWN;
        if (from == ZORK1_CELLAR && to == ZORK1_LIVING_ROOM) return GRAPH_DIR_UP;
    }
    return GRAPH_DIR_OTHER;
}

// Going down through the trapdoor shuts it behind the player unless it was
// propped open; the way back up is then closed (8 is up).
static unsigned trapdoor_shut_behind(unsigned chapter, unsigned from, unsigned to) {
    return chapter == 0 && from == ZORK1_LIVING_ROOM && to == ZORK1_CELLAR && !trapdoor_open() ? 8 : GRAPH_DIR_OTHER;
}

// The river's current carried the boat downstream rather than an exit.
static bool river_current(unsigned chapter, unsigned to, const char *response) {
    return chapter == 0 && boat_occupied_at(to) && text_has(response, "flow of the river carries you downstream");
}

static unsigned rainbow_exit(unsigned room, unsigned direction) {
    if (room == ZORK1_FALLS && (direction == GRAPH_DIR_WEST || direction == GRAPH_DIR_UP)) return ZORK1_RAINBOW;
    if (room == ZORK1_RAINBOW_END &&
        (direction == GRAPH_DIR_EAST || direction == GRAPH_DIR_NORTHEAST || direction == GRAPH_DIR_UP))
        return ZORK1_RAINBOW;
    if (room == ZORK1_RAINBOW && (direction == GRAPH_DIR_EAST || direction == GRAPH_DIR_WEST))
        return fixed_exit_destination(room, direction);
    return 0;
}

static unsigned squeeze_destination(unsigned room, unsigned direction) {
    if (room == ZORK1_DRAFTY_ROOM && (direction == GRAPH_DIR_EAST || direction == GRAPH_DIR_OUT))
        return ZORK1_TIMBER_ROOM;
    if (room == ZORK1_TIMBER_ROOM && direction == GRAPH_DIR_WEST) return ZORK1_DRAFTY_ROOM;
    return 0;
}

bool zork1_drafty_squeeze_fits(void) {
    // The squeeze checks each item, including its contents, against SIZE 4.
    enum { ITEM_LIMIT = 4 };
    for (unsigned item = z_child(ZORK1_PLAYER), remaining = z_object_count();
         item && remaining; item = z_sibling(item), remaining--)
        if (story_item_weight(0, item) > ITEM_LIMIT) return false;
    return true;
}

static unsigned white_cliffs_footpath_destination(unsigned room, unsigned direction) {
    if (room == ZORK1_WHITE_CLIFFS_BEACH) {
        if (direction == GRAPH_DIR_SOUTH) return ZORK1_WHITE_CLIFFS_SHORE;
        if (direction == GRAPH_DIR_WEST) return ZORK1_DAMP_CAVE;
    }
    if (room == ZORK1_WHITE_CLIFFS_SHORE && direction == GRAPH_DIR_NORTH) return ZORK1_WHITE_CLIFFS_BEACH;
    return 0;
}

static const char *white_cliffs_footpath_restriction(unsigned room) {
    if (boat_occupied_at(room)) return "Leave boat";
    // The story checks whether the player is carrying the inflated boat.
    if (z_parent(ZORK1_MAGIC_BOAT) == chapters[0].player) return "Too bulky";
    return NULL;
}

bool dome_descent(unsigned chapter, unsigned room, unsigned direction) {
    return chapter == 0 && room == ZORK1_DOME_ROOM && direction == GRAPH_DIR_DOWN;
}

bool altar_descent(unsigned chapter, unsigned room, unsigned direction) {
    return chapter == 0 && room == ZORK1_ALTAR && direction == GRAPH_DIR_DOWN;
}

unsigned zork1_maze_descent(unsigned chapter, unsigned room, unsigned direction) {
    if (chapter != 0 || direction != GRAPH_DIR_DOWN) return 0;
    // Release 119's MAZE-DIODES routine has four fixed, one-way descents.
    switch (room) {
        case ZORK1_MAZE_19: return ZORK1_MAZE_193;
        case ZORK1_MAZE_42: return ZORK1_MAZE_218;
        case ZORK1_MAZE_81: return ZORK1_MAZE_152;
        case ZORK1_MAZE_158: return ZORK1_DEAD_END_147;
        default: return 0;
    }
}

bool zork1_mirror_crossing(unsigned chapter, unsigned from, unsigned to) {
    return chapter == 0 &&
           ((from == ZORK1_MIRROR_NORTH && to == ZORK1_MIRROR_SOUTH) ||
            (from == ZORK1_MIRROR_SOUTH && to == ZORK1_MIRROR_NORTH));
}

bool dome_rope_available(unsigned chapter) {
    return z_parent(ZORK1_ROPE) == ZORK1_DOME_ROOM || reachable_in_bag(chapter, ZORK1_ROPE);
}

// Story object order gives each maze room a stable label across exploration and saves.
static const uint8_t zork1_maze_rooms[] = {
    ZORK1_MAZE_19,        ZORK1_MAZE_34,        ZORK1_MAZE_42,        ZORK1_MAZE_50,        ZORK1_MAZE_51,
    ZORK1_MAZE_54,        ZORK1_MAZE_81,        ZORK1_MAZE_ENTRANCE,  ZORK1_MAZE_134,       ZORK1_MAZE_152,
    ZORK1_MAZE_158,       ZORK1_MAZE_161,       ZORK1_MAZE_170,       ZORK1_MAZE_193,       ZORK1_MAZE_218,
};

// Refusals worth reading: a joke, a clue, or a piece of the story. Paths keeps these.
static bool zork1_refusal_worth_reading(unsigned room, unsigned direction) {
    static const struct { uint8_t room, direction; } kept_refusals[] = {
        {ZORK1_TORCH_ROOM, 8},       // Torch Room: the rope is out of reach.
        {ZORK1_DAMP_CAVE, 2},        // Damp Cave: too narrow for most insects.
        {ZORK1_CELLAR, 3},           // Cellar: the ramp.
        {ZORK1_FALLS, 9},            // Aragain Falls: a long way down.
        {ZORK1_WEST_OF_HOUSE, 1},    // West of House: the boarded door.
        {ZORK1_FOREST_87, 3},        // Forest: needs a machete.
        {ZORK1_CHASM, 9},            // Chasm: are you out of your mind?
        {ZORK1_FRIGID_RIVER_174, 3}, // Frigid River: steering off the rocks.
        {ZORK1_SHAFT_ROOM, 9},       // Shaft Room: you wouldn't fit.
        {ZORK1_EAST_OF_CHASM, 9},    // East of Chasm: the infernal regions.
    };
    for (unsigned i = 0; i < sizeof(kept_refusals) / sizeof(*kept_refusals); i++)
        if (kept_refusals[i].room == room && kept_refusals[i].direction == direction) return true;
    return false;
}

static const char *zork1_path_restriction(unsigned room, unsigned direction, unsigned fixed) {
    if (direction == PATH_COMMAND)
        return !zork1_launch_destination(room) || boat_occupied_at(room) ? NULL : boat_needed(room);
    // Paths names the drop, not the rope that solves it.
    if (dome_descent(0, room, direction) && !z_global(ZORK1_DOME_ROPE_TIED)) return "Long drop";
    if (altar_descent(0, room, direction) && z_parent(ZORK1_COFFIN) == chapters[0].player)
        return "Drop coffin";
    if (white_cliffs_footpath_destination(room, direction))
        return white_cliffs_footpath_restriction(room);
    if (squeeze_destination(room, direction) && !zork1_drafty_squeeze_fits()) return "Too bulky";
    if (room == ZORK1_DAM_BASE && fixed == ZORK1_DAM && boat_occupied_at(room))
        return "Leave boat";
    if (room == ZORK1_RESERVOIR && fixed == ZORK1_STREAM) {
        if (!boat_occupied_at(room)) return boat_needed(room);
        if (direction == GRAPH_DIR_UP) return "Use West";
    }
    return NULL;
}

static unsigned zork1_passage_destination(unsigned room, unsigned direction) {
    if (dome_descent(0, room, direction) && z_global(ZORK1_DOME_ROPE_TIED))
        return ZORK1_TORCH_ROOM;
    // The altar routine checks the coffin's parent on every command.
    if (altar_descent(0, room, direction) && z_parent(ZORK1_COFFIN) != chapters[0].player)
        return ZORK1_CAVE_BELOW_ALTAR;
    unsigned descent = zork1_maze_descent(0, room, direction);
    if (descent) return descent;
    unsigned cliff = white_cliffs_footpath_destination(room, direction);
    if (cliff) return white_cliffs_footpath_restriction(room) ? 0 : cliff;
    unsigned squeeze = squeeze_destination(room, direction);
    if (squeeze && zork1_drafty_squeeze_fits()) return squeeze;
    if (((room == ZORK1_GRATING_CLEARING && direction == GRAPH_DIR_DOWN) ||
         (room == ZORK1_GRATING_ROOM && direction == GRAPH_DIR_UP)) &&
        !z_attr(ZORK1_GRATING, ZORK1_ATTR_INVISIBLE) && z_attr(ZORK1_GRATING, ATTR_OPEN))
        return room == ZORK1_GRATING_CLEARING ? ZORK1_GRATING_ROOM : ZORK1_GRATING_CLEARING;
    if (room == ZORK1_LIVING_ROOM && direction == GRAPH_DIR_DOWN && trapdoor_open()) return ZORK1_CELLAR;
    if (room == ZORK1_CELLAR && direction == GRAPH_DIR_UP && trapdoor_open()) return ZORK1_LIVING_ROOM;
    // The path to the barrow opens once every treasure is in the trophy case.
    if (room == ZORK1_WEST_OF_HOUSE && (direction == GRAPH_DIR_SOUTHWEST || direction == GRAPH_DIR_IN) &&
        z_global(ZORK1_ALL_TREASURES_IN_CASE))
        return ZORK1_STONE_BARROW_244;
    if (room == ZORK1_HADES_GATE && (direction == GRAPH_DIR_SOUTH || direction == GRAPH_DIR_IN) &&
        z_global(ZORK1_HADES_CLEARED))
        return ZORK1_LAND_OF_THE_DEAD;
    if (room == ZORK1_TROLL_ROOM && z_global(ZORK1_TROLL_PASSAGE_CLEAR)) {
        if (direction == GRAPH_DIR_EAST) return ZORK1_EAST_WEST_PASSAGE;
        if (direction == GRAPH_DIR_WEST) return ZORK1_MAZE_ENTRANCE;
    }
    unsigned shore = reservoir_shore_destination(room, direction);
    if (shore && z_global(ZORK1_RESERVOIR_DRAINED)) return shore;
    unsigned rainbow = rainbow_exit(room, direction);
    if (rainbow && z_global(ZORK1_RAINBOW_SOLID)) return rainbow; // The sceptre can toggle solidity.
    unsigned fixed = fixed_exit_destination(room, direction);
    // The Dome Room pulls ghosts over the railing on entry.
    if (fixed == ZORK1_DOME_ROOM && zork1_player_is_ghost()) return ZORK1_TORCH_ROOM;
    if (room == ZORK1_DAM_BASE && fixed == ZORK1_DAM && !boat_occupied_at(room))
        return fixed;
    if (room == ZORK1_RESERVOIR && fixed == ZORK1_STREAM)
        return direction == GRAPH_DIR_WEST && boat_occupied_at(room) ? fixed : 0;
    if (requires_boat(0, room, fixed) && !(direction == GRAPH_DIR_DOWN && frigid_river(room)) &&
        boat_occupied_at(room))
        return fixed;
    if (room == ZORK1_BEHIND_HOUSE && direction == GRAPH_DIR_IN && z_attr(ZORK1_KITCHEN_WINDOW, ATTR_OPEN))
        return ZORK1_KITCHEN;
    if (room == ZORK1_KITCHEN && direction == GRAPH_DIR_OUT && z_attr(ZORK1_KITCHEN_WINDOW, ATTR_OPEN))
        return ZORK1_BEHIND_HOUSE;
    if (room == ZORK1_CYCLOPS_ROOM && direction == GRAPH_DIR_UP && z_global(ZORK1_CYCLOPS_PASSABLE))
        return ZORK1_TREASURE_ROOM;
    if (((room == ZORK1_CYCLOPS_ROOM && direction == GRAPH_DIR_EAST) ||
         (room == ZORK1_LIVING_ROOM && direction == GRAPH_DIR_WEST)) && z_global(ZORK1_CYCLOPS_FLED))
        return ZORK1_STRANGE_PASSAGE;
    if (fixed == ZORK1_BAT_ROOM && bat_protected())
        return ZORK1_BAT_ROOM;
    return 0;
}

static bool zork1_observed_transfer(const GraphEdge *edge) {
    // A launch has no compass direction. A walk into the drained reservoir
    // keeps its own compass edge.
    return river_drift(0, edge->from, edge->to) ||
           ((edge->dir_flags & GRAPH_DIRECTION_MASK) == GRAPH_DIR_OTHER && boat_launch(0, edge->from, edge->to));
}

static bool zork1_unplanned_exit(unsigned room, unsigned direction) {
    return stream_boat_instruction(0, room, direction);
}

static unsigned zork1_known_destination(unsigned room, unsigned direction, unsigned destination) {
    if (destination == ZORK1_BAT_ROOM || rainbow_exit(room, direction) || requires_boat(0, room, destination))
        return 0;
    return destination;
}

static bool zork1_path_alias_blocked(unsigned room, unsigned destination) {
    return room == ZORK1_RESERVOIR && destination == ZORK1_STREAM;
}

// Exits whose routine answers several directions the same way, and the one Paths shows.
static unsigned zork1_routine_path(unsigned room, unsigned direction) {
    static const RoutineAlias groups[] = {
        {ZORK1_KITCHEN, 11, 1 << 1},                 // Kitchen window: Out.
        {ZORK1_HADES_GATE, 2, 1 << 10},              // Gate: South.
        {ZORK1_FALLS, 8, 1 << 3},                    // Aragain Falls: Up onto the rainbow.
        {ZORK1_RAINBOW_END, 8, (1 << 1) | (1 << 4)},
        {ZORK1_BEHIND_HOUSE, 10, 1 << 3},            // Behind House window: In.
        {ZORK1_DRAFTY_ROOM, 1, 1 << 11},             // Drafty Room: East.
        {ZORK1_WEST_OF_HOUSE, 6, 1 << 10},           // Path to the barrow: Southwest.
    };
    return routine_alias_path(groups, sizeof(groups) / sizeof(*groups), room, direction);
}

static bool zork1_instruction_exit(unsigned room, unsigned direction) {
    return stream_boat_instruction(0, room, direction);
}

static unsigned zork1_hatch_direction(unsigned from, unsigned to) { return trapdoor_direction(0, from, to); }

static unsigned zork1_shut_behind(unsigned from, unsigned to) { return trapdoor_shut_behind(0, from, to); }

// The river carried the boat, or the mirror swapped rooms.
static unsigned zork1_arrival(unsigned from, unsigned to, const char *response, unsigned events) {
    (void)events;
    return river_drift(0, from, to) || river_current(0, to, response) || zork1_mirror_crossing(0, from, to)
        ? ARRIVAL_CARRIED : ARRIVAL_BY_EXIT;
}

// The rope and the altar decide their descents now; the maze's are always there.
static unsigned zork1_passage_kind(unsigned from, unsigned direction, unsigned to) {
    (void)to;
    if (dome_descent(0, from, direction) || altar_descent(0, from, direction)) return PASSAGE_LIVE_DESCENT;
    return zork1_maze_descent(0, from, direction) ? PASSAGE_FIXED_DESCENT : PASSAGE_ORDINARY;
}

// Once both ends are known, a route may plan to tie the rope and climb down from the dome.
static unsigned zork1_rope_landing(const uint8_t visited[VISITED_BYTES]) {
    return !z_global(ZORK1_DOME_ROPE_TIED) && visited_has(visited, ZORK1_DOME_ROOM) &&
           visited_has(visited, ZORK1_TORCH_ROOM) && dome_rope_available(0) ? ZORK1_TORCH_ROOM : 0;
}

static bool zork1_rope_descent(unsigned room, unsigned direction) { return dome_descent(0, room, direction); }

const TravelRules zork1_travel = {
    .rope_landing = zork1_rope_landing,
    .rope_descent = zork1_rope_descent,
    .refusal_worth_reading = zork1_refusal_worth_reading,
    .path_restriction = zork1_path_restriction,
    .command_exit = zork1_command_exit,
    .passage_destination = zork1_passage_destination,
    .observed_transfer = zork1_observed_transfer,
    .unplanned_exit = zork1_unplanned_exit,
    .known_destination = zork1_known_destination,
    .path_alias_blocked = zork1_path_alias_blocked,
    .routine_path = zork1_routine_path,
    .instruction_exit = zork1_instruction_exit,
    .hatch_direction = zork1_hatch_direction,
    .shut_behind = zork1_shut_behind,
    .arrival = zork1_arrival,
    .passage_kind = zork1_passage_kind,
    .maze_rooms = zork1_maze_rooms,
    .maze_room_count = sizeof(zork1_maze_rooms),
};
