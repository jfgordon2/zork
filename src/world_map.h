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
    bool frontier;
} WorldNode;
_Static_assert(sizeof(WorldNode) == 8, "WorldNode must stay packed");

enum {
    WORLD_NODE_CAP = 192,
    WORLD_NODE_ITEMS = 1u << 4,
    WORLD_MAP_NO_LINK = GRAPH_DIR_OTHER + 1,
    WORLD_MAP_HISTORY_LINK,
    WORLD_MAP_TRANSFER_LINK
};

typedef void (*WorldLabelFn)(uint8_t room, char out[48]);
typedef unsigned (*WorldMapDirectionFn)(const GraphEdge *edge);
typedef unsigned (*WorldMapStyleFn)(const GraphEdge *edge);

unsigned world_map_layout(const WorldGraph *graph, unsigned root, unsigned anchor,
                          WorldNode *nodes, unsigned capacity, WorldMapDirectionFn map_direction);
void world_map_offset(unsigned direction, int16_t *dx, int16_t *dy);
// True when draw_world_map would draw this room's box at this pan.
bool world_map_node_visible(const WorldNode *node, int16_t pan_x, int16_t pan_y);
void draw_world_map(const WorldGraph *graph, const WorldNode *nodes, unsigned count,
                    int16_t pan_x, int16_t pan_y, uint8_t selected, uint8_t current,
                    WorldLabelFn label_fn, WorldMapDirectionFn map_direction, WorldMapStyleFn style_fn,
                    uint8_t route_from, const uint8_t *route_rooms, const uint8_t *route_directions,
                    unsigned route_len);

#endif
