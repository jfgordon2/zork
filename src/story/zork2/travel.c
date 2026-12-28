#include "rules.h"
#include "ids.h"
#include "../../chapter.h"
#include "../../travel_rules.h"
#include "../../zmachine.h"

// Zork II's travel rules: exits that depend on the story's state, moves that
// carry the player somewhere the exit does not say, and how Paths names them.

static bool carousel_room(unsigned chapter, unsigned room) { return chapter == 1 && room == ZORK2_CAROUSEL; }

bool carousel_stopped(unsigned chapter) {
    return chapter == 1 && z_global(ZORK2_CAROUSEL_STOPPED); // The Machine Room's field switch.
}

static bool bank_alarm_blocks_exit(unsigned chapter) {
    return player_carries_through_containers(chapter, ZORK2_BANK_BILLS) ||
           player_carries_through_containers(chapter, ZORK2_BANK_PORTRAIT);
}

static bool bank_teller_connection(unsigned chapter, unsigned from, unsigned to) {
    if (chapter != 1 || (from != ZORK2_DEPOSITORY && to != ZORK2_DEPOSITORY)) return false;
    unsigned teller = from == ZORK2_DEPOSITORY ? to : from;
    return teller == ZORK2_EAST_TELLER || teller == ZORK2_WEST_TELLER;
}

bool balloon_flight_room(unsigned room) {
    return room == ZORK2_VOLCANO_CORE || room == ZORK2_VOLCANO_BY_VIEWING_LEDGE ||
        room == ZORK2_VOLCANO_NEAR_SMALL_LEDGE || room == ZORK2_VOLCANO_NEAR_WIDE_LEDGE;
}

bool cage_transfer(unsigned chapter, unsigned from, unsigned to) {
    return chapter == 1 &&
           ((from == ZORK2_DINGY_CLOSET && to == ZORK2_GAS_CAGE) ||
            (from == ZORK2_GAS_CAGE && to == ZORK2_DINGY_CLOSET));
}

// The gnome's door opens in both ledges' west walls.
static bool volcano_ledge(unsigned room) { return room == ZORK2_NARROW_LEDGE || room == ZORK2_WIDE_LEDGE; }

static bool volcano_escape(unsigned chapter, unsigned from, unsigned to) {
    return chapter == 1 && volcano_ledge(from) && to == ZORK2_VOLCANO_BOTTOM;
}

bool bank_portal(unsigned chapter, unsigned from, unsigned to) {
    if (chapter != 1 || (from != ZORK2_DEPOSITORY && to != ZORK2_DEPOSITORY)) return false;
    unsigned other = from == ZORK2_DEPOSITORY ? to : from;
    return other == ZORK2_VAULT || other == ZORK2_BANK_SMALL_ROOM || other == ZORK2_EAST_VIEWING_ROOM ||
           other == ZORK2_WEST_VIEWING_ROOM;
}

bool banker_escort(unsigned chapter, unsigned from, unsigned to) {
    return chapter == 1 && from == ZORK2_BANK_SMALL_ROOM && to == ZORK2_BANK_ENTRANCE;
}

// Zork II's angular maze in story object order, which gives its rooms stable numbers.
static const uint8_t zork2_angled_rooms[] = {
    ZORK2_ANGLED_ENTRY,          ZORK2_ODDLY_ANGLED_ROOM_75,  ZORK2_ODDLY_ANGLED_ROOM_95,
    ZORK2_ODDLY_ANGLED_ROOM_121, ZORK2_ODDLY_ANGLED_ROOM_142, ZORK2_ODDLY_ANGLED_ROOM_185,
    ZORK2_ODDLY_ANGLED_ROOM_202, ZORK2_ODDLY_ANGLED_ROOM_226, ZORK2_ODDLY_ANGLED_ROOM_242,
};

