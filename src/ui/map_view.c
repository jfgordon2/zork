#include "map_view.h"

#include <stddef.h>

#include "../audio.h"
#include "../chapter.h"
#include "../iwram.h"
#include "../story/attributes.h"
#include "../story/zork1/ids.h"
#include "../story/zork2/ids.h"
#include "../story/zork3/ids.h"
#include "../text.h"
#include "../travel_rules.h"
#include "../video.h"
#include "../zmachine.h"
#include "route_warnings.h"
#include "theme.h"
#include "ui_state.h"
#include "widgets.h"

unsigned map_room;
WorldNode world_nodes[WORLD_NODE_CAP];
unsigned world_count;
int16_t world_cx, world_cy;
uint8_t world_selected;
bool world_ready;
static uint8_t map_return_room;
static uint16_t map_return_key;
uint8_t world_route_rooms[WORLD_ROUTE_CAP];
uint8_t world_route_directions[WORLD_ROUTE_CAP] IWRAM_DATA;
unsigned world_route_len;
uint8_t world_route_direction;
uint8_t route_destination IWRAM_DATA;

static unsigned carousel_spoke(unsigned destination) {
    for (unsigned direction = 0; direction < 8; direction++) {
        const uint8_t *exit;
        if (z_property(ZORK2_CAROUSEL, path_properties[direction], &exit) == 1 &&
            exit[0] == destination)
            return direction;
    }
    return WORLD_MAP_NO_LINK;
}


unsigned available_travel_destination(unsigned room, unsigned direction) {
    unsigned destination = known_travel_destination(here.chapter, room, direction);
    if (destination && (stateful_passage_destination(here.chapter, room, direction) ||
        world_graph_direction_is_consistent(&graph, room, direction, destination)))
        return destination;
    return 0;
}

static unsigned map_passage_direction(unsigned from, unsigned to) {
    static const struct { uint8_t chapter, from, to, direction; } passages[] = {
        {0, ZORK1_KITCHEN, ZORK1_BEHIND_HOUSE, 1},                       // Kitchen to Behind House.
        {0, ZORK1_CYCLOPS_ROOM, ZORK1_STRANGE_PASSAGE, 1},
        {0, ZORK1_RAINBOW_END, ZORK1_RAINBOW, 1},
        {0, ZORK1_FALLS, ZORK1_RAINBOW, 3},
        {1, ZORK2_TINY_ROOM, ZORK2_DREARY_ROOM, 0},                      // Tiny Room to Dreary Room.
        {1, ZORK2_COBWEBBY_CORRIDOR, ZORK2_LAVA_TUBE, 0},                // Cobwebby Corridor to Lava Tube.
        {1, ZORK2_LOW_ROOM, ZORK2_MACHINE_ROOM, 1},
        {1, ZORK2_LOW_ROOM, ZORK2_TEA_ROOM, 5},
        {1, ZORK2_DEPOSITORY, ZORK2_EAST_TELLER, 1},
        {1, ZORK2_DEPOSITORY, ZORK2_WEST_TELLER, 3},
        {2, ZORK3_MUSEUM_ENTRANCE_PRESENT, ZORK3_JEWEL_PRESENT, 1},
        {2, ZORK3_MUSEUM_ENTRANCE_PRESENT, ZORK3_TECHNOLOGY_PRESENT, 0}, // Technology Museum.
        // Both Museum Entrances have a compass alias for the same stairs.
        {2, ZORK3_MUSEUM_ENTRANCE_ALT, ZORK3_PUZZLE_ENTRANCE, 9},
        {2, ZORK3_MUSEUM_ENTRANCE_PRESENT, ZORK3_PUZZLE_ENTRANCE_ALT, 9},
    };
    for (unsigned i = 0; i < sizeof(passages) / sizeof(*passages); i++) {
        if (passages[i].chapter != here.chapter) continue;
        if (passages[i].from == from && passages[i].to == to) return passages[i].direction;
        if (passages[i].to == from && passages[i].from == to)
            return world_graph_opposite(passages[i].direction);
    }
    return GRAPH_DIR_OTHER;
}

unsigned map_edge_direction(const GraphEdge *edge) {
    unsigned command_direction = edge->dir_flags & GRAPH_DIRECTION_MASK;
    if (observed_transfer(here.chapter, edge)) return WORLD_MAP_TRANSFER_LINK;
    unsigned hatch = trapdoor_direction(here.chapter, edge->from, edge->to);
    if (hatch != GRAPH_DIR_OTHER) return hatch;
    if (here.chapter == 0 && edge->to != ZORK1_BAT_ROOM && command_direction < GRAPH_DIR_OTHER &&
        fixed_exit_destination(edge->from, command_direction) == ZORK1_BAT_ROOM)
        return WORLD_MAP_NO_LINK;
    // The recorded command can be random while the endpoints have fixed positions.
    if (carousel_room(here.chapter, edge->from)) return carousel_spoke(edge->to);
    if (carousel_room(here.chapter, edge->to)) {
        unsigned spoke = carousel_spoke(edge->from);
        return spoke == WORLD_MAP_NO_LINK ? spoke : world_graph_opposite(spoke);
    }
    if (angled_room_number(here.chapter, edge->from) && (!edge->to || angled_room_number(here.chapter, edge->to)))
        return WORLD_MAP_HISTORY_LINK;
    unsigned direction = map_passage_direction(edge->from, edge->to);
    // Display direction is independent of the command that connects the rooms.
    if (direction != GRAPH_DIR_OTHER) return direction;
    return command_direction == GRAPH_DIR_OTHER ? WORLD_MAP_NO_LINK :
           canonical_traversal_direction(here.chapter, edge->from, command_direction, edge->to);
}

