#include "rules.h"
#include "ids.h"
#include "../screens.h"
#include "../../chapter.h"
#include "../../room_visuals.h"
#include "../../travel_rules.h"
#include "../../zmachine.h"

// What Zork III's screens show that the other stories' don't.

static bool final_scene(unsigned room, bool won) { return room == ZORK3_TREASURY && won; }

static void zork3_scene_overlay(unsigned room, const char *response) {
    if (room == ZORK3_PUZZLE_ENTRANCE_ALT && text_has(response, "With the help of the ladder, you exit the puzzle."))
        draw_puzzle_exit_ladder();
}

static void zork3_ending_art(unsigned room, bool won, unsigned stage) {
    if (final_scene(room, won)) draw_z3_ending_cue(stage);
}

// The Treasury's ending: the mage's twin appears (step 1), then dissolves (step 2).
static unsigned zork3_animation_stage(unsigned room, bool won, const char *text, unsigned size,
                                      unsigned first, unsigned end) {
    if (!final_scene(room, won)) return 0;
    const char *twins = text_find(text, "two identical mages");
    const char *dissolve = text_find(text, "your counterpart dissolves into a mist and disappears");
    unsigned twin_at = twins ? (unsigned)(twins - text) : size;
    unsigned dissolve_at = dissolve ? (unsigned)(dissolve - text) : size;
    if (twins && twin_at >= first && twin_at < end) return 1;
    if (dissolve && dissolve_at < first) return 2;
    if (twins && twin_at < first && (!dissolve || dissolve_at >= end)) return 1;
    if (dissolve && dissolve_at < end) return 2;
    return 0;
}

// Through the closed cell door the Dungeon Master stands in the corridor.
static bool zork3_focus_name(unsigned room, unsigned object, char out[Z_NAME_MAX]) {
    if (room != ZORK3_PRISON_CELL || object != ZORK3_DUNGEON_MASTER_11 || z_attr(ZORK3_CELL_DOOR, ATTR_OPEN))
        return false;
    out[0] = 0;
    append_text(out, Z_NAME_MAX, "Dungeon Master (outside)");
    return true;
}

static const char *zork3_room_label(unsigned room, unsigned *index) {
    // Story object order keeps the numbers stable whatever order the rooms are found in.
    static const struct {
        const char *prefix;
        uint8_t rooms[10];
    } repeated_names[] = {
        {"Hallway ", {ZORK3_GUARDIANS_HALL, ZORK3_GUARDIANS_SOUTH, ZORK3_HALLWAY_113, ZORK3_HALLWAY_169,
                      ZORK3_GUARDIANS_NORTH}},
        {"Narrow Room ", {ZORK3_NARROW_ROOM_8, ZORK3_NARROW_GUARDIANS_EAST, ZORK3_NARROW_ROOM_51,
                          ZORK3_NARROW_STATUES_EAST, ZORK3_NARROW_ROOM_100, ZORK3_NARROW_ROOM_119,
                          ZORK3_NARROW_GUARDIANS_WEST, ZORK3_NARROW_STATUES_WEST, ZORK3_NARROW_ROOM_178,
                          ZORK3_NARROW_ROOM_221}},
        {"Land of Shadow ", {ZORK3_LAND_OF_SHADOW_23, ZORK3_LAND_OF_SHADOW_30, ZORK3_LAND_OF_SHADOW_63,
                             ZORK3_LAND_OF_SHADOW_69, ZORK3_LAND_OF_SHADOW_123, ZORK3_LAND_OF_SHADOW_134,
                             ZORK3_LAND_OF_SHADOW_170, ZORK3_LAND_OF_SHADOW_186}},
        {"Prison Cell ", {ZORK3_PRISON_CELL, ZORK3_PRISON_CELL_ALT, ZORK3_PRISON_CELL_ISOLATED}},
        {"Dead End ", {ZORK3_DEAD_END_86, ZORK3_MINE_DEAD_END}},
        {"Dark Place ", {ZORK3_DARK_PLACE_155, ZORK3_DARK_PLACE_177}},
    };
    for (unsigned i = 0; i < sizeof(repeated_names) / sizeof(*repeated_names); i++) {
        *index = room_list_number(repeated_names[i].rooms, sizeof(repeated_names[i].rooms), room);
        if (*index) return repeated_names[i].prefix;
    }
    // The museum's rooms are named for their year.
    for (unsigned i = 0; room && i < MUSEUM_ERA_COUNT; i++) {
        const char *site = NULL;
        if (room == museum_eras[i].technology) site = "Museum ";
        else if (room == museum_eras[i].jewel) site = "Jewel ";
        else if (room == museum_eras[i].entrance) site = "Museum Entrance ";
        else if (room == museum_eras[i].puzzle_entrance) site = "Puzzle Entrance ";
        else if (room == museum_eras[i].side_room) site = "Side Room ";
        if (site) {
            *index = museum_eras[i].year;
            return site;
        }
    }
    *index = 0;
    return NULL;
}

