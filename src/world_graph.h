#ifndef ZORK_WORLD_GRAPH_H
#define ZORK_WORLD_GRAPH_H

#include <stdbool.h>
#include <stdint.h>

enum {
    GRAPH_EDGE_CAP = 512,
    GRAPH_DIR_OTHER = 12,
    GRAPH_UNRETURNED = 0x10,
    GRAPH_ONE_WAY = 0x20,
    GRAPH_CONDITIONAL = 0x40,
    GRAPH_DIRECTION_MASK = 0x0f,
    GRAPH_ENCODED_MAX = 2 + 2 * GRAPH_EDGE_CAP + 2 * 256
};

typedef struct {
    uint8_t from;
    uint8_t dir_flags;
    uint8_t to;
} GraphEdge;

typedef struct {
    GraphEdge edges[GRAPH_EDGE_CAP];
    uint16_t count;
    uint8_t last_from, last_dir, last_to;
} WorldGraph;

// Returns the destination of a fixed exit, or zero when the exit is unknown.
typedef uint8_t (*WorldFixedExit)(unsigned room, unsigned direction);

void world_graph_reset(WorldGraph *graph);
unsigned world_graph_opposite(unsigned direction);
void world_graph_record(WorldGraph *graph, unsigned from, unsigned direction, unsigned to);
void world_graph_blocked(WorldGraph *graph, unsigned from, unsigned direction);
bool world_graph_evict_one(WorldGraph *graph, unsigned current);
uint8_t world_graph_destination(const WorldGraph *graph, unsigned from, unsigned direction);
unsigned world_graph_path(const WorldGraph *graph, unsigned from, unsigned to,
                          uint8_t *directions, uint8_t *rooms, unsigned capacity,
                          bool allow_one_way, bool *used_one_way, WorldFixedExit fixed_exit);
unsigned world_graph_encode(const WorldGraph *graph, uint8_t *out, unsigned capacity);
bool world_graph_decode(WorldGraph *graph, const uint8_t *in, unsigned size);

#endif
