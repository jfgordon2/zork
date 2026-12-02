#ifndef ZORK_WORLD_MAP_H
#define ZORK_WORLD_MAP_H

#include <stdbool.h>
#include <stdint.h>

#include "world_graph.h"

enum { MAP_STYLE_NONE, MAP_STYLE_TWO_WAY, MAP_STYLE_UNRETURNED,
       MAP_STYLE_CONDITIONAL, MAP_STYLE_ONE_WAY, MAP_STYLE_STATIC };

typedef struct {
    int16_t x, y;
    uint8_t room;
    uint8_t flags;
    uint8_t from;
    bool frontier;
} WorldNode;
_Static_assert(sizeof(WorldNode) == 8, "WorldNode must stay packed");

enum { WORLD_NODE_CAP = 192 };

typedef void (*WorldLabelFn)(uint8_t room, char out[48]);

unsigned world_map_layout(const WorldGraph *graph, unsigned root,
                          WorldNode *nodes, unsigned capacity);
void world_map_offset(unsigned direction, int16_t *dx, int16_t *dy);
void draw_world_map(const WorldGraph *graph, const WorldNode *nodes, unsigned count,
                    int16_t pan_x, int16_t pan_y, uint8_t selected, uint8_t current,
                    WorldLabelFn label_fn, uint8_t route_from,
                    const uint8_t *route_rooms, unsigned route_len, bool warning);

#endif