// Refusals worth reading: a joke, a clue, or a piece of the story. Paths keeps these.
static bool zork2_refusal_worth_reading(unsigned room, unsigned direction) {
    static const struct { uint8_t room, direction; } kept_refusals[] = {
        {ZORK2_INSIDE_THE_BARROW, 11}, // Inside the Barrow: the door shut behind you.
        {ZORK2_NARROW_TUNNEL, 9},      // Narrow Tunnel: nearly a fatal fall.
        {ZORK2_TEA_ROOM, 1},           // Tea Room: the mouse hole.
        {ZORK2_DEPOSITORY, 0},         // Safety Depository: the curtain of light.
        {ZORK2_DEEP_FORD, 1},          // Deep Ford: nearly drowning.
        {ZORK2_DEEP_FORD, 3},          // Deep Ford: a drier route.
    };
    for (unsigned i = 0; i < sizeof(kept_refusals) / sizeof(*kept_refusals); i++)
        if (kept_refusals[i].room == room && kept_refusals[i].direction == direction) return true;
    return false;
}

// The bank's curtain door: the Small Room's south wall and the Vault's north
// wall lead back to the Safety Depository.
static unsigned zork2_command_exit(unsigned room, const char **name, const char **command) {
    if (room == ZORK2_BANK_SMALL_ROOM) {
        *name = "South wall";
        *command = "walk through south wall";
        return ZORK2_DEPOSITORY;
    }
    if (room == ZORK2_VAULT) {
        *name = "North wall";
        *command = "walk through north wall";
        return ZORK2_DEPOSITORY;
    }
    return 0;
}

static const char *zork2_path_restriction(unsigned room, unsigned direction, unsigned fixed) {
    (void)fixed;
    // Once the curtain door closes, only the gnome of Zurich lets the player out.
    if (direction == PATH_COMMAND)
        return room == ZORK2_BANK_SMALL_ROOM && !zork2_curtain_turns_remaining() ? "Pay gnome" : NULL;
    if ((room == ZORK2_WIDE_LEDGE && direction == GRAPH_DIR_SOUTH) ||
        (room == ZORK2_DUSTY_ROOM && direction == GRAPH_DIR_NORTH)) {
        if (z_attr(ZORK2_DUSTY_ROOM, ATTR_RUINED) ||
            z_attr(ZORK2_WIDE_LEDGE, ATTR_RUINED))
            return "Debris";
        if (room == ZORK2_WIDE_LEDGE && zork2_dusty_room_collapse_turns_remaining() == 1)
            return "Collapse due";
    }
    if (room == ZORK2_DEPOSITORY && (direction == GRAPH_DIR_EAST || direction == GRAPH_DIR_WEST) &&
        bank_alarm_blocks_exit(1)) return "Bank alarm";
    if (room == ZORK2_STONE_BRIDGE && direction == GRAPH_DIR_NORTH && z_parent(ZORK2_DRAGON) == room)
        return "Dragon";
    if (room == ZORK2_AQUARIUM_ROOM && direction == GRAPH_DIR_IN) return "Dangerous";
    return NULL;
}