static bool zork3_climb_above(unsigned room, unsigned destination) {
    return (room == ZORK3_AQUEDUCT && destination == ZORK3_KEY_ROOM) ||
           (room == ZORK3_CLIFF_LEDGE && destination == ZORK3_CLIFF_TOP);
}

static const char *zork3_movement_cue(unsigned room, unsigned direction, bool dark) {
    if (direction == swim_direction(2, room)) return "Enter lake";
    if (dark) return NULL;
    if (room == ZORK3_KEY_ROOM && direction == GRAPH_DIR_DOWN) return "Manhole";
    if (room == ZORK3_WATER_SLIDE && direction == GRAPH_DIR_DOWN) return "Slide down";
    if (room == ZORK3_LAKE && direction == GRAPH_DIR_DOWN) return "Dive";
    if (room == ZORK3_UNDERWATER && direction == GRAPH_DIR_UP) return "Surface";
    return NULL;
}

const char low_air_warning[] = "Low air - surface";
const char vista_return_warning[] = "Vista return next";

static const char *zork3_hazard(unsigned room, unsigned *escape) {
    if (scenic_vista_turns_remaining(2, room) == 1) return vista_return_warning;
    if (room != ZORK3_UNDERWATER) return NULL;
    bool low_on_air = zork3_lake_air_turns_remaining() == 1;
    if (zork3_lake_roc_pending()) return low_on_air ? "Low air - roc above" : "Roc above";
    if (!low_on_air) return NULL;
    if (escape) *escape = GRAPH_DIR_UP;
    return low_air_warning;
}

// Passages the map draws in a fixed direction, whichever way they were walked.
static const MapPassage zork3_map_passages[] = {
    {ZORK3_MUSEUM_ENTRANCE_PRESENT, ZORK3_JEWEL_PRESENT, 1},
    {ZORK3_MUSEUM_ENTRANCE_PRESENT, ZORK3_TECHNOLOGY_PRESENT, 0}, // Technology Museum.
    // Both Museum Entrances have a compass alias for the same stairs.
    {ZORK3_MUSEUM_ENTRANCE_ALT, ZORK3_PUZZLE_ENTRANCE, 9},
    {ZORK3_MUSEUM_ENTRANCE_PRESENT, ZORK3_PUZZLE_ENTRANCE_ALT, 9},
};

// Small areas with steady geography, drawn the same way however they are explored.
static const WorldPatternRoom zork3_map_patterns[] = {
    // The lake. Lake Shore stays with the rooms beyond it.
    {0, ZORK3_LAKE, 0, 0}, {0, ZORK3_WEST_SHORE, -1, 0}, {0, ZORK3_SOUTH_SHORE, 0, 1},
    {0, ZORK3_SCENIC_VISTA, -1, 1},
    // The prison: Parapet (36) down to the Dungeon Entrance, corridors around the cell.
    {1, ZORK3_PRISON_CELL, 0, 0}, {1, ZORK3_NORTH_CORRIDOR, 0, -1}, {1, ZORK3_PARAPET, 0, -2},
    {1, ZORK3_EAST_CORRIDOR, 1, 0}, {1, ZORK3_WEST_CORRIDOR, -1, 0}, {1, ZORK3_SOUTH_CORRIDOR, 0, 1},
    {1, ZORK3_NARROW_CORRIDOR, 0, 2}, {1, ZORK3_DUNGEON_ENTRANCE, 0, 3},
    // The Land of Shadow, all eight rooms of it.
    {2, ZORK3_LAND_OF_SHADOW_170, -1, -1}, {2, ZORK3_LAND_OF_SHADOW_69, 0, -1},
    {2, ZORK3_LAND_OF_SHADOW_123, -1, 0}, {2, ZORK3_LAND_OF_SHADOW_134, 0, 0}, {2, ZORK3_LAND_OF_SHADOW_30, 1, 0},
    {2, ZORK3_LAND_OF_SHADOW_63, -1, 1}, {2, ZORK3_LAND_OF_SHADOW_186, 0, 1}, {2, ZORK3_LAND_OF_SHADOW_23, 0, 2},
    // Around it: Cliff Base (73) and Flathead Ocean (181) to the west, Hairpin Loop
    // (78), the Cliff, and Barren Area (112) above, and Junction (217), Creepy
    // Crawl (55), and the Foggy Room (64) to the east.
    {2, ZORK3_CLIFF_BASE, -2, -1}, {2, ZORK3_FLATHEAD_OCEAN_181, -2, 0}, {2, ZORK3_HAIRPIN_LOOP, 0, -3},
    {2, ZORK3_CLIFF_TOP, 0, -2},
    {2, ZORK3_BARREN_AREA, 1, -2}, {2, ZORK3_JUNCTION, 2, -2}, {2, ZORK3_CREEPY_CRAWL, 2, -1},
    {2, ZORK3_FOGGY_ROOM, 2, 0},
};

