#include "route_guidance.h"

#include "iwram.h"
#include "story/chapter_rules.h"
#include "travel_rules.h"
#include "ui/ui_state.h"

uint8_t world_route_rooms[WORLD_ROUTE_CAP];
uint8_t world_route_directions[WORLD_ROUTE_CAP] IWRAM_DATA;
unsigned world_route_len;
uint8_t world_route_direction;
uint8_t route_destination IWRAM_DATA;

unsigned available_travel_destination(unsigned room, unsigned direction) {
    unsigned destination = known_travel_destination(here.chapter, room, direction);
    if (destination && (stateful_passage_destination(here.chapter, room, direction) ||
        world_graph_direction_is_consistent(&graph, room, direction, destination)))
        return destination;
    return 0;
}

static const TravelRules *route_rules(void) { return chapter_rules[here.chapter].travel; }

uint8_t route_path_destination(unsigned room, unsigned direction) {
    unsigned destination = available_travel_destination(room, direction);
    // An unexplored room can be reached as the final stop via a live exit only.
    return room_seen(destination) || (destination == route_destination && room_seen(room))
        ? destination : 0;
}

static bool verified_route_edge(const GraphEdge *edge) {
    unsigned direction = edge->dir_flags & GRAPH_DIRECTION_MASK;
    if (!edge->to) return !stateful_passage_destination(here.chapter, edge->from, direction);
    if (observed_transfer(here.chapter, edge)) return false;
    // Use live exits for teller returns and known one-way descents.
    if (edge->dir_flags & GRAPH_ONE_WAY) {
        unsigned kind = passage_kind(here.chapter, edge->from, direction, edge->to);
        if (kind == PASSAGE_LIVE_RETURN || kind == PASSAGE_LIVE_DESCENT) return false;
    }
    if (!room_seen(edge->to) || known_travel_destination(here.chapter, edge->from, direction) != edge->to)
        return false;
    return !(edge->dir_flags & GRAPH_CONDITIONAL) || available_travel_destination(edge->from, direction);
}

// Where the story's untied rope would lower the player, while a route plans for it.
static unsigned rope_landing;

static bool rope_descent(unsigned room, unsigned direction) {
    return route_rules()->rope_descent && route_rules()->rope_descent(room, direction);
}

static uint8_t visited_path_with_rope(unsigned room, unsigned direction) {
    if (rope_descent(room, direction)) return (uint8_t)rope_landing;
    return route_path_destination(room, direction);
}

static bool verified_route_edge_with_rope(const GraphEdge *edge) {
    return !rope_descent(edge->from, edge->dir_flags & GRAPH_DIRECTION_MASK) &&
           verified_route_edge(edge);
}

void refresh_route_guidance(void) {
    world_route_len = 0;
    if (route_destination == here.room_object) route_destination = 0;
    if (route_destination) {
        world_route_len = world_graph_path(&graph, here.room_object, route_destination,
                                           world_route_directions, world_route_rooms,
                                           sizeof(world_route_directions), false, 0,
                                           route_path_destination, verified_route_edge);
        rope_landing = !world_route_len && route_rules()->rope_landing ? route_rules()->rope_landing(world.visited) : 0;
        if (rope_landing) {
            world_route_len = world_graph_path(&graph, here.room_object, route_destination,
                                               world_route_directions, world_route_rooms,
                                               sizeof(world_route_directions), false, 0,
                                               visited_path_with_rope, verified_route_edge_with_rope);
        }
        unsigned return_turns = return_turns_remaining(here.chapter, here.room_object);
        if (return_turns && world_route_len >= return_turns) world_route_len = 0;
        if (world_route_len) world_route_direction = world_route_directions[0];
    }
}