static unsigned zork2_passage_destination(unsigned room, unsigned direction) {
    if (volcano_ledge(room) && direction == GRAPH_DIR_WEST && zork2_volcano_escape_open())
        return ZORK2_VOLCANO_BOTTOM;
    // The dragon's lair stays shut until the dragon melts the glacier.
    if (room == ZORK2_DRAGON_ROOM && (direction == GRAPH_DIR_NORTH || direction == GRAPH_DIR_IN) &&
        z_global(ZORK2_GLACIER_MELTED))
        return ZORK2_DRAGONS_LAIR;
    if (room == ZORK2_DEPOSITORY && (direction == GRAPH_DIR_EAST || direction == GRAPH_DIR_WEST) &&
        !bank_alarm_blocks_exit(1))
        return direction == GRAPH_DIR_EAST ? ZORK2_EAST_TELLER : ZORK2_WEST_TELLER;
    if ((room == ZORK2_EAST_TELLER && direction == GRAPH_DIR_EAST) ||
        (room == ZORK2_WEST_TELLER && direction == GRAPH_DIR_WEST))
        return ZORK2_DEPOSITORY;
    if (room == ZORK2_LOW_ROOM && !carousel_stopped(1)) {
        if (direction == GRAPH_DIR_EAST) return ZORK2_MACHINE_ROOM;
        if (direction == GRAPH_DIR_SOUTHEAST || direction == GRAPH_DIR_OUT) return ZORK2_TEA_ROOM;
    }
    if (room == ZORK2_GUARDED_ROOM && (direction == GRAPH_DIR_SOUTH || direction == GRAPH_DIR_IN) &&
        z_attr(ZORK2_COBWEB_DOOR, ATTR_OPEN))
        return ZORK2_WORKSHOP;
    if (room == ZORK2_WORKSHOP && (direction == GRAPH_DIR_NORTH || direction == GRAPH_DIR_OUT) &&
        z_attr(ZORK2_COBWEB_DOOR, ATTR_OPEN))
        return ZORK2_GUARDED_ROOM;
    if (room == ZORK2_CERBERUS_ROOM && (direction == GRAPH_DIR_EAST || direction == GRAPH_DIR_IN) &&
        z_global(ZORK2_CERBERUS_COLLARED))
        return ZORK2_CRYPT_ANTEROOM;
    if (z_global(ZORK2_MENHIR_POSITION)) {
        if (room == ZORK2_MENHIR_ROOM && direction == GRAPH_DIR_SOUTHWEST) return ZORK2_KENNEL;
        if (room == ZORK2_KENNEL && (direction == GRAPH_DIR_NORTHEAST || direction == GRAPH_DIR_OUT))
            return ZORK2_MENHIR_ROOM;
    }
    if (room == ZORK2_ANGLED_ENTRY && direction == GRAPH_DIR_DOWN && z_global(ZORK2_DIAMOND_SOLVED))
        return ZORK2_CERBERUS_ROOM;
    if (z_global(ZORK2_MARBLE_SHORTCUT_OPEN)) {
        if (room == ZORK2_MARBLE_HALL && direction == GRAPH_DIR_EAST) return ZORK2_PATH_NEAR_STREAM;
        if (room == ZORK2_PATH_NEAR_STREAM && direction == GRAPH_DIR_WEST) return ZORK2_MARBLE_HALL;
    }
    if (room == ZORK2_RIDDLE_ROOM && direction == GRAPH_DIR_EAST && z_attr(ZORK2_RIDDLE_DOOR, ATTR_OPEN))
        return ZORK2_PEARL_ROOM;
    if (room == ZORK2_ICE_ROOM && direction == GRAPH_DIR_WEST && z_global(ZORK2_GLACIER_MELTED))
        return ZORK2_LAVA_ROOM;
    if (z_attr(ZORK2_CRYPT_DOOR, ATTR_OPEN)) {
        if (room == ZORK2_CRYPT_ANTEROOM && (direction == GRAPH_DIR_SOUTH || direction == GRAPH_DIR_IN))
            return ZORK2_CRYPT;
        if (room == ZORK2_CRYPT && direction == GRAPH_DIR_NORTH) return ZORK2_CRYPT_ANTEROOM;
    }
    if (room == ZORK2_TINY_ROOM && direction == GRAPH_DIR_IN && z_attr(ZORK2_OAK_DOOR, ATTR_OPEN))
        return ZORK2_DREARY_ROOM;
    if (room == ZORK2_DREARY_ROOM && direction == GRAPH_DIR_OUT && z_attr(ZORK2_OAK_DOOR, ATTR_OPEN))
        return ZORK2_TINY_ROOM;
    if (carousel_room(1, room) && carousel_stopped(1) && direction < GRAPH_DIR_UP)
        return fixed_exit_destination(room, direction);
    return 0;
}

static bool zork2_movable_container(unsigned container) {
    return container == ZORK2_BUCKET || container == ZORK2_BALLOON;
}

static bool zork2_observed_transfer(const GraphEdge *edge) {
    return balloon_flight_room(edge->from) || balloon_flight_room(edge->to);
}

static bool zork2_unplanned_exit(unsigned room, unsigned direction) {
    (void)direction;
    return (room == z_global(Z_GLOBAL_LOCATION) && movable_container(1, z_parent(chapters[1].player))) ||
           (carousel_room(1, room) && !carousel_stopped(1));
}

