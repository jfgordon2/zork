#ifndef ZORK_WORLD_MAP_H
#define ZORK_WORLD_MAP_H

#include <stdbool.h>
#include <stdint.h>

#include "world_graph.h"

enum { MAP_STYLE_NONE, MAP_STYLE_TWO_WAY, MAP_STYLE_UNRETURNED,
       MAP_STYLE_CONDITIONAL, MAP_STYLE_ONE_WAY, MAP_STYLE_TRANSFER };

typedef struct {
    int16_t x, y;
    uint8_t room;
    uint8_t flags;
    uint8_t from;
    bool frontier : 1;
    uint8_t area : 7; // Rooms joined by links on the same level share an area.
} WorldNode;
_Static_assert(sizeof(WorldNode) == 8, "WorldNode must stay packed");

enum {
    WORLD_NODE_CAP = 192,
    WORLD_AREA_CAP = 128,
    WORLD_AREA_GAP = 2, // Empty columns between areas; the screen shows three.
    WORLD_NODE_ITEMS = 1u << 4,
    WORLD_MAP_NO_LINK = GRAPH_DIR_OTHER + 1,
    WORLD_MAP_HISTORY_LINK,
    WORLD_MAP_TRANSFER_LINK
};

// A small group of rooms always drawn in the same arrangement. The first one placed
// sets where the group goes; the others' spots are held for them, found or not.
typedef struct {
    uint8_t group, room; // Groups are numbered from zero.
    int8_t x, y;
} WorldPatternRoom;
typedef struct {
    const WorldPatternRoom *rooms;
    unsigned count;
} WorldPatterns;
enum { WORLD_PATTERN_GROUPS = 4 };

typedef void (*WorldLabelFn)(uint8_t room, char out[48]);
typedef unsigned (*WorldMapDirectionFn)(const GraphEdge *edge);
typedef unsigned (*WorldMapStyleFn)(const GraphEdge *edge);

// Lays out each area around its own origin, beginning with the one holding start.
// The result depends only on the recorded links, not on when they were walked.
unsigned world_map_layout(const WorldGraph *graph, unsigned start, WorldPatterns patterns,
                          WorldNode *nodes, unsigned capacity, WorldMapDirectionFn map_direction);
// Sets the areas side by side. Call once every room, including ? rooms, is placed.
void world_map_separate_areas(WorldNode *nodes, unsigned count);
// Whether the map cursor, focused on a room in this area, has a room to head for.
bool world_map_can_move(const WorldNode *nodes, unsigned count, unsigned area,
                        int x, int y, int dx, int dy);
// Where to put a room reached this way: its spot in a pattern already begun in that
// area, else the exact spot if free, else one beside the room it connects to, else
// the nearest free one.
void world_map_free_spot(const WorldNode *nodes, unsigned count, WorldPatterns patterns,
                         const WorldNode *from, unsigned direction, unsigned room,
                         int16_t *x, int16_t *y);
// True when draw_world_map would draw this room's box at this pan.
bool world_map_node_visible(const WorldNode *node, int16_t pan_x, int16_t pan_y);
void draw_world_map(const WorldGraph *graph, const WorldNode *nodes, unsigned count,
                    int16_t pan_x, int16_t pan_y, uint8_t selected, uint8_t current,
                    WorldLabelFn label_fn, WorldMapDirectionFn map_direction, WorldMapStyleFn style_fn,
                    uint8_t route_from, const uint8_t *route_rooms, const uint8_t *route_directions,
                    unsigned route_len);

#endif
