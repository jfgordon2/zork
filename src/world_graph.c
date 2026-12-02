#include "world_graph.h"

enum { GRAPH_ROOMS = 256, GRAPH_INFINITY = 0xffff };

static unsigned edge_dir(const GraphEdge *edge) { return edge->dir_flags & GRAPH_DIRECTION_MASK; }

static int find_edge(const WorldGraph *graph, unsigned from, unsigned dir, unsigned to) {
    for (unsigned i = 0; i < graph->count; i++) {
        const GraphEdge *edge = &graph->edges[i];
        if (edge->from == from && edge_dir(edge) == dir && edge->to == to) return (int)i;
    }
    return -1;
}

static void remove_edge(WorldGraph *graph, unsigned index) {
    for (unsigned i = index; i + 1 < graph->count; i++) graph->edges[i] = graph->edges[i + 1];
    graph->count--;
}

static void move_to_end(WorldGraph *graph, unsigned index) {
    if (index + 1 >= graph->count) return;
    GraphEdge edge = graph->edges[index];
    for (unsigned i = index; i + 1 < graph->count; i++) graph->edges[i] = graph->edges[i + 1];
    graph->edges[graph->count - 1] = edge;
}

static void evict(WorldGraph *graph, unsigned current) {
    for (unsigned i = 0; i < graph->count; i++) {
        if (graph->edges[i].from != current && graph->edges[i].to != current) {
            remove_edge(graph, i);
            return;
        }
    }
    if (graph->count) remove_edge(graph, 0);
}

bool world_graph_evict_one(WorldGraph *graph, unsigned current) {
    if (!graph->count) return false;
    evict(graph, current);
    return true;
}

static void mark_conditional(WorldGraph *graph, unsigned from, unsigned dir) {
    for (unsigned i = 0; i < graph->count; i++) {
        GraphEdge *edge = &graph->edges[i];
        if (edge->from == from && edge_dir(edge) == dir) edge->dir_flags |= GRAPH_CONDITIONAL;
    }
}

void world_graph_reset(WorldGraph *graph) {
    graph->count = 0;
    graph->last_from = graph->last_dir = graph->last_to = 0;
}

unsigned world_graph_opposite(unsigned direction) {
    static const uint8_t opposites[12] = {2, 3, 0, 1, 6, 7, 4, 5, 9, 8, 11, 10};
    return direction < 12 ? opposites[direction] : GRAPH_DIR_OTHER;
}

static void record_edge(WorldGraph *graph, unsigned from, unsigned dir, unsigned to, unsigned flags) {
    if (!from || !to || from > 255 || to > 255 || dir > GRAPH_DIR_OTHER) return;

    int marker = find_edge(graph, from, dir, 0);
    if (marker >= 0) remove_edge(graph, (unsigned)marker);

    int index = find_edge(graph, from, dir, to);
    if (index < 0) {
        if (graph->count == GRAPH_EDGE_CAP) evict(graph, to);
        index = (int)graph->count++;
        graph->edges[index] = (GraphEdge){(uint8_t)from, (uint8_t)dir, (uint8_t)to};
    }
    graph->edges[index].dir_flags |= flags;

    bool other_destination = false;
    for (unsigned i = 0; i < graph->count; i++) {
        const GraphEdge *edge = &graph->edges[i];
        if (edge->from == from && edge_dir(edge) == dir && edge->to != 0 && edge->to != to)
            other_destination = true;
    }
    if (other_destination) mark_conditional(graph, from, dir);

    unsigned opposite = world_graph_opposite(dir);
    int reverse = find_edge(graph, to, opposite, from);
    int blocked = find_edge(graph, to, opposite, 0);
    if (reverse >= 0 && blocked < 0) {
        graph->edges[index].dir_flags &= (uint8_t)~(GRAPH_UNRETURNED | GRAPH_ONE_WAY);
        graph->edges[reverse].dir_flags &= (uint8_t)~(GRAPH_UNRETURNED | GRAPH_ONE_WAY);
    } else {
        graph->edges[index].dir_flags |= GRAPH_UNRETURNED;
        if (blocked >= 0) graph->edges[index].dir_flags |= GRAPH_ONE_WAY;
    }

    graph->last_from = (uint8_t)from;
    graph->last_dir = (uint8_t)dir;
    graph->last_to = (uint8_t)to;
    move_to_end(graph, (unsigned)index);
}

void world_graph_record(WorldGraph *graph, unsigned from, unsigned dir, unsigned to) {
    record_edge(graph, from, dir, to, 0);
}