static const char *zork3_transfer_label(const GraphEdge *edge) {
    if (museum_time_jump(2, edge->from, edge->to)) return "Past time jump";
    if (scenic_vista_return_edge(2, edge)) return "Past timed return";
    if (cliff_rope_lift(2, edge->from, edge->to)) return "Past rope lift";
    if (prison_rotation(2, edge->from, edge->to)) return "Past cell rotation";
    return dungeon_admission(2, edge->from, edge->to) ? "Past admission" : NULL;
}

static const PathBlocker zork3_path_blockers[] = {
    {ZORK3_GREAT_DOOR, ZORK3_IRON_DOOR, PATH_BIT(GRAPH_DIR_EAST), "Rusted shut"},
    {ZORK3_SIDE_ROOM_ALT, ZORK3_STEEL_DOOR, PATH_BIT(GRAPH_DIR_EAST), "Closed"},
};

// The mirror box stands in one of the hallways that run north from the Beam
// Room. Lengthwise it shows its wooden end and leaves room to pass; turned, its
// mirrors fill the hallway.
static const char *mirror_refusal(unsigned room, unsigned direction) {
    static const uint8_t hallways[] = {
        ZORK3_BEAM_ROOM, ZORK3_HALLWAY_169, ZORK3_HALLWAY_113, ZORK3_GUARDIANS_SOUTH,
        ZORK3_GUARDIANS_HALL, ZORK3_GUARDIANS_NORTH, ZORK3_DUNGEON_ENTRANCE};
    bool north = direction == GRAPH_DIR_NORTH || direction == GRAPH_DIR_NORTHEAST || direction == GRAPH_DIR_NORTHWEST;
    bool south = direction == GRAPH_DIR_SOUTH || direction == GRAPH_DIR_SOUTHEAST || direction == GRAPH_DIR_SOUTHWEST;
    // Some exits at either end go around the mirror's hallways instead.
    if ((!north && !south) || fixed_exit_destination(room, direction)) return NULL;
    unsigned next = 0;
    for (unsigned i = 1; i < sizeof hallways; i++) {
        if (north && hallways[i - 1] == room) next = hallways[i];
        if (south && hallways[i] == room) next = hallways[i - 1];
    }
    if (!next || z_global(ZORK3_MIRROR_HALLWAY) != next) return NULL;
    unsigned angle = z_global(ZORK3_MIRROR_ANGLE);
    bool ahead = direction == GRAPH_DIR_NORTH || direction == GRAPH_DIR_SOUTH;
    if (angle % 180 == 0) return ahead ? "Wall" : NULL;
    bool panel_side = north ? angle > 180 : angle < 180;
    return ahead && panel_side && z_global(ZORK3_MIRROR_PANEL_OPEN) ? NULL : "Mirror";
}

static const char *zork3_path_refusal(unsigned room, unsigned direction) {
    if (room == ZORK3_TIMBER_ROOM && direction == GRAPH_DIR_WEST)
        return z_global(ZORK3_EMPTY_HANDED) ? NULL : "Too bulky";
    if ((room == ZORK3_PUZZLE_ENTRANCE || room == ZORK3_PUZZLE_ENTRANCE_ALT) && direction == GRAPH_DIR_DOWN)
        return z_global(ZORK3_ACTIVE_MUSEUM_YEAR) != 948 || z_global(ZORK3_PUZZLE_HOLE_BLOCKED)
            ? "Sandstone" : NULL;
    return mirror_refusal(room, direction);
}

const StoryScreens zork3_screens = {
    .path_refusal = zork3_path_refusal,
    .path_blockers = zork3_path_blockers,
    .path_blocker_count = sizeof zork3_path_blockers / sizeof *zork3_path_blockers,
    .won_title = "Zork III complete",
    .lost_title = "Timeline ended",
    .scene_overlay = zork3_scene_overlay,
    .ending_art = zork3_ending_art,
    .animation_stage = zork3_animation_stage,
    .focus_name = zork3_focus_name,
    .room_label = zork3_room_label,
    .map_first_room = ZORK3_ENDLESS_STAIR,
    .map_patterns = {zork3_map_patterns, sizeof zork3_map_patterns / sizeof *zork3_map_patterns},
    .map_passages = zork3_map_passages,
    .map_passage_count = sizeof zork3_map_passages / sizeof *zork3_map_passages,
    .puzzle_label = "Royal Puzzle",
    .climb_above = zork3_climb_above,
    .transfer_label = zork3_transfer_label,
    .movement_cue = zork3_movement_cue,
    .hazard = zork3_hazard,
};
