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
    assert(world_graph_path(&graph, 10, 20, dirs, 8, false, &used) == 0);
    assert(world_graph_path(&graph, 10, 20, dirs, 8, true, &used) == 1);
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
    unsigned length = world_graph_path(&graph, 10, 30, dirs, 8, false, &used);
    assert(length == 2 && dirs[0] == 1 && dirs[1] == 1 && !used);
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

int main(void) {
    test_record_reverse_and_dedup();
    test_multiple_destinations_are_conditional();
    test_blocked_and_one_way();
    test_path_prefers_safe();
    test_eviction_keeps_current_room();
    puts("world_graph core tests passed.");
    return 0;
}