void world_graph_record_transfer(WorldGraph *graph, unsigned from, unsigned to) {
    record_edge(graph, from, GRAPH_DIR_OTHER, to, GRAPH_TRANSFER);
}

void world_graph_blocked(WorldGraph *graph, unsigned from, unsigned dir) {
    if (!from || from > 255 || dir > GRAPH_DIR_OTHER) return;

    int marker = find_edge(graph, from, dir, 0);
    if (marker < 0) {
        if (graph->count == GRAPH_EDGE_CAP) evict(graph, from);
        marker = (int)graph->count++;
        graph->edges[marker] = (GraphEdge){(uint8_t)from,
                                           (uint8_t)(dir | GRAPH_CONDITIONAL), 0};
    } else {
        graph->edges[marker].dir_flags |= GRAPH_CONDITIONAL;
    }
    mark_conditional(graph, from, dir);

    // A refused move from B back toward A marks the edge A -> B as one-way.
    unsigned reverse_dir = world_graph_opposite(dir);
    for (unsigned i = 0; i < graph->count; i++) {
        GraphEdge *edge = &graph->edges[i];
        if (edge->to == from && edge_dir(edge) == reverse_dir)
            edge->dir_flags |= GRAPH_ONE_WAY;
    }
}

uint8_t world_graph_destination(const WorldGraph *graph, unsigned from, unsigned dir) {
    if (graph->last_from == from && graph->last_dir == dir && graph->last_to)
        return graph->last_to;
    for (unsigned i = graph->count; i > 0; i--) {
        const GraphEdge *edge = &graph->edges[i - 1];
        if (edge->from == from && edge_dir(edge) == dir && edge->to) return edge->to;
    }
    return 0;
}

bool world_graph_direction_is_consistent(const WorldGraph *graph, unsigned from,
                                         unsigned dir, unsigned destination) {
    for (unsigned i = 0; i < graph->count; i++) {
        const GraphEdge *edge = &graph->edges[i];
        if (edge->from == from && edge_dir(edge) == dir && edge->to != destination)
            return false;
    }
    return true;
}

unsigned world_graph_path(const WorldGraph *graph, unsigned from, unsigned to,
                          uint8_t *directions, uint8_t *rooms, unsigned capacity,
                          bool allow_one_way, bool *used_one_way, WorldFixedExit fixed_exit,
                          WorldGraphEdgeFilter edge_filter) {
    if (used_one_way) *used_one_way = false;
    if (!from || !to || from > 255 || to > 255 || from == to) return 0;

    uint16_t distance[GRAPH_ROOMS];
    uint8_t previous[GRAPH_ROOMS], previous_dir[GRAPH_ROOMS];
    bool previous_one_way[GRAPH_ROOMS], done[GRAPH_ROOMS];
    for (unsigned i = 0; i < GRAPH_ROOMS; i++) {
        distance[i] = GRAPH_INFINITY;
        previous[i] = previous_dir[i] = 0;
        previous_one_way[i] = done[i] = false;
    }
    distance[from] = 0;

    for (unsigned step = 0; step < GRAPH_ROOMS; step++) {
        unsigned node = GRAPH_ROOMS;
        for (unsigned i = 0; i < GRAPH_ROOMS; i++)
            if (!done[i] && distance[i] != GRAPH_INFINITY &&
                (node == GRAPH_ROOMS || distance[i] < distance[node])) node = i;
        if (node == GRAPH_ROOMS || node == to) break;
        done[node] = true;
        unsigned blocked = 0, observed = 0;
        for (unsigned i = 0; i < graph->count; i++) {
            const GraphEdge *edge = &graph->edges[i];
            if (edge->from != node) continue;
            if (edge_filter && !edge_filter(edge)) continue;
            unsigned bit = 1u << edge_dir(edge);
            observed |= bit;
            if (!edge->to) blocked |= bit;
        }
        for (unsigned i = 0; i < graph->count; i++) {
            const GraphEdge *edge = &graph->edges[i];
            if (edge->from != node || !edge->to) continue;
            unsigned direction = edge_dir(edge);
            if (direction == GRAPH_DIR_OTHER || (blocked & (1u << direction))) continue;
            if (!edge_filter && (edge->dir_flags & GRAPH_CONDITIONAL) &&
                world_graph_destination(graph, node, direction) != edge->to) continue;
            if (edge_filter && !edge_filter(edge)) continue;
            bool one_way = (edge->dir_flags & GRAPH_ONE_WAY) != 0;
            if (one_way && edge_filter && fixed_exit &&
                fixed_exit(edge->to, world_graph_opposite(direction)) == node)
                one_way = false;
            if (one_way && !allow_one_way) continue;
            unsigned cost = one_way ? 4 :
                            (edge->dir_flags & GRAPH_CONDITIONAL) ? 3 :
                            (edge->dir_flags & GRAPH_UNRETURNED) ? 2 : 1;
            if (distance[node] + cost < distance[edge->to]) {
                distance[edge->to] = (uint16_t)(distance[node] + cost);
                previous[edge->to] = (uint8_t)node;
                previous_dir[edge->to] = (uint8_t)direction;
                previous_one_way[edge->to] = one_way;
            }
        }
        // Use fixed exits only where a successful or refused move hasn't
        // already supplied stronger evidence for that direction.
        if (fixed_exit) {
            for (unsigned dir = 0; dir < GRAPH_DIR_OTHER; dir++) {
                if (observed & (1u << dir)) continue;
                unsigned next = fixed_exit(node, dir);
                if (!next || distance[node] + 2 >= distance[next]) continue;
                distance[next] = distance[node] + 2;
                previous[next] = (uint8_t)node;
                previous_dir[next] = dir;
                previous_one_way[next] = false;
            }
        }
    }

    if (distance[to] == GRAPH_INFINITY) return 0;
    unsigned length = 0;
    bool one_way = false;
    for (unsigned node = to; node != from; node = previous[node]) {
        if (length == capacity) return 0;
        length++;
        one_way = one_way || previous_one_way[node];
    }
    unsigned i = length;
    for (unsigned node = to; node != from; node = previous[node]) {
        directions[--i] = previous_dir[node];
        if (rooms) rooms[i] = (uint8_t)node;
    }
    if (used_one_way) *used_one_way = one_way;
    return length;
}