static unsigned zork2_known_destination(unsigned room, unsigned direction, unsigned destination) {
    // Maze observations stay historical. Only the entry's stable stairs are routable.
    if (angled_room_number(1, room) && !(room == ZORK2_ANGLED_ENTRY && direction == GRAPH_DIR_UP)) return 0;
    return destination;
}

// Exits whose routine answers several directions the same way, and the one Paths shows.
static unsigned zork2_routine_path(unsigned room, unsigned direction) {
    static const RoutineAlias groups[] = {
        {ZORK2_GUARDED_ROOM, 2, 1 << 10},   // Cobwebbed door: South.
        {ZORK2_WORKSHOP, 0, 1 << 11},       // Wizard's Workshop: North.
        {ZORK2_TINY_ROOM, 10, 1 << 0},      // Tiny Room door: In.
        {ZORK2_DREARY_ROOM, 11, 1 << 2},    // Dreary Room door: Out.
        {ZORK2_KENNEL, 4, 1 << 11},         // Kennel: Northeast.
        {ZORK2_CRYPT_ANTEROOM, 2, 1 << 10}, // Crypt door: South.
        {ZORK2_CERBERUS_ROOM, 1, 1 << 10},  // Crypt Anteroom entrance: East.
        {ZORK2_LOW_ROOM, 5, 1 << 11},       // Tea Room exit: Southeast.
        {ZORK2_DRAGON_ROOM, 0, 1 << 10},    // Dragon's Lair: North.
    };
    if (room == ZORK2_LOW_ROOM && carousel_stopped(1)) return direction;
    return routine_alias_path(groups, sizeof(groups) / sizeof(*groups), room, direction);
}

static unsigned zork2_fixed_traversal(unsigned room, unsigned direction, unsigned destination) {
    if (angled_room_number(1, room) || carousel_room(1, room)) return direction;
    if (room == ZORK2_LOW_ROOM) {
        if (destination == ZORK2_MACHINE_ROOM) return GRAPH_DIR_EAST;
        if (destination == ZORK2_TEA_ROOM) return GRAPH_DIR_SOUTHEAST;
    }
    return GRAPH_DIR_OTHER;
}

static bool zork2_spinning_room(unsigned room) { return carousel_room(1, room); }

static bool zork2_spin_stopped(void) { return carousel_stopped(1); }

// The gas cage and the bank's curtain of light move the player, and so does the banker.
static unsigned zork2_arrival(unsigned from, unsigned to, const char *response, unsigned events) {
    (void)response;
    (void)events;
    return cage_transfer(1, from, to) || bank_portal(1, from, to) || banker_escort(1, from, to)
        ? ARRIVAL_CARRIED : ARRIVAL_BY_EXIT;
}

// The tellers' way back opens and closes with the bank alarm; the volcano's
// escape only goes down.
static unsigned zork2_passage_kind(unsigned from, unsigned direction, unsigned to) {
    (void)direction;
    if (bank_teller_connection(1, from, to)) return PASSAGE_LIVE_RETURN;
    return volcano_escape(1, from, to) ? PASSAGE_LIVE_DESCENT : PASSAGE_ORDINARY;
}

const TravelRules zork2_travel = {
    .refusal_worth_reading = zork2_refusal_worth_reading,
    .path_restriction = zork2_path_restriction,
    .command_exit = zork2_command_exit,
    .passage_destination = zork2_passage_destination,
    .movable_container = zork2_movable_container,
    .observed_transfer = zork2_observed_transfer,
    .unplanned_exit = zork2_unplanned_exit,
    .known_destination = zork2_known_destination,
    .routine_path = zork2_routine_path,
    .fixed_traversal = zork2_fixed_traversal,
    .spinning_room = zork2_spinning_room,
    .spin_stopped = zork2_spin_stopped,
    .arrival = zork2_arrival,
    .passage_kind = zork2_passage_kind,
    .angled_rooms = zork2_angled_rooms,
    .angled_room_count = sizeof(zork2_angled_rooms),
};
