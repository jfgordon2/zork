#include "rules.h"
#include "../screens.h"
#include "../../chapter.h"
#include "../../travel_rules.h"
#include "../../zmachine.h"

// What Zork I's screens show that the other stories' don't.

static const char *zork1_room_label(unsigned room, unsigned *index) {
    *index = maze_room_index(0, room);
    if (*index) return "Maze ";
    // Story object order keeps the numbers stable whatever order the rooms are found in.
    static const struct {
        const char *prefix;
        uint8_t rooms[10];
    } repeated_names[] = {
        {"Forest ", {ZORK1_FOREST_32, ZORK1_FOREST_87, ZORK1_FOREST_167, ZORK1_FOREST_221}},
        {"Coal Mine ", {ZORK1_COAL_MINE_3, ZORK1_COAL_MINE_90, ZORK1_COAL_MINE_112, ZORK1_COAL_MINE_173}},
        {"Frigid River ", {ZORK1_FRIGID_RIVER_37, ZORK1_FRIGID_RIVER_45, ZORK1_FRIGID_RIVER_53,
                           ZORK1_FRIGID_RIVER_174, ZORK1_FRIGID_RIVER_182}},
        {"Cave ", {ZORK1_TINY_CAVE, ZORK1_CAVE_BELOW_ALTAR}},
        {"Clearing ", {ZORK1_CLEARING_128, ZORK1_GRATING_CLEARING}},
        {"Dead End ", {ZORK1_DEAD_END_141, ZORK1_DEAD_END_143, ZORK1_DEAD_END_147, ZORK1_DEAD_END_153,
                       ZORK1_DEAD_END_156}},
    };
    for (unsigned i = 0; i < sizeof(repeated_names) / sizeof(*repeated_names); i++) {
        *index = room_list_number(repeated_names[i].rooms, sizeof(repeated_names[i].rooms), room);
        if (*index) return repeated_names[i].prefix;
    }
    switch (room) {
        case ZORK1_WHITE_CLIFFS_BEACH: return "White Cliffs North";
        case ZORK1_WHITE_CLIFFS_SHORE: return "White Cliffs South";
        case ZORK1_MIRROR_NORTH: return "Mirror North";
        case ZORK1_MIRROR_SOUTH: return "Mirror South";
        default: return NULL;
    }
}

// An exit into the Bat Room ends wherever the bat drops the player.
static bool zork1_hidden_link(unsigned from, unsigned direction, unsigned to) {
    return to != ZORK1_BAT_ROOM && direction < GRAPH_DIR_OTHER &&
           fixed_exit_destination(from, direction) == ZORK1_BAT_ROOM;
}

// The trapdoor above the cellar (8 is up).
static bool zork1_stateful_vertical(unsigned room, unsigned direction) {
    return room == ZORK1_CELLAR && direction == 8;
}

static bool zork1_climb_above(unsigned room, unsigned destination) {
    return (room == ZORK1_TORCH_ROOM && destination == ZORK1_DOME_ROOM) ||
           (room == ZORK1_CAVE_BELOW_ALTAR && destination == ZORK1_ALTAR);
}

// Once both ends are known, a route may plan to tie the rope and climb down from the dome.
static unsigned zork1_rope_landing(const uint8_t visited[VISITED_BYTES]) {
    return !z_global(ZORK1_DOME_ROPE_TIED) && visited_has(visited, ZORK1_DOME_ROOM) &&
           visited_has(visited, ZORK1_TORCH_ROOM) && dome_rope_available(0) ? ZORK1_TORCH_ROOM : 0;
}

static const char *zork1_entry_warning(unsigned room, unsigned direction) {
    if (room == ZORK1_CYCLOPS_ROOM && direction == 8 && z_global(ZORK1_CYCLOPS_PASSABLE) &&
        z_treasure_room_thief_attack())
        return "Danger ahead";
    return NULL;
}

static const char *zork1_map_note(unsigned selected, const WorldGraph *graph) {
    if (selected == ZORK1_CELLAR && !trapdoor_open() &&
        world_graph_destination(graph, ZORK1_LIVING_ROOM, 9) == ZORK1_CELLAR)
        return "Hatch return blocked";
    return NULL;
}

enum { UP = 1 << 8, DOWN = 1 << 9, IN = 1 << 10, OUT = 1 << 11 };

static const char *zork1_movement_cue(unsigned room, unsigned direction, bool dark) {
    if (fixed_exit_destination(room, direction) == ZORK1_DOME_ROOM && z_zork1_player_is_ghost())
        return "Pulled down";
    if (dark) return NULL;
    if (zork1_maze_descent(0, room, direction) || altar_descent(0, room, direction)) return "One-way descent";
    static const struct {
        uint8_t room;
        uint16_t directions;
        const char *cue;
    } cues[] = {
        {ZORK1_BEHIND_HOUSE, IN, "Window"},
        {ZORK1_KITCHEN, OUT, "Window"},
        {ZORK1_LIVING_ROOM, DOWN, "Trap door"},
        {ZORK1_CELLAR, UP, "Trap door"},
        {ZORK1_GRATING_CLEARING, DOWN, "Grating"},
        {ZORK1_GRATING_ROOM, UP, "Grating"},
        {ZORK1_DOME_ROOM, DOWN, "Climb rope"},
        {ZORK1_LADDER_TOP, DOWN, "Ladder"},
        {ZORK1_LADDER_BOTTOM, UP, "Ladder"},
        {ZORK1_FOREST_PATH, UP, "Climb tree"},
        {ZORK1_UP_A_TREE, DOWN, "Climb down"},
    };
    for (unsigned i = 0; i < sizeof(cues) / sizeof(*cues); i++) {
        if (cues[i].room != room || !(cues[i].directions & (1u << direction))) continue;
        // Keep scenery concealed until the story uncovers or sets it up.
        if ((room == ZORK1_LIVING_ROOM && z_attr(ZORK1_TRAP_DOOR, ZORK1_ATTR_INVISIBLE)) ||
            (room == ZORK1_GRATING_CLEARING && z_attr(ZORK1_GRATING, ZORK1_ATTR_INVISIBLE))) return NULL;
        return cues[i].cue;
    }
    return NULL;
}

const char flood_warning[] = "Flood - go S";

static const char *zork1_hazard(unsigned room, unsigned *escape) {
    if (room == ZORK1_MAINTENANCE_ROOM && z_global(ZORK1_MAINTENANCE_WATER_LEVEL) >= ZORK1_FLOOD_CHEST_HIGH) {
        if (escape) *escape = 2; // South and West reach the same lobby. Paths lists South.
        return flood_warning;
    }
    return NULL;
}

const StoryScreens zork1_screens = {
    .won_title = "Zork I complete",
    .ending_scene = zork1_barrow_finished,
    .room_label = zork1_room_label,
    .hidden_link = zork1_hidden_link,
    .stateful_vertical = zork1_stateful_vertical,
    .climb_above = zork1_climb_above,
    .rope_landing = zork1_rope_landing,
    .entry_warning = zork1_entry_warning,
    .map_note = zork1_map_note,
    .hides_loops = true,
    .movement_cue = zork1_movement_cue,
    .hazard = zork1_hazard,
};
