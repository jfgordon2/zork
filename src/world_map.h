#ifndef ZORK_WORLD_MAP_H
#define ZORK_WORLD_MAP_H

#include <stdbool.h>
#include <stdint.h>

#include "world_graph.h"

typedef struct {
    uint8_t room;
    int16_t x, y;
    uint8_t flags;
    uint8_t from;
    bool frontier;
} WorldNode;

typedef void (*WorldLabelFn)(uint8_t room, char out[48]);

unsigned world_map_layout(const WorldGraph *graph, unsigned root,
                          WorldNode nodes[256], unsigned capacity);
void world_map_offset(unsigned direction, int16_t *dx, int16_t *dy);
void draw_world_map(const WorldGraph *graph, const WorldNode *nodes, unsigned count,
                    int16_t pan_x, int16_t pan_y, uint8_t selected, uint8_t current,
                    WorldLabelFn label_fn, uint8_t route_from,
                    const uint8_t *route, unsigned route_len, bool warning);

#endif
