#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "world_graph.h"

static void test_record_reverse_and_dedup(void) {
    WorldGraph graph;
    world_graph_reset(&graph);
    world_graph_record(&graph, 10, 0, 20);
    assert(graph.count == 1);
    assert((graph.edges[0].dir_flags & 0x0f) == 0);
    assert(graph.edges[0].dir_flags & GRAPH_UNRETURNED);
    assert(world_graph_destination(&graph, 10, 0) == 20);

    world_graph_record(&graph, 20, 2, 10);
    assert(graph.count == 2);
    for (unsigned i = 0; i < graph.count; i++)
        assert(!(graph.edges[i].dir_flags & GRAPH_UNRETURNED));

    world_graph_record(&graph, 10, 0, 20);
    assert(graph.count == 2);
    assert(world_graph_destination(&graph, 10, 0) == 20);
    assert(graph.last_from == 10 && graph.last_dir == 0 && graph.last_to == 20);
}

static void test_multiple_destinations_are_conditional(void) {
    WorldGraph graph;
    world_graph_reset(&graph);
    world_graph_record(&graph, 10, 0, 20);
    world_graph_record(&graph, 10, 0, 21);
    assert(graph.count == 2);
    for (unsigned i = 0; i < graph.count; i++)
        assert(graph.edges[i].dir_flags & GRAPH_CONDITIONAL);
}

static void test_blocked_and_one_way(void) {
    WorldGraph graph;
    world_graph_reset(&graph);
    world_graph_record(&graph, 10, 0, 20);
    world_graph_blocked(&graph, 20, 2); // refuse to go back south
    assert(graph.count == 2);
    bool marker = false, one_way = false;
    for (unsigned i = 0; i < graph.count; i++) {
        if (graph.edges[i].from == 20 && graph.edges[i].to == 0) marker = true;
        if (graph.edges[i].from == 10 && graph.edges[i].to == 20)
            one_way = (graph.edges[i].dir_flags & GRAPH_ONE_WAY) != 0;
    }
    assert(marker && one_way);
    uint8_t dirs[8];
    bool used = false;
    assert(world_graph_path(&graph, 10, 20, dirs, 0, 8, false, &used, 0, 0) == 0);
    assert(world_graph_path(&graph, 10, 20, dirs, 0, 8, true, &used, 0, 0) == 1);
    assert(used && dirs[0] == 0);

    world_graph_record(&graph, 20, 2, 10); // later the return works
    for (unsigned i = 0; i < graph.count; i++)
        assert(!(graph.edges[i].dir_flags & GRAPH_ONE_WAY));
}

static void test_path_prefers_safe(void) {
    WorldGraph graph;
    world_graph_reset(&graph);
    world_graph_record(&graph, 10, 1, 20);
    world_graph_record(&graph, 20, 1, 30);
    world_graph_record(&graph, 10, 0, 40);
    world_graph_record(&graph, 40, 0, 30);
    world_graph_blocked(&graph, 40, 2); // make 40->30 conditional via a later block
    uint8_t dirs[8];
    bool used = false;
    unsigned length = world_graph_path(&graph, 10, 30, dirs, 0, 8, false, &used, 0, 0);
    assert(length == 2 && dirs[0] == 1 && dirs[1] == 1 && !used);
}

static void test_blocked_reverse_survives_forward_travel(void) {
    WorldGraph graph, restored;
    world_graph_reset(&graph);
    world_graph_record(&graph, 10, 0, 20);
    world_graph_record(&graph, 20, 2, 10);
    world_graph_blocked(&graph, 20, 2);
    world_graph_record(&graph, 10, 0, 20);
    uint8_t save[GRAPH_ENCODED_MAX];
    unsigned size = world_graph_encode(&graph, save, sizeof(save));
    assert(size && world_graph_decode(&restored, save, size));
    assert(!world_graph_direction_is_consistent(&restored, 20, 2, 10));
    world_graph_record(&restored, 20, 2, 10);
    assert(world_graph_direction_is_consistent(&restored, 20, 2, 10));
}

static uint8_t fixed_exit_fixture(unsigned room, unsigned dir) {
    if (room == 30 && dir == 3) return 20;
    if (room == 20 && dir == 2) return 10;
    if (room == 10 && dir == 0) return 20;
    return 0;
}

static void test_path_uses_fixed_exits(void) {
    WorldGraph graph;
    world_graph_reset(&graph);
    world_graph_record(&graph, 10, 0, 20);
    world_graph_record(&graph, 20, 1, 30);
    uint8_t dirs[2], rooms[2];
    assert(world_graph_path(&graph, 30, 10, dirs, rooms, 2, false, 0, fixed_exit_fixture, 0) == 2);
    assert(dirs[0] == 3 && dirs[1] == 2 && rooms[0] == 20 && rooms[1] == 10);

    world_graph_record(&graph, 30, 6, 20);
    assert(world_graph_path(&graph, 30, 10, dirs, rooms, 2, false, 0, fixed_exit_fixture, 0) == 2);
    assert(dirs[0] == 6 && dirs[1] == 2);

    world_graph_blocked(&graph, 20, 2);
    assert(world_graph_path(&graph, 30, 10, dirs, rooms, 2, false, 0, fixed_exit_fixture, 0) == 0);
    assert(world_graph_path(&graph, 10, 20, dirs, rooms, 2, false, 0, fixed_exit_fixture, 0) == 0);
}

