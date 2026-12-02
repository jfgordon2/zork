#include <assert.h>
#include <stdio.h>

#include "world_map.h"

static unsigned find_node(const WorldNode *nodes, unsigned count, unsigned room) {
    for (unsigned i = 0; i < count; i++) if (nodes[i].room == room) return i;
    return count;
}

static void test_layout_directions_and_components(void) {
    WorldGraph graph;
    world_graph_reset(&graph);
    world_graph_record(&graph, 10, 0, 20); // north
    world_graph_record(&graph, 20, 1, 30); // east
    world_graph_record(&graph, 40, GRAPH_DIR_OTHER, 50);

    WorldNode nodes[256];
    unsigned count = world_map_layout(&graph, 10, 0, nodes, 256, NULL);
    assert(count == 5);
    unsigned a = find_node(nodes, count, 10);
    unsigned b = find_node(nodes, count, 20);
    unsigned c = find_node(nodes, count, 30);
    unsigned d = find_node(nodes, count, 40);
    unsigned e = find_node(nodes, count, 50);
    assert(a < count && b < count && c < count && d < count && e < count);
    assert(nodes[b].x == nodes[a].x && nodes[b].y == nodes[a].y - 1);
    assert(nodes[c].x == nodes[b].x + 1 && nodes[c].y == nodes[b].y);
    assert(nodes[e].x == nodes[d].x + 2 && nodes[e].y == nodes[d].y + 2);
    assert(nodes[d].x > nodes[c].x); // components do not overlap
}

static void test_collision_and_stability(void) {
    WorldGraph graph;
    world_graph_reset(&graph);
    world_graph_record(&graph, 10, 0, 20);
    world_graph_record(&graph, 10, 0, 21);
    WorldNode first[256], second[256];
    unsigned count = world_map_layout(&graph, 10, 0, first, 256, NULL);
    assert(count == 3);
    unsigned a = find_node(first, count, 20), b = find_node(first, count, 21);
    assert(a < count && b < count);
    assert(first[a].x != first[b].x || first[a].y != first[b].y);
    assert(world_map_layout(&graph, 10, 0, second, 256, NULL) == count);
    for (unsigned i = 0; i < count; i++)
        assert(first[i].room == second[i].room && first[i].x == second[i].x &&
               first[i].y == second[i].y);
}

int main(void) {
    test_layout_directions_and_components();
    test_collision_and_stability();
    puts("world_map layout tests passed.");
    return 0;
}