static int compare_edges(const GraphEdge *a, const GraphEdge *b) {
    if (a->from != b->from) return a->from < b->from ? -1 : 1;
    unsigned ad = edge_dir(a), bd = edge_dir(b);
    if (ad != bd) return ad < bd ? -1 : 1;
    if (a->to != b->to) return a->to < b->to ? -1 : 1;
    return 0;
}

unsigned world_graph_encode(const WorldGraph *graph, uint8_t *out, unsigned capacity) {
    if (capacity < 2) return 0;
    uint16_t order[GRAPH_EDGE_CAP];
    for (unsigned i = 0; i < graph->count; i++) order[i] = (uint16_t)i;
    for (unsigned i = 1; i < graph->count; i++) {
        uint16_t key = order[i];
        unsigned j = i;
        while (j && compare_edges(&graph->edges[order[j - 1]], &graph->edges[key]) > 0) {
            order[j] = order[j - 1];
            j--;
        }
        order[j] = key;
    }

    unsigned pos = 0;
    out[pos++] = (uint8_t)(graph->count & 0xff);
    out[pos++] = (uint8_t)(graph->count >> 8);
    unsigned index = 0, previous_room = 0;
    while (index < graph->count) {
        unsigned room = graph->edges[order[index]].from;
        unsigned end = index + 1;
        while (end < graph->count && graph->edges[order[end]].from == room) end++;
        unsigned room_edges = end - index;
        if (room_edges > 255 || room < previous_room || room - previous_room > 255) return 0;
        if (pos + 2 > capacity) return 0;
        out[pos++] = (uint8_t)(room - previous_room);
        out[pos++] = (uint8_t)room_edges;
        for (unsigned i = index; i < end; i++) {
            if (pos + 2 > capacity) return 0;
            out[pos++] = graph->edges[order[i]].dir_flags;
            out[pos++] = graph->edges[order[i]].to;
        }
        previous_room = room;
        index = end;
    }
    return pos;
}

bool world_graph_decode(WorldGraph *graph, const uint8_t *in, unsigned size) {
    if (size < 2) return false;
    unsigned total = in[0] | ((unsigned)in[1] << 8);
    if (total > GRAPH_EDGE_CAP) return false;
    world_graph_reset(graph);
    unsigned pos = 2, previous_room = 0;
    while (graph->count < total) {
        if (pos + 2 > size) return false;
        unsigned delta = in[pos++], room_edges = in[pos++];
        if (!delta || !room_edges || previous_room + delta > 255) return false;
        unsigned room = previous_room + delta;
        if (pos + room_edges * 2 > size || graph->count + room_edges > total) return false;
        for (unsigned i = 0; i < room_edges; i++) {
            uint8_t dir_flags = in[pos++], to = in[pos++];
            if ((dir_flags & GRAPH_DIRECTION_MASK) > GRAPH_DIR_OTHER) return false;
            graph->edges[graph->count++] = (GraphEdge){(uint8_t)room, dir_flags, to};
        }
        previous_room = room;
    }
    return pos == size;
}