static void test_eviction_keeps_current_room(void) {
    WorldGraph graph;
    world_graph_reset(&graph);
    for (unsigned i = 0; i < GRAPH_EDGE_CAP; i++)
        world_graph_record(&graph, i / 12 + 1, i % 12, 200 + i % 50);
    assert(graph.count == GRAPH_EDGE_CAP);
    world_graph_record(&graph, 250, 0, 251);
    assert(graph.count == GRAPH_EDGE_CAP);
    bool found = false;
    for (unsigned i = 0; i < graph.count; i++)
        if (graph.edges[i].from == 1 && (graph.edges[i].dir_flags & 0x0f) == 0) found = true;
    assert(!found);
    assert(graph.edges[graph.count - 1].from == 250 &&
           graph.edges[graph.count - 1].to == 251);
}

static bool has_edge(const WorldGraph *graph, unsigned from, unsigned dir, unsigned to,
                     uint8_t required_flags) {
    for (unsigned i = 0; i < graph->count; i++) {
        const GraphEdge *edge = &graph->edges[i];
        if (edge->from == from && (edge->dir_flags & 0x0f) == dir && edge->to == to &&
            (edge->dir_flags & required_flags) == required_flags) return true;
    }
    return false;
}

static void test_codec_roundtrip(void) {
    WorldGraph graph;
    world_graph_reset(&graph);
    world_graph_record(&graph, 10, 0, 20);
    world_graph_record(&graph, 20, 2, 10);
    world_graph_record(&graph, 30, GRAPH_DIR_OTHER, 40);
    world_graph_record_transfer(&graph, 40, 30);
    world_graph_record(&graph, 40, 0, 50);
    world_graph_blocked(&graph, 50, 2);
    world_graph_blocked(&graph, 30, GRAPH_DIR_OTHER);

    uint8_t encoded[GRAPH_ENCODED_MAX], again[GRAPH_ENCODED_MAX];
    unsigned size = world_graph_encode(&graph, encoded, sizeof(encoded));
    assert(size > 2);
    assert(world_graph_encode(&graph, again, sizeof(again)) == size);
    assert(!memcmp(encoded, again, size));

    WorldGraph decoded;
    assert(world_graph_decode(&decoded, encoded, size));
    assert(decoded.count == graph.count);
    assert(has_edge(&decoded, 40, GRAPH_DIR_OTHER, 30, GRAPH_TRANSFER));
    for (unsigned i = 0; i < graph.count; i++) {
        const GraphEdge *edge = &graph.edges[i];
        assert(has_edge(&decoded, edge->from, edge->dir_flags & 0x0f, edge->to,
                        edge->dir_flags));
    }
    assert(world_graph_encode(&decoded, again, sizeof(again)) == size);
    assert(!memcmp(encoded, again, size));

    WorldGraph empty;
    world_graph_reset(&empty);
    size = world_graph_encode(&empty, encoded, sizeof(encoded));
    assert(size == 2 && world_graph_decode(&decoded, encoded, size) && decoded.count == 0);
    assert(world_graph_encode(&graph, encoded, 3) == 0);
}

static void test_decode_rejects_malformed(void) {
    WorldGraph graph;
    static const uint8_t truncated[] = {1, 0};
    static const uint8_t bad_room[] = {1, 0, 0, 1, 0, 10};   // zero room delta
    static const uint8_t bad_dir[] = {1, 0, 5, 1, 0x0d, 10}; // direction 13
    static const uint8_t short_edges[] = {2, 0, 5, 2, 0, 10};
    assert(!world_graph_decode(&graph, truncated, sizeof(truncated)));
    assert(!world_graph_decode(&graph, bad_room, sizeof(bad_room)));
    assert(!world_graph_decode(&graph, bad_dir, sizeof(bad_dir)));
    assert(!world_graph_decode(&graph, short_edges, sizeof(short_edges)));
}

int main(void) {
    test_record_reverse_and_dedup();
    test_multiple_destinations_are_conditional();
    test_blocked_and_one_way();
    test_blocked_reverse_survives_forward_travel();
    test_path_prefers_safe();
    test_path_uses_fixed_exits();
    test_eviction_keeps_current_room();
    test_codec_roundtrip();
    test_decode_rejects_malformed();
    puts("world_graph core tests passed.");
    return 0;
}
