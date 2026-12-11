#include "rules.h"
#include "../../chapter.h"
#include "../../travel_rules.h"
#include "../../visual_state.h"
#include "../../zmachine.h"

// Zork III's travel rules: exits that depend on the story's state, moves that
// carry the player somewhere the exit does not say, and how Paths names them.

static unsigned shore_swim_direction(unsigned chapter, unsigned room) {
    if (chapter == 2) {
        if (room == ZORK3_SOUTH_SHORE) return GRAPH_DIR_NORTH;
        if (room == ZORK3_WEST_SHORE) return GRAPH_DIR_EAST;
    }
    return GRAPH_DIR_OTHER;
}

const MuseumEra museum_eras[MUSEUM_ERA_COUNT] = {
    {776, ZORK3_MUSEUM_ENTRANCE, ZORK3_TECHNOLOGY_PAST, ZORK3_JEWEL_PAST, 0, 0},
    {947, ZORK3_MUSEUM_ENTRANCE_ALT, ZORK3_TECHNOLOGY_947, ZORK3_JEWEL_947,
     ZORK3_PUZZLE_ENTRANCE, ZORK3_SIDE_ROOM},
    {948, ZORK3_MUSEUM_ENTRANCE_PRESENT, ZORK3_TECHNOLOGY_PRESENT, ZORK3_JEWEL_PRESENT,
     ZORK3_PUZZLE_ENTRANCE_ALT, ZORK3_SIDE_ROOM_ALT},
};

static unsigned guardian_passage_destination(unsigned room, unsigned direction) {
    bool north = direction == GRAPH_DIR_NORTH || direction == GRAPH_DIR_NORTHEAST || direction == GRAPH_DIR_NORTHWEST;
    bool south = direction == GRAPH_DIR_SOUTH || direction == GRAPH_DIR_SOUTHEAST || direction == GRAPH_DIR_SOUTHWEST;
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
    unsigned turns = zork3_guardian_protection_turns_remaining();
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
        if ((room == entrance && direction == GRAPH_DIR_NORTH) ||
            (room == technology && (direction == GRAPH_DIR_SOUTH || direction == GRAPH_DIR_OUT)))
            return z_attr(ZORK3_WOODEN_DOOR_82, ATTR_OPEN) ? (room == entrance ? technology : entrance) : 0;
        if ((room == entrance && direction == GRAPH_DIR_EAST) ||
            (room == jewel && (direction == GRAPH_DIR_WEST || direction == GRAPH_DIR_OUT)))
            return z_attr(ZORK3_STONE_DOOR, ATTR_OPEN) ? (room == entrance ? jewel : entrance) : 0;
        break;
    }
    return 0;
}

static bool mirror_interior(unsigned chapter, unsigned room) { return chapter == 2 && room == ZORK3_MIRROR_INTERIOR; }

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

// The Scenic Vista's view ran out and returned the player to it.
static bool scenic_vista_return(unsigned chapter, unsigned to, const char *response) {
    return chapter == 2 && to == ZORK3_SCENIC_VISTA &&
           text_has(response, "suddenly find yourself back in the viewing room");
}

