#include <assert.h>
#include <stdio.h>

#include "world_map.h"

static const WorldPatterns no_patterns = {0};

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
    unsigned count = world_map_layout(&graph, 10, no_patterns, nodes, 256, NULL);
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
    world_map_separate_areas(nodes, count);
    assert(nodes[a].area == nodes[c].area && nodes[d].area == nodes[e].area);
    assert(nodes[d].x == nodes[c].x + WORLD_AREA_GAP + 1); // areas do not overlap
}

static void test_collision_and_stability(void) {
    WorldGraph graph;
    world_graph_reset(&graph);
    world_graph_record(&graph, 10, 0, 20);
    world_graph_record(&graph, 10, 0, 21);
    WorldNode first[256], second[256];
    unsigned count = world_map_layout(&graph, 10, no_patterns, first, 256, NULL);
    assert(count == 3);
    unsigned a = find_node(first, count, 20), b = find_node(first, count, 21);
    assert(a < count && b < count);
    assert(first[a].x != first[b].x || first[a].y != first[b].y);
    assert(world_map_layout(&graph, 10, no_patterns, second, 256, NULL) == count);
    for (unsigned i = 0; i < count; i++)
        assert(first[i].room == second[i].room && first[i].x == second[i].x &&
               first[i].y == second[i].y);
}

static void test_area_gap_and_walk_order(void) {
    WorldGraph graph, walked;
    world_graph_reset(&graph);
    world_graph_record(&graph, 10, 1, 11); // east
    world_graph_record(&graph, 20, 3, 21); // a second area that grows left
    world_graph_record(&graph, 21, 3, 22);
    world_graph_record(&graph, 21, 2, 23); // and down
    walked = graph;
    world_graph_record(&walked, 21, 1, 20); // walking back must not move anything
    world_graph_record(&walked, 10, 1, 11);
    WorldNode nodes[256], again[256];
    unsigned count = world_map_layout(&graph, 10, no_patterns, nodes, 256, NULL);
    assert(count == 6 && world_map_layout(&walked, 10, no_patterns, again, 256, NULL) == count);
    world_map_separate_areas(nodes, count);
    world_map_separate_areas(again, count);
    for (unsigned i = 0; i < count; i++) {
        unsigned j = find_node(again, count, nodes[i].room);
        assert(j < count && nodes[i].x == again[j].x && nodes[i].y == again[j].y);
    }
    const WorldNode *east = &nodes[find_node(nodes, count, 11)];
    const WorldNode *left = &nodes[find_node(nodes, count, 22)];
    const WorldNode *low = &nodes[find_node(nodes, count, 23)];
    assert(left->x == east->x + WORLD_AREA_GAP + 1);
    // Down stops below an area's last room, though another area reaches lower.
    assert(low->y > east->y && !world_map_can_move(nodes, count, east->area, east->x, east->y, 0, 1));
    assert(world_map_can_move(nodes, count, east->area, east->x, east->y, 1, 0));
    assert(world_map_can_move(nodes, count, east->area, low->x, east->y, 0, 1));
    assert(!world_map_can_move(nodes, count, left->area, low->x + 1, low->y, 1, 0));
}

static void test_patterns(void) {
    // Rooms 21 to 23 belong in a row, whatever route leads to them.
    static const WorldPatternRoom rooms[] = {{0, 21, 0, 0}, {0, 22, 1, 0}, {0, 23, 2, 0}};
    const WorldPatterns patterns = {rooms, 3};
    WorldGraph graph;
    world_graph_reset(&graph);
    world_graph_record(&graph, 10, 0, 21); // north
    world_graph_record(&graph, 21, 1, 30); // an outsider heads for 22's spot
    world_graph_record(&graph, 30, 0, 23); // and 23 is reached the long way round
    WorldNode nodes[256];
    unsigned count = world_map_layout(&graph, 10, patterns, nodes, 256, NULL);
    assert(count == 4);
    const WorldNode *first = &nodes[find_node(nodes, count, 21)];
    const WorldNode *last = &nodes[find_node(nodes, count, 23)];
    const WorldNode *outsider = &nodes[find_node(nodes, count, 30)];
    assert(last->x == first->x + 2 && last->y == first->y);
    assert(outsider->y != first->y || outsider->x < first->x || outsider->x > first->x + 2);
    int16_t x, y;
    world_map_free_spot(nodes, count, patterns, outsider, 5, 22, &x, &y);
    assert(x == first->x + 1 && y == first->y); // the held spot is still there for 22
}

int main(void) {
    test_patterns();
    test_area_gap_and_walk_order();
    test_layout_directions_and_components();
    test_collision_and_stability();
    puts("world_map layout tests passed.");
    return 0;
}