unsigned map_connection_style(const GraphEdge *edge) {
    if (observed_transfer(here.chapter, edge)) return MAP_STYLE_TRANSFER;
    if (angled_room_number(here.chapter, edge->from) && angled_room_number(here.chapter, edge->to))
        return MAP_STYLE_CONDITIONAL;
    unsigned direction = edge->dir_flags & GRAPH_DIRECTION_MASK;
    if (here.chapter == 1 && edge->from == ZORK2_LOW_ROOM)
        direction = canonical_traversal_direction(here.chapter, edge->from, direction, edge->to);
    unsigned known = known_travel_destination(here.chapter, edge->from, direction);
    if (known && known != edge->to)
        return carousel_room(here.chapter, edge->from) ? MAP_STYLE_CONDITIONAL : MAP_STYLE_NONE;
    if (!known || ((edge->dir_flags & GRAPH_CONDITIONAL) &&
                   available_travel_destination(edge->from, direction) != edge->to))
        return MAP_STYLE_CONDITIONAL;
    if (bank_teller_connection(here.chapter, edge->from, edge->to))
        return available_travel_destination(edge->to, direction) == edge->from
            ? MAP_STYLE_TWO_WAY : MAP_STYLE_ONE_WAY;
    if (volcano_escape(here.chapter, edge->from, edge->to) || zork1_maze_descent(here.chapter, edge->from, direction) ||
        dome_descent(here.chapter, edge->from, direction) || altar_descent(here.chapter, edge->from, direction))
        return MAP_STYLE_ONE_WAY;
    if ((edge->dir_flags & GRAPH_ONE_WAY) &&
        available_travel_destination(edge->to, world_graph_opposite(direction)) != edge->from)
        return MAP_STYLE_ONE_WAY;
    return edge->dir_flags & GRAPH_UNRETURNED ? MAP_STYLE_UNRETURNED : MAP_STYLE_TWO_WAY;
}

// The map asks for each connection's display direction and line style many times
// per rebuild (layout, up/down markers, drawing). Both depend only on the story and
// the graph, which cannot change while the map is open, so the map screen remembers
// them per graph edge until the next rebuild.
// Direction (low four bits, at most 15) and style (bits 4-6) share one byte per
// edge to fit in EWRAM; 0xff marks an edge not worked out since the last rebuild.
enum { MAP_EDGE_UNKNOWN = 0xff };
static uint8_t map_edge_memo[GRAPH_EDGE_CAP];
static bool map_edge_memo_ready;

static void map_edge_memo_reset(void) {
    for (unsigned i = 0; i < GRAPH_EDGE_CAP; i++) map_edge_memo[i] = MAP_EDGE_UNKNOWN;
    map_edge_memo_ready = true;
}

// The packed direction and style of a stored graph edge, worked out once per
// rebuild; MAP_EDGE_UNKNOWN for a temporary edge or when the map is not open
// (the story may have moved on), so callers compute those directly.
static unsigned map_edge_memo_entry(const GraphEdge *edge) {
    uintptr_t at = (uintptr_t)edge, first = (uintptr_t)graph.edges;
    if (!map_edge_memo_ready || nav.screen != MAP || at < first ||
        at >= (uintptr_t)(graph.edges + graph.count)) return MAP_EDGE_UNKNOWN;
    uint8_t *entry = &map_edge_memo[edge - graph.edges];
    if (*entry == MAP_EDGE_UNKNOWN)
        *entry = (uint8_t)(map_edge_direction(edge) | map_connection_style(edge) << 4);
    return *entry;
}

static unsigned cached_map_edge_direction(const GraphEdge *edge) {
    unsigned entry = map_edge_memo_entry(edge);
    return entry == MAP_EDGE_UNKNOWN ? map_edge_direction(edge) : entry & 15;
}

static unsigned cached_map_connection_style(const GraphEdge *edge) {
    unsigned entry = map_edge_memo_entry(edge);
    return entry == MAP_EDGE_UNKNOWN ? map_connection_style(edge) : entry >> 4;
}

bool world_node_present(unsigned room) {
    for (unsigned i = 0; i < world_count; i++) if (world_nodes[i].room == room) return true;
    return false;
}