// Running out of air underwater pushes the player back up to the lake.
static bool forced_surface(unsigned chapter, unsigned from, unsigned to, const char *response) {
    return chapter == 2 && from == ZORK3_UNDERWATER && to == ZORK3_LAKE && text_has(response, "run out of air");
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

unsigned scenic_vista_turns_remaining(unsigned chapter, unsigned room) {
    return chapter == 2 && room != ZORK3_SCENIC_VISTA
        ? zork3_vista_return_turns_remaining() : 0;
}

// Refusals worth reading: a joke, a clue, or a piece of the story. Paths keeps these.
static bool zork3_refusal_worth_reading(unsigned room, unsigned direction) {
    static const struct { uint8_t room, direction; } kept_refusals[] = {
        {ZORK3_MUSEUM_ENTRANCE, 3},     // Museum Entrance, 776: the guards locked the door.
        {ZORK3_PARAPET, 0},             // Parapet: the fire pit.
        {ZORK3_MUSEUM_ENTRANCE_ALT, 3}, // Museum Entrance, 947: the door is rusted shut.
        {ZORK3_FLATHEAD_OCEAN_181, 3},  // Flathead Ocean: you wouldn't last a minute.
        {ZORK3_ROOM_8, 1},              // Room 8: a fierce wind.
        {ZORK3_AQUEDUCT, 8},            // Aqueduct: no way back up the manhole.
        {ZORK3_ENDLESS_STAIR, 8},       // Endless Stair: the stairs are endless.
        {ZORK3_CLIFF_LEDGE, 8},         // Cliff Ledge: no climbing back up the rope.
    };
    for (unsigned i = 0; i < sizeof(kept_refusals) / sizeof(*kept_refusals); i++)
        if (kept_refusals[i].room == room && kept_refusals[i].direction == direction) return true;
    return false;
}

static const char *zork3_path_restriction(unsigned room, unsigned direction, unsigned fixed) {
    if (room == ZORK3_UNDERWATER && direction == GRAPH_DIR_UP && zork3_lake_roc_pending()) return "Dangerous";
    if ((fixed == ZORK3_GUARDIANS_HALL || room == ZORK3_GUARDIANS_HALL ||
         room == ZORK3_GUARDIANS_SOUTH || room == ZORK3_GUARDIANS_NORTH) &&
        guardian_passage_destination(room, direction) && !protected_guardian_destination(room, direction))
        return "Guardians";
    if (z_parent(ZORK3_HOODED_FIGURE) == room &&
        z_global(ZORK3_HOOD_BLOCKED_PROPERTY) == path_properties[direction])
        return "Blocked";
    return NULL;
}

static unsigned zork3_passage_destination(unsigned room, unsigned direction) {
    unsigned guarded = protected_guardian_destination(room, direction);
    if (guarded) return guarded;
    if (room == ZORK3_DUNGEON_ENTRANCE && direction == GRAPH_DIR_SOUTH)
        return ZORK3_GUARDIANS_NORTH;
    if (z_global(ZORK3_AQUEDUCT_LINK_OPEN)) {
        if (room == ZORK3_HIGH_ARCH && direction == GRAPH_DIR_NORTH) return ZORK3_WATER_SLIDE;
        if (room == ZORK3_WATER_SLIDE && direction == GRAPH_DIR_SOUTH) return ZORK3_HIGH_ARCH;
    }
    if (z_attr(ZORK3_ENGRAVINGS_SECRET_DOOR, ATTR_OPEN)) {
        if (room == ZORK3_BUTTON_ROOM && (direction == GRAPH_DIR_UP || direction == GRAPH_DIR_SOUTH))
            return ZORK3_ENGRAVINGS_ROOM;
        if (room == ZORK3_ENGRAVINGS_ROOM && (direction == GRAPH_DIR_DOWN || direction == GRAPH_DIR_NORTH))
            return ZORK3_BUTTON_ROOM;
    }
    if (room == ZORK3_CLIFF_TOP && direction == GRAPH_DIR_DOWN && zork3_cliff_rope_lowered())
        return ZORK3_CLIFF_LEDGE;
    if (zork3_great_door_cleft_open()) {
        if (room == ZORK3_GREAT_DOOR && direction == GRAPH_DIR_EAST) return ZORK3_MUSEUM_ENTRANCE_PRESENT;
        if (room == ZORK3_MUSEUM_ENTRANCE_PRESENT && direction == GRAPH_DIR_WEST) return ZORK3_GREAT_DOOR;
    }
    if (z_attr(ZORK3_CELL_DOOR, ATTR_OPEN)) {
        if (room == ZORK3_NORTH_CORRIDOR && direction == GRAPH_DIR_SOUTH) return ZORK3_PRISON_CELL;
        if (room == ZORK3_PRISON_CELL && (direction == GRAPH_DIR_NORTH || direction == GRAPH_DIR_OUT))
            return ZORK3_NORTH_CORRIDOR;
    }
    // The story keeps the encounter room after clearing the blocked exit.
    if (room == z_global(ZORK3_HOOD_ENCOUNTER_ROOM) && !z_global(ZORK3_HOOD_BLOCKED_PROPERTY))
        return fixed_exit_destination(room, direction);
    return museum_door_destination(room, direction);
}

static bool zork3_movable_container(unsigned container) {
    return container == ZORK3_GOLD_MACHINE || container == ZORK3_MACHINE_SEAT;
}

static bool zork3_observed_transfer(const GraphEdge *edge) {
    return mirror_interior(2, edge->from) || mirror_interior(2, edge->to) ||
           museum_time_jump(2, edge->from, edge->to) || scenic_vista_return_edge(2, edge) ||
           cliff_rope_lift(2, edge->from, edge->to) || prison_rotation(2, edge->from, edge->to) ||
           (dungeon_admission(2, edge->from, edge->to) &&
            (edge->dir_flags & GRAPH_DIRECTION_MASK) == GRAPH_DIR_OTHER);
}

static bool zork3_unplanned_exit(unsigned room, unsigned direction) {
    (void)direction;
    return (room == z_global(Z_GLOBAL_LOCATION) && movable_container(2, z_parent(chapters[2].player))) ||
           mirror_interior(2, room);
}

static unsigned zork3_known_destination(unsigned room, unsigned direction, unsigned destination) {
    if (direction == shore_swim_direction(2, room)) return ZORK3_LAKE;
    unsigned passage = stateful_passage_destination(2, room, direction);
    return passage ? passage : destination;
}

static bool zork3_path_alias_blocked(unsigned room, unsigned destination) {
    return (room == ZORK3_DARK_PLACE_177 && destination == ZORK3_DARK_PLACE_155) ||
           (room == ZORK3_DRAFTY_ROOM && destination == ZORK3_TIMBER_ROOM);
}

static bool zork3_preferred_path(unsigned room, unsigned direction) {
    return room == ZORK3_WATER_SLIDE && direction == GRAPH_DIR_DOWN;
}

// Exits whose routine answers several directions the same way, and the one Paths shows.
static unsigned zork3_routine_path(unsigned room, unsigned direction) {
    static const RoutineAlias groups[] = {
        {ZORK3_GUARDIANS_SOUTH, 0, (1 << 4) | (1 << 7)},
        {ZORK3_GUARDIANS_HALL, 0, (1 << 4) | (1 << 7)},
        {ZORK3_GUARDIANS_HALL, 2, (1 << 5) | (1 << 6)},
        {ZORK3_GUARDIANS_NORTH, 2, (1 << 5) | (1 << 6)},
        {ZORK3_BEAM_ROOM, 0, (1 << 4) | (1 << 7)},       // Beam Room: North.
        {ZORK3_PRISON_CELL, 0, 1 << 11},                 // Prison Cell: North.
        {ZORK3_TECHNOLOGY_PAST, 2, 1 << 11},
        {ZORK3_TECHNOLOGY_947, 2, 1 << 11},
        {ZORK3_JEWEL_PAST, 3, 1 << 11},
        {ZORK3_JEWEL_947, 3, 1 << 11},
        {ZORK3_BUTTON_ROOM, 8, 1 << 2},                  // Button Room: Up.
        {ZORK3_ENGRAVINGS_ROOM, 9, 1 << 0},              // Engravings Room: Down.
        {ZORK3_JEWEL_PRESENT, 11, 1 << 3},               // Jewel Room: Out.
        {ZORK3_TECHNOLOGY_PRESENT, 11, 1 << 2},          // Technology Museum: Out.
    };
    if (room == ZORK3_ENGRAVINGS_ROOM && !z_attr(ZORK3_ENGRAVINGS_SECRET_DOOR, ATTR_OPEN))
        return direction;
    return routine_alias_path(groups, sizeof(groups) / sizeof(*groups), room, direction);
}

static unsigned zork3_fixed_traversal(unsigned room, unsigned direction, unsigned destination) {
    (void)destination;
    return room == ZORK3_ROYAL_PUZZLE_ROOM ? direction : GRAPH_DIR_OTHER;
}

static unsigned zork3_swim_direction(unsigned room) { return shore_swim_direction(2, room); }

// The Scenic Vista's view returns the player, running out of air pushes them
// up to the lake, and the mirror box, the museum's eras, the rope, the prison
// cell and the dungeon's knock all carry them.
static unsigned zork3_arrival(unsigned from, unsigned to, const char *response, AudioCue cue) {
    if (scenic_vista_return(2, to, response)) return ARRIVAL_RETURNED;
    if (forced_surface(2, from, to, response)) return ARRIVAL_FORCED;
    return mirror_interior(2, from) || mirror_interior(2, to) || museum_time_jump(2, from, to) ||
           cliff_rope_lift(2, from, to) || prison_rotation(2, from, to) ||
           (cue == AUDIO_CUE_KNOCK && dungeon_admission(2, from, to))
        ? ARRIVAL_CARRIED : ARRIVAL_BY_EXIT;
}

static bool zork3_moving_room(unsigned room) { return mirror_interior(2, room); }

static unsigned zork3_turns_until_return(unsigned room) { return scenic_vista_turns_remaining(2, room); }

const TravelRules zork3_travel = {
    .refusal_worth_reading = zork3_refusal_worth_reading,
    .path_restriction = zork3_path_restriction,
    .passage_destination = zork3_passage_destination,
    .movable_container = zork3_movable_container,
    .observed_transfer = zork3_observed_transfer,
    .unplanned_exit = zork3_unplanned_exit,
    .known_destination = zork3_known_destination,
    .path_alias_blocked = zork3_path_alias_blocked,
    .preferred_path = zork3_preferred_path,
    .routine_path = zork3_routine_path,
    .fixed_traversal = zork3_fixed_traversal,
    .swim_direction = zork3_swim_direction,
    .swim_command = "enter lake",
    .arrival = zork3_arrival,
    .moving_room = zork3_moving_room,
    .turns_until_return = zork3_turns_until_return,
};
