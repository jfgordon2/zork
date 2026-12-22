#include "rules.h"
#include "ids.h"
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

// The trapdoor above the cellar (8 is up).
static bool zork1_stateful_vertical(unsigned room, unsigned direction) {
    return room == ZORK1_CELLAR && direction == GRAPH_DIR_UP;
}

static bool zork1_climb_above(unsigned room, unsigned destination) {
    return (room == ZORK1_TORCH_ROOM && destination == ZORK1_DOME_ROOM) ||
           (room == ZORK1_CAVE_BELOW_ALTAR && destination == ZORK1_ALTAR);
}

static const char *zork1_entry_warning(unsigned room, unsigned direction) {
    if (room == ZORK1_CYCLOPS_ROOM && direction == GRAPH_DIR_UP && z_global(ZORK1_CYCLOPS_PASSABLE) &&
        zork1_treasure_room_thief_attack())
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
    if (fixed_exit_destination(room, direction) == ZORK1_DOME_ROOM && zork1_player_is_ghost())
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
        if (escape) *escape = GRAPH_DIR_SOUTH; // South and West reach the same lobby. Paths lists South.
        return flood_warning;
    }
    return NULL;
}

// Passages the map draws in a fixed direction, whichever way they were walked.
static const MapPassage zork1_map_passages[] = {
    {ZORK1_KITCHEN, ZORK1_BEHIND_HOUSE, 1}, // Kitchen to Behind House.
    {ZORK1_CYCLOPS_ROOM, ZORK1_STRANGE_PASSAGE, 1},
    {ZORK1_RAINBOW_END, ZORK1_RAINBOW, 1},
    {ZORK1_FALLS, ZORK1_RAINBOW, 3},
};

// Small areas with steady geography, drawn the same way however they are explored.
static const WorldPatternRoom zork1_map_patterns[] = {
    // The house, with the Kitchen in the middle. West of House takes the spot
    // directly left of it, so the Living Room goes up and left.
    {0, ZORK1_KITCHEN, 0, 0}, {0, ZORK1_WEST_OF_HOUSE, -1, 0}, {0, ZORK1_NORTH_OF_HOUSE, 0, -1},
    {0, ZORK1_BEHIND_HOUSE, 1, 0}, {0, ZORK1_SOUTH_OF_HOUSE, 0, 1},
    {0, ZORK1_LIVING_ROOM, -1, -1},
    // The forest: Forest Path (238) and the grating's clearing to the north, with
    // Forests 2, 1, and 3 beside the path; Clearing 1 (128) to the east, then
    // Canyon View (22) and Forest 4 (221).
    {0, ZORK1_FOREST_PATH, 0, -2}, {0, ZORK1_GRATING_CLEARING, 0, -3}, {0, ZORK1_FOREST_87, -1, -2},
    {0, ZORK1_FOREST_32, 1, -2},
    {0, ZORK1_FOREST_167, 2, -2}, {0, ZORK1_CLEARING_128, 2, 0}, {0, ZORK1_CANYON_VIEW, 3, 1},
    {0, ZORK1_FOREST_221, 2, 2},
};

static const char *zork1_route_hint(unsigned room, unsigned direction) {
    return dome_descent(0, room, direction) && !z_global(ZORK1_DOME_ROPE_TIED) ? "Tie rope to railing" : NULL;
}

static const char *zork1_transfer_label(const GraphEdge *edge) {
    if (zork1_mirror_crossing(0, edge->from, edge->to)) return "Past mirror crossing";
    if (boat_launch(0, edge->from, edge->to)) return "Past launch";
    return river_drift(0, edge->from, edge->to) ? "Past drift" : NULL;
}

static const PathBlocker zork1_path_blockers[] = {
    {ZORK1_TROLL_ROOM, ZORK1_TROLL, PATH_BIT(GRAPH_DIR_EAST) | PATH_BIT(GRAPH_DIR_WEST), "Troll"},
    {ZORK1_CYCLOPS_ROOM, ZORK1_CYCLOPS, PATH_BIT(GRAPH_DIR_UP), "Cyclops"},
    {ZORK1_HADES_GATE, ZORK1_GHOSTS, PATH_BIT(GRAPH_DIR_SOUTH) | PATH_BIT(GRAPH_DIR_IN), "Spirits"},
    {ZORK1_LIVING_ROOM, ZORK1_WOODEN_DOOR, PATH_BIT(GRAPH_DIR_WEST), "Nailed shut"},
    {ZORK1_KITCHEN, ZORK1_CHIMNEY, PATH_BIT(GRAPH_DIR_DOWN), "Chimney"},
    {ZORK1_RESERVOIR_SOUTH, ZORK1_WATER_6, PATH_BIT(GRAPH_DIR_NORTH), "Deep water"},
};

// The Studio's chimney takes the lantern and at most one other item. Going up
// with nothing at all is refused too, but not for being bulky.
static const char *zork1_path_refusal(unsigned room, unsigned direction) {
    if (room != ZORK1_STUDIO || direction != GRAPH_DIR_UP) return NULL;
    unsigned first = z_child(ZORK1_PLAYER);
    if (!first) return NULL;
    unsigned second = z_sibling(first);
    bool fits = (!second || !z_sibling(second)) && z_parent(ZORK1_BRASS_LANTERN) == ZORK1_PLAYER;
    return fits ? NULL : "Too bulky";
}

const StoryScreens zork1_screens = {
    .path_refusal = zork1_path_refusal,
    .path_blockers = zork1_path_blockers,
    .path_blocker_count = sizeof zork1_path_blockers / sizeof *zork1_path_blockers,
    .won_title = "Zork I complete",
    .lost_title = "Zork I ended",
    .ending_scene = zork1_barrow_finished,
    .ending_title = "Inside the Barrow",
    .room_label = zork1_room_label,
    .map_first_room = ZORK1_WEST_OF_HOUSE,
    .map_patterns = {zork1_map_patterns, sizeof zork1_map_patterns / sizeof *zork1_map_patterns},
    .map_passages = zork1_map_passages,
    .map_passage_count = sizeof zork1_map_passages / sizeof *zork1_map_passages,
    .stateful_vertical = zork1_stateful_vertical,
    .climb_above = zork1_climb_above,
    .route_hint = zork1_route_hint,
    .transfer_label = zork1_transfer_label,
    .entry_warning = zork1_entry_warning,
    .map_note = zork1_map_note,
    .hides_loops = true,
    .movement_cue = zork1_movement_cue,
    .hazard = zork1_hazard,
};