unsigned world_node_index(unsigned room) {
    for (unsigned i = 0; i < world_count; i++) if (world_nodes[i].room == room) return i;
    return world_count;
}

static void build_angled_map(unsigned root) {
    // Stable schematic slots hide rooms the player has yet to discover.
    world_count = 0;
    for (unsigned i = 0; i < sizeof(zork2_angled_rooms); i++) {
        unsigned room = zork2_angled_rooms[i];
        bool seen = room_seen(room);
        if (!seen && room != root) continue;
        world_nodes[world_count++] = (WorldNode){
            (int16_t)(i % 3), (int16_t)(i / 3), (uint8_t)room, 0, 0, !seen, 0
        };
    }
}

// Unvisited rooms with a live exit from an explored room. Rebuilt with the map.
static uint8_t map_frontier_exits[VISITED_BYTES];

// Small areas with steady geography, drawn the same way however they are explored.
WorldPatterns map_patterns(void) {
    static const WorldPatternRoom zork1[] = {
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
    static const WorldPatternRoom zork2[] = {
        // The bank: viewing rooms above the tellers, the Chairman's Office (49) and
        // Bank Entrance (92) below the Safety Depository.
        {0, ZORK2_DEPOSITORY, 0, 0}, {0, ZORK2_WEST_TELLER, -1, 0}, {0, ZORK2_EAST_TELLER, 1, 0},
        {0, ZORK2_WEST_VIEWING_ROOM, -1, -1}, {0, ZORK2_EAST_VIEWING_ROOM, 1, -1}, {0, ZORK2_CHAIRMANS_OFFICE, 0, 1},
        {0, ZORK2_BANK_ENTRANCE, 0, 2},
    };
    static const WorldPatternRoom zork3[] = {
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
    static const WorldPatterns patterns[CHAPTERS] = {
        {zork1, sizeof zork1 / sizeof *zork1}, {zork2, sizeof zork2 / sizeof *zork2},
        {zork3, sizeof zork3 / sizeof *zork3},
    };
    return patterns[here.chapter];
}

static void build_standard_map(void) {
    WorldPatterns patterns = map_patterns();
    // Always begin in the same room, whichever one is being viewed, so L and R move
    // the view without rearranging the map. The Carousel goes first once seen, since
    // its spokes have fixed bearings.
    static const uint8_t first_rooms[CHAPTERS] = {64, 51, 211}; // Where each story begins.
    unsigned start = carousel_room(here.chapter, ZORK2_CAROUSEL) && room_seen(ZORK2_CAROUSEL)
        ? ZORK2_CAROUSEL : first_rooms[here.chapter];
    world_count = world_map_layout(&graph, start, patterns, world_nodes, WORLD_NODE_CAP,
                                   cached_map_edge_direction);
    if (map_room && world_node_index(map_room) == world_count) world_count = 0;
    if (!world_count) {
        unsigned fallback = map_room ? map_room : here.room_object;
        world_nodes[world_count++] = (WorldNode){0, 0, (uint8_t)fallback, 0, 0,
                                                 (bool)!room_seen(fallback), 0};
    }
    for (unsigned room = 1; room < 256; room++) {
        if (!room_seen(room)) continue;
        unsigned index = world_node_index(room);
        if (index == world_count) continue;
        // Some Up/Down/In/Out exits, like the kitchen window, are drawn sideways.
        for (unsigned direction = 0; direction < GRAPH_DIR_OTHER; direction++) {
            unsigned destination = known_travel_destination(here.chapter, room, direction);
            if (!destination || room_seen(destination)) continue;
            if (available_travel_destination(room, direction) != destination) continue;
            map_frontier_exits[destination >> 3] |= 1u << (destination & 7);
            if (world_node_present(destination)) continue;
            GraphEdge exit = {(uint8_t)room, (uint8_t)direction, (uint8_t)destination};
            unsigned mapped = map_edge_direction(&exit);
            if (mapped >= 8) continue;
            if (world_count == WORLD_NODE_CAP) continue;
            int16_t x, y;
            world_map_free_spot(world_nodes, world_count, patterns, &world_nodes[index], mapped,
                                destination, &x, &y);
            world_nodes[world_count++] = (WorldNode){x, y, (uint8_t)destination, 0, (uint8_t)room, true,
                                                     world_nodes[index].area};
        }
    }
    world_map_separate_areas(world_nodes, world_count);
}

// Live Up/Down/In/Out exits of explored rooms, gathered once per rebuild. A room
// reached by a one-way vertical exit the player has not walked (Zork I's Maze 11
// Up to Maze 5, say) has no recorded link back, so the map points back along
// these. If the list ever fills, the map just misses some of those back-links.
enum { MAP_LIVE_VERTICAL_CAP = 48 };
typedef struct { uint8_t from, to, direction; } LiveVerticalExit;
static LiveVerticalExit map_live_vertical[MAP_LIVE_VERTICAL_CAP];
static unsigned map_live_vertical_count;

static void collect_live_vertical_exits(void) {
    // Every explored room, not just this layout: the room a one-way exit leaves
    // from may not be connected to the room being viewed.
    map_live_vertical_count = 0;
    for (unsigned room = 1; room < 256; room++) {
        if (!room_seen(room)) continue;
        for (unsigned direction = 8; direction < 12; direction++) {
            unsigned destination = available_travel_destination(room, direction);
            if (!destination) continue;
            if (!room_seen(destination))
                map_frontier_exits[destination >> 3] |= 1u << (destination & 7);
            if (map_live_vertical_count == MAP_LIVE_VERTICAL_CAP) continue;
            GraphEdge exit = {(uint8_t)room, (uint8_t)direction, (uint8_t)destination};
            if (map_edge_direction(&exit) != direction) continue;
            map_live_vertical[map_live_vertical_count++] =
                (LiveVerticalExit){(uint8_t)room, (uint8_t)destination, (uint8_t)direction};
        }
    }
}

// Up/down/in/out markers (node flags bits 0-3) are only drawn for rooms on
// screen, so each room's are worked out the first time it is needed.
static uint8_t world_ports_known[(WORLD_NODE_CAP + 7) / 8];

unsigned world_node_ports(unsigned index) {
    if (index >= world_count) return 0;
    uint8_t bit = (uint8_t)(1u << (index & 7));
    if (!(world_ports_known[index >> 3] & bit)) {
        world_ports_known[index >> 3] |= bit;
        uint8_t ports = 0;
        if (!world_nodes[index].frontier)
            for (unsigned b = 0; b < 4; b++)
                if (vertical_exit(world_nodes[index].room, 8 + b)) ports |= (uint8_t)(1u << b);
        world_nodes[index].flags |= ports;
    }
    return world_nodes[index].flags & 15;
}

void build_world_view(void) {
    map_edge_memo_reset();
    for (unsigned i = 0; i < sizeof map_frontier_exits; i++) map_frontier_exits[i] = 0;
    unsigned root = map_room ? map_room : here.room_object;
    if (angled_room_number(here.chapter, root)) build_angled_map(root);
    else build_standard_map();
    uint8_t item_rooms[VISITED_BYTES] = {0};
    for (unsigned item = 1; item < ITEM_ROOM_COUNT; item++) {
        unsigned room = world.last_seen_item_room[item];
        if (room) item_rooms[room >> 3] |= 1u << (room & 7);
    }
    for (unsigned i = 0; i < world_count; i++) {
        unsigned room = world_nodes[i].room;
        if (!room_seen(room)) world_nodes[i].frontier = true;
        world_nodes[i].flags = !world_nodes[i].frontier &&
            (item_rooms[room >> 3] & (1u << (room & 7))) ? WORLD_NODE_ITEMS : 0;
    }
    for (unsigned i = 0; i < sizeof world_ports_known; i++) world_ports_known[i] = 0;
    collect_live_vertical_exits();
}

static void numbered_room_label(char out[Z_NAME_MAX], const char *prefix, unsigned index) {
    char digits[8];
    number(digits, index);
    out[0] = 0;
    append_text(out, Z_NAME_MAX, prefix);
    append_text(out, Z_NAME_MAX, digits);
}

static bool distinct_room_label(uint8_t room, char out[Z_NAME_MAX]) {
    unsigned index = here.chapter == 0 ? maze_room_index(here.chapter, room) : angled_room_number(here.chapter, room);
    if (index) {
        numbered_room_label(out, here.chapter == 0 ? "Maze " : "Angled ", index);
        return true;
    }

    // Use story object order so numbers stay stable regardless of discovery order.
    static const struct {
        uint8_t chapter;
        const char *prefix;
        uint8_t rooms[10];
    } repeated_names[] = {
        {0, "Forest ", {ZORK1_FOREST_32, ZORK1_FOREST_87, ZORK1_FOREST_167, ZORK1_FOREST_221}},
        {0, "Coal Mine ", {ZORK1_COAL_MINE_3, ZORK1_COAL_MINE_90, ZORK1_COAL_MINE_112, ZORK1_COAL_MINE_173}},
        {0, "Frigid River ", {ZORK1_FRIGID_RIVER_37, ZORK1_FRIGID_RIVER_45, ZORK1_FRIGID_RIVER_53,
                              ZORK1_FRIGID_RIVER_174, ZORK1_FRIGID_RIVER_182}},
        {0, "Cave ", {ZORK1_TINY_CAVE, ZORK1_CAVE_BELOW_ALTAR}},
        {0, "Clearing ", {ZORK1_CLEARING_128, ZORK1_GRATING_CLEARING}},
        {0, "Dead End ", {ZORK1_DEAD_END_141, ZORK1_DEAD_END_143, ZORK1_DEAD_END_147, ZORK1_DEAD_END_153,
                          ZORK1_DEAD_END_156}},
        {2, "Hallway ", {ZORK3_GUARDIANS_HALL, ZORK3_GUARDIANS_SOUTH, ZORK3_HALLWAY_113, ZORK3_HALLWAY_169,
                         ZORK3_GUARDIANS_NORTH}},
        {2, "Narrow Room ", {ZORK3_NARROW_ROOM_8, ZORK3_NARROW_GUARDIANS_EAST, ZORK3_NARROW_ROOM_51,
                             ZORK3_NARROW_STATUES_EAST, ZORK3_NARROW_ROOM_100, ZORK3_NARROW_ROOM_119,
                             ZORK3_NARROW_GUARDIANS_WEST, ZORK3_NARROW_STATUES_WEST, ZORK3_NARROW_ROOM_178,
                             ZORK3_NARROW_ROOM_221}},
        {2, "Land of Shadow ", {ZORK3_LAND_OF_SHADOW_23, ZORK3_LAND_OF_SHADOW_30, ZORK3_LAND_OF_SHADOW_63,
                                ZORK3_LAND_OF_SHADOW_69, ZORK3_LAND_OF_SHADOW_123, ZORK3_LAND_OF_SHADOW_134,
                                ZORK3_LAND_OF_SHADOW_170, ZORK3_LAND_OF_SHADOW_186}},
        {2, "Prison Cell ", {ZORK3_PRISON_CELL, ZORK3_PRISON_CELL_ALT, ZORK3_PRISON_CELL_ISOLATED}},
        {2, "Dead End ", {ZORK3_DEAD_END_86, ZORK3_MINE_DEAD_END}},
        {2, "Dark Place ", {ZORK3_DARK_PLACE_155, ZORK3_DARK_PLACE_177}},
    };
    for (unsigned i = 0; i < sizeof(repeated_names) / sizeof(*repeated_names); i++) {
        if (repeated_names[i].chapter != here.chapter) continue;
        unsigned index = room_list_number(repeated_names[i].rooms, sizeof(repeated_names[i].rooms), room);
        if (index) {
            numbered_room_label(out, repeated_names[i].prefix, index);
            return true;
        }
    }
    if (here.chapter == 0) {
        const char *name = NULL;
        switch (room) {
            case ZORK1_WHITE_CLIFFS_BEACH: name = "White Cliffs North"; break;
            case ZORK1_WHITE_CLIFFS_SHORE: name = "White Cliffs South"; break;
            case ZORK1_MIRROR_NORTH: name = "Mirror North"; break;
            case ZORK1_MIRROR_SOUTH: name = "Mirror South"; break;
        }
        if (name) {
            out[0] = 0;
            append_text(out, Z_NAME_MAX, name);
            return true;
        }
    } else if (here.chapter == 2 && room) {
        for (unsigned i = 0; i < sizeof(museum_eras) / sizeof(*museum_eras); i++) {
            const char *site = NULL;
            if (room == museum_eras[i].technology) site = "Museum ";
            else if (room == museum_eras[i].jewel) site = "Jewel ";
            else if (room == museum_eras[i].entrance) site = "Museum Entrance ";
            else if (room == museum_eras[i].puzzle_entrance) site = "Puzzle Entrance ";
            else if (room == museum_eras[i].side_room) site = "Side Room ";
            if (site) {
                numbered_room_label(out, site, museum_eras[i].year);
                return true;
            }
        }
    }
    return false;
}

void world_label(uint8_t room, char out[Z_NAME_MAX]) {
    if (distinct_room_label(room, out)) return;
    if (here.chapter == 2 && room == ZORK3_ROYAL_PUZZLE_ROOM) {
        out[0] = 0;
        append_text(out, Z_NAME_MAX, "Royal Puzzle");
    } else {
        story_name(here.chapter, room, out);
    }
}

const char *current_room_label(char out[Z_NAME_MAX]) {
    if (here.dark) return "Darkness";
    return distinct_room_label((uint8_t)here.room_object, out) ? out : here.room_name;
}

static unsigned inverse_vertical_exit(unsigned focus, unsigned direction) {
    unsigned opposite = world_graph_opposite(direction);
    for (unsigned i = graph.count; i > 0; i--) {
        const GraphEdge *edge = &graph.edges[i - 1];
        if (edge->to == focus && cached_map_edge_direction(edge) == opposite &&
            cached_map_connection_style(edge) != MAP_STYLE_NONE)
            return edge->from;
    }
    return 0;
}

unsigned vertical_exit(unsigned focus, unsigned direction) {
    // A room we have never entered has no known exits; only the edge we came
    // through is usable, so a ? room cannot lead to another ? room.
    if (here.chapter == 0 && focus == ZORK1_CELLAR && direction == 8)
        return stateful_passage_destination(here.chapter, focus, direction);
    if (!room_seen(focus)) return inverse_vertical_exit(focus, direction);
    for (unsigned i = graph.count; i > 0; i--) {
        const GraphEdge *edge = &graph.edges[i - 1];
        if (edge->from == focus && edge->to && cached_map_edge_direction(edge) == direction &&
            cached_map_connection_style(edge) != MAP_STYLE_NONE)
            return edge->to;
    }
    unsigned room = inverse_vertical_exit(focus, direction);
    if (room) return room;
    unsigned destination = available_travel_destination(focus, direction);
    if (destination) {
        GraphEdge exit = {(uint8_t)focus, (uint8_t)direction, (uint8_t)destination};
        if (map_edge_direction(&exit) == direction) return destination;
    }
    // An explored room whose live exit leads here (an unwalked one-way Up or Down).
    unsigned opposite = world_graph_opposite(direction);
    for (unsigned i = 0; i < map_live_vertical_count; i++)
        if (map_live_vertical[i].to == focus && map_live_vertical[i].direction == opposite)
            return map_live_vertical[i].from;
    return 0;
}

static bool map_can_return(uint16_t key) {
    return !room_seen(world_selected) && map_return_room && key == map_return_key;
}

unsigned map_vertical_destination(uint16_t key) {
    if (map_can_return(key)) return map_return_room;
    unsigned first = key == KEY_L ? 8 : 9;
    unsigned second = key == KEY_L ? 11 : 10;
    unsigned focus = world_selected ? world_selected : map_room;
    if (!focus) return 0;
    unsigned room = vertical_exit(focus, first);
    if (room) return room;
    return vertical_exit(focus, second);
}

static const char *map_above_label(unsigned destination) {
    unsigned focus = world_selected ? world_selected : map_room;
    if ((here.chapter == 0 && ((focus == ZORK1_TORCH_ROOM && destination == ZORK1_DOME_ROOM) ||
                          (focus == ZORK1_CAVE_BELOW_ALTAR && destination == ZORK1_ALTAR))) ||
        (here.chapter == 2 && ((focus == ZORK3_AQUEDUCT && destination == ZORK3_KEY_ROOM) ||
                          (focus == ZORK3_CLIFF_LEDGE && destination == ZORK3_CLIFF_TOP))))
        return "Above";
    return "Up";
}

void map_select_room(unsigned room) {
    map_return_room = 0;
    map_return_key = 0;
    map_room = room;
    world_selected = (uint8_t)room;
    world_ready = false;
}

static void map_select_room_from(unsigned room, unsigned from, uint16_t back) {
    map_select_room(room);
    map_return_room = (uint8_t)from;
    map_return_key = back;
}

static void map_update_focus(void) {
    unsigned best = world_count;
    int best_distance = 0x7fffffff;
    for (unsigned i = 0; i < world_count; i++) {
        int dx = world_nodes[i].x - world_cx;
        int dy = world_nodes[i].y - world_cy;
        int distance = dx * dx + dy * dy;
        if (distance < best_distance ||
            (distance == best_distance && best < world_count &&
             world_nodes[i].room < world_nodes[best].room)) {
            best = i;
            best_distance = distance;
        }
    }
    if (best < world_count) world_selected = world_nodes[best].room;
}

void map_move_cursor(int dx, int dy) {
    unsigned focus = world_node_index(world_selected);
    if (focus == world_count || !world_map_can_move(world_nodes, world_count, world_nodes[focus].area,
                                                    world_cx, world_cy, dx, dy)) return;
    world_cx = (int16_t)(world_cx + dx);
    world_cy = (int16_t)(world_cy + dy);
    map_update_focus();
}

uint8_t route_path_destination(unsigned room, unsigned direction) {
    unsigned destination = available_travel_destination(room, direction);
    // An unexplored room can be reached as the final stop via a live exit only.
    return room_seen(destination) || (destination == route_destination && room_seen(room))
        ? destination : 0;
}

bool verified_route_edge(const GraphEdge *edge) {
    unsigned direction = edge->dir_flags & GRAPH_DIRECTION_MASK;
    if (!edge->to) return !stateful_passage_destination(here.chapter, edge->from, direction);
    if (observed_transfer(here.chapter, edge)) return false;
    // Use live exits for teller returns and known one-way descents.
    if ((edge->dir_flags & GRAPH_ONE_WAY) &&
        (bank_teller_connection(here.chapter, edge->from, edge->to) ||
         volcano_escape(here.chapter, edge->from, edge->to) ||
         dome_descent(here.chapter, edge->from, direction) || altar_descent(here.chapter, edge->from, direction)))
        return false;
    if (!room_seen(edge->to) || known_travel_destination(here.chapter, edge->from, direction) != edge->to)
        return false;
    return !(edge->dir_flags & GRAPH_CONDITIONAL) || available_travel_destination(edge->from, direction);
}

static uint8_t visited_path_with_dome_rope(unsigned room, unsigned direction) {
    if (dome_descent(here.chapter, room, direction))
        return room_seen(ZORK1_TORCH_ROOM) ? ZORK1_TORCH_ROOM : 0;
    return route_path_destination(room, direction);
}

static bool verified_route_edge_with_dome_rope(const GraphEdge *edge) {
    return !dome_descent(here.chapter, edge->from, edge->dir_flags & GRAPH_DIRECTION_MASK) &&
           verified_route_edge(edge);
}

void refresh_route_guidance(void) {
    world_route_len = 0;
    if (route_destination == here.room_object) route_destination = 0;
    if (route_destination) {
        world_route_len = world_graph_path(&graph, here.room_object, route_destination,
                                           world_route_directions, world_route_rooms,
                                           sizeof(world_route_directions), false, 0,
                                           route_path_destination, verified_route_edge);
        if (!world_route_len && here.chapter == 0 && !z_global(ZORK1_DOME_ROPE_TIED) &&
            room_seen(ZORK1_DOME_ROOM) && room_seen(ZORK1_TORCH_ROOM) && dome_rope_available(here.chapter)) {
            world_route_len = world_graph_path(&graph, here.room_object, route_destination,
                                               world_route_directions, world_route_rooms,
                                               sizeof(world_route_directions), false, 0,
                                               visited_path_with_dome_rope, verified_route_edge_with_dome_rope);
        }
        unsigned vista_turns = scenic_vista_turns_remaining(here.chapter, here.room_object);
        if (vista_turns && world_route_len >= vista_turns) world_route_len = 0;
        if (world_route_len) world_route_direction = world_route_directions[0];
    }
}

bool map_can_mark(void) {
    return world_selected && world_selected != here.room_object &&
           (room_seen(world_selected) || world_selected == route_destination ||
            (world_ready && (map_frontier_exits[world_selected >> 3] & (1u << (world_selected & 7)))));
}

static unsigned map_direction_between(unsigned from, unsigned to) {
    for (unsigned direction = 0; direction < GRAPH_DIR_OTHER; direction++)
        if (available_travel_destination(from, direction) == to &&
            canonical_traversal_direction(here.chapter, from, direction, to) == direction)
            return direction;
    return GRAPH_DIR_OTHER;
}

bool map_maze_directions(char cue[32]) {
    if (world_selected == here.room_object || !room_seen(world_selected) ||
        !(maze_room_index(here.chapter, here.room_object) || maze_room_index(here.chapter, world_selected)))
        return false;
    static const char *const short_names[] = {
        "N", "E", "S", "W", "NE", "SE", "SW", "NW", "Up", "Down", "In", "Out"
    };
    unsigned go = map_direction_between(here.room_object, world_selected);
    unsigned back = map_direction_between(world_selected, here.room_object);
    cue[0] = 0;
    if (go != GRAPH_DIR_OTHER) {
        append_text(cue, 32, "Go ");
        append_text(cue, 32, short_names[go]);
    }
    if (back != GRAPH_DIR_OTHER) {
        append_text(cue, 32, *cue ? "  Back " : "Back ");
        append_text(cue, 32, short_names[back]);
    }
    return *cue != 0;
}

const char *map_transfer_hint(void) {
    if (world_selected == here.room_object) return NULL;
    for (unsigned i = graph.count; i > 0; i--) {
        const GraphEdge *edge = &graph.edges[i - 1];
        if (!((edge->from == here.room_object && edge->to == world_selected) ||
              (edge->to == here.room_object && edge->from == world_selected)) || !observed_transfer(here.chapter, edge))
            continue;
        if (bank_portal(here.chapter, edge->from, edge->to)) return "Past portal";
        if (banker_escort(here.chapter, edge->from, edge->to)) return "Past banker escort";
        if (museum_time_jump(here.chapter, edge->from, edge->to)) return "Past time jump";
        if (scenic_vista_return_edge(here.chapter, edge)) return "Past timed return";
        if (cliff_rope_lift(here.chapter, edge->from, edge->to)) return "Past rope lift";
        if (prison_rotation(here.chapter, edge->from, edge->to)) return "Past cell rotation";
        if (dungeon_admission(here.chapter, edge->from, edge->to)) return "Past admission";
        if (zork1_mirror_crossing(here.chapter, edge->from, edge->to)) return "Past mirror crossing";
        if (cage_transfer(here.chapter, edge->from, edge->to))
            return edge->from == ZORK2_GAS_CAGE ? "Past cage rescue" : "Past cage trap";
        if (river_drift(here.chapter, edge->from, edge->to)) return "Past drift";
        return "Past ride";
    }
    return NULL;
}

const char *path_entry_warning(unsigned room, unsigned direction) {
    if (here.chapter == 0 && room == ZORK1_CYCLOPS_ROOM && direction == 8 &&
        z_global(ZORK1_CYCLOPS_PASSABLE) && z_treasure_room_thief_attack())
        return "Danger ahead";
    return NULL;
}

void draw_map(void) {
    // The layout only changes when the map opens or L/R loads another room; panning
    // just moves the cursor, so reuse the rooms built last time.
    if (!world_ready) {
        build_world_view();
        unsigned index = world_node_index(map_room ? map_room : here.room_object);
        if (index < world_count) {
            world_cx = world_nodes[index].x;
            world_cy = world_nodes[index].y;
            world_selected = world_nodes[index].room;
        } else {
            world_cx = world_cy = 0;
        }
        map_update_focus();
        world_ready = true;
    }
    for (unsigned i = 0; i < world_count; i++)
        if (world_map_node_visible(&world_nodes[i], (int16_t)(world_cx - 1), (int16_t)(world_cy - 1)))
            world_node_ports(i);
    const char *preparation = route_light_hint();
    if (!preparation) preparation = route_rope_hint();
    unsigned escape;
    const char *warning = room_hazard_warning(&escape);
    draw_world_map(&graph, world_nodes, world_count, (int16_t)(world_cx - 1),
                   (int16_t)(world_cy - 1), world_selected, (uint8_t)here.room_object,
                   world_label, cached_map_edge_direction, cached_map_connection_style, (uint8_t)here.room_object,
                   world_route_rooms, world_route_directions,
                   preparation || (warning && escape == GRAPH_DIR_OTHER) ? 0 : world_route_len);
    if (!warning) warning = wide_ledge_warning();
    if (!warning && !preparation && world_route_len)
        warning = path_entry_warning(here.room_object, world_route_direction);
    header(angled_room_number(here.chapter, map_room) ? "Maze history" : "Explored rooms", "Story");
    char cue[32], destination[Z_NAME_MAX];
    const char *status = warning ? warning : preparation;
    if (!status && (!route_destination || (route_destination == world_selected &&
         world_route_len == 1)) && map_maze_directions(cue)) {
        status = cue;
    } else if (!status && route_destination) {
        status = "No known route";
        if (world_route_len && room_seen(route_destination)) {
            world_label(route_destination, destination);
            status = destination;
        } else if (world_route_len) status = "?";
    } else if (!status) {
        if (here.chapter == 0 && world_selected == ZORK1_CELLAR && !trapdoor_open() &&
            world_graph_destination(&graph, ZORK1_LIVING_ROOM, 9) == ZORK1_CELLAR)
            status = "Hatch return blocked";
        else status = map_transfer_hint();
    }
    if (status) {
        int divider = 233 - label_width("Story") - 6;
        fill(divider, 3, 1, 9, UI_LINE);
        int width = label_width(status);
        int right = divider - 5;
        Color color = warning ? UI_WARNING : UI_BACK;
        if (width <= right - 86) label(right - width, 4, status, color);
        else paragraph(86, 4, right - 86, 1, status, color);
    }
    unsigned up_room = map_vertical_destination(KEY_L);
    FOOTER(
        {DPAD_KEYS, "Move", 0},
        {KEY_L, map_above_label(up_room), DIM_IF(!up_room, KEY_L)},
        {KEY_R, "Down", DIM_IF(!map_vertical_destination(KEY_R), KEY_R)},
        {KEY_A, route_destination && world_selected == route_destination ? "Clear" : "Mark",
         DIM_IF(!map_can_mark(), KEY_A)},
        {KEY_B, "Back", 0},
        {KEY_SELECT, "Curr", 0}
    );
}

void open_map(void) {
    map_return_room = 0;
    map_return_key = 0;
    map_room = here.room_object;
    world_selected = (uint8_t)here.room_object;
    world_ready = false;
    map_edge_memo_ready = false; // Turns may have changed exits since the map was last open.
    nav.screen = MAP;
}

void map_pressed(uint16_t pressed) {
    if (pressed & (KEY_B | KEY_START)) { nav.screen = PAUSE; nav.selected = 4; }
    else if (pressed & (KEY_L | KEY_R)) {
        uint16_t key = pressed & KEY_L ? KEY_L : KEY_R;
        unsigned room = map_vertical_destination(key);
        if (map_can_return(key)) map_select_room(room);
        else if (room) {
            unsigned from = world_selected ? world_selected : map_room;
            map_select_room_from(room, from, key == KEY_L ? KEY_R : KEY_L);
        }
    } else if (pressed & KEY_UP) map_move_cursor(0, -1);
    else if (pressed & KEY_DOWN) map_move_cursor(0, 1);
    else if (pressed & KEY_LEFT) map_move_cursor(-1, 0);
    else if (pressed & KEY_RIGHT) map_move_cursor(1, 0);
    else if ((pressed & KEY_A) && map_can_mark()) {
        route_destination = route_destination == world_selected ? 0 : world_selected;
        refresh_route_guidance();
        audio_play_ui_cue(AUDIO_CUE_CONFIRM);
    } else if (pressed & KEY_SELECT) {
        map_select_room(here.room_object);
    }
}
