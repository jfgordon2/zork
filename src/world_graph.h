#ifndef ZORK_WORLD_GRAPH_H
#define ZORK_WORLD_GRAPH_H

#include <stdbool.h>
#include <stdint.h>

// Directions in the order of the story's exit properties (path_commands).
enum {
    GRAPH_DIR_NORTH,
    GRAPH_DIR_EAST,
    GRAPH_DIR_SOUTH,
    GRAPH_DIR_WEST,
    GRAPH_DIR_NORTHEAST,
    GRAPH_DIR_SOUTHEAST,
    GRAPH_DIR_SOUTHWEST,
    GRAPH_DIR_NORTHWEST,
    GRAPH_DIR_UP,
    GRAPH_DIR_DOWN,
    GRAPH_DIR_IN,
    GRAPH_DIR_OUT,
    GRAPH_DIR_OTHER
};

enum {
    GRAPH_EDGE_CAP = 512,
    GRAPH_UNRETURNED = 0x10,
    GRAPH_ONE_WAY = 0x20,
    GRAPH_CONDITIONAL = 0x40,
    GRAPH_TRANSFER = 0x80,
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
// Filters recorded moves and blocked markers against the current story state.
typedef bool (*WorldGraphEdgeFilter)(const GraphEdge *edge);

void world_graph_reset(WorldGraph *graph);
unsigned world_graph_opposite(unsigned direction);
void world_graph_record(WorldGraph *graph, unsigned from, unsigned direction, unsigned to);
void world_graph_record_transfer(WorldGraph *graph, unsigned from, unsigned to);
void world_graph_blocked(WorldGraph *graph, unsigned from, unsigned direction);
bool world_graph_evict_one(WorldGraph *graph, unsigned current);
uint8_t world_graph_destination(const WorldGraph *graph, unsigned from, unsigned direction);
bool world_graph_direction_is_consistent(const WorldGraph *graph, unsigned from,
                                         unsigned direction, unsigned destination);
unsigned world_graph_path(const WorldGraph *graph, unsigned from, unsigned to,
                          uint8_t *directions, uint8_t *rooms, unsigned capacity,
                          bool allow_one_way, bool *used_one_way, WorldFixedExit fixed_exit,
                          WorldGraphEdgeFilter edge_filter);
unsigned world_graph_encode(const WorldGraph *graph, uint8_t *out, unsigned capacity);
bool world_graph_decode(WorldGraph *graph, const uint8_t *in, unsigned size);

#endif
