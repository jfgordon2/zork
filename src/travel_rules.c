#include "travel_rules.h"

#include <stddef.h>

#include "chapter.h"
#include "story/chapter_rules.h"
#include "story/attributes.h"
#include "zmachine.h"

// The story only ever answers these with a refusal message. The lake shores in
// Zork III look the same, but Paths swims from them.
bool always_refused(unsigned chapter, unsigned room, unsigned direction) {
    const uint8_t *exit;
    return z_property(room, path_properties[direction], &exit) == EXIT_REFUSED &&
           direction != shore_swim_direction(chapter, room);
}

unsigned fixed_exit_destination(unsigned room, unsigned direction) {
    const uint8_t *exit;
    return z_property(room, path_properties[direction], &exit) == 1 ? exit[0] : 0;
}

bool player_carries_through_containers(unsigned chapter, unsigned object) {
    for (unsigned depth = 0, parent = z_parent(object); parent && depth < TARGET_LIMIT;
         depth++, parent = z_parent(parent))
        if (parent == chapters[chapter].player) return true;
    return false;
}

bool reachable_in_bag(unsigned chapter, unsigned object) {
    unsigned player = chapters[chapter].player;
    for (unsigned depth = 0, parent = z_parent(object); parent && depth < TARGET_LIMIT;
         depth++, parent = z_parent(parent)) {
        if (parent == player) return true;
        if (!z_attr(parent, ATTR_OPEN)) return false;
    }
    return false;
}

unsigned room_list_number(const uint8_t *rooms, unsigned count, unsigned room) {
    if (!room) return 0;
    for (unsigned i = 0; i < count; i++)
        if (rooms[i] == room) return i + 1;
    return 0;
}

static const TravelRules *travel(unsigned chapter) { return chapter_rules[chapter].travel; }

bool refusal_worth_reading(unsigned chapter, unsigned room, unsigned direction) {
    const TravelRules *rules = travel(chapter);
    return rules->refusal_worth_reading && rules->refusal_worth_reading(room, direction);
}

const char *path_restriction(unsigned chapter, unsigned room, unsigned direction, unsigned fixed) {
    const TravelRules *rules = travel(chapter);
    return rules->path_restriction ? rules->path_restriction(room, direction, fixed) : NULL;
}

unsigned stateful_passage_destination(unsigned chapter, unsigned room, unsigned direction) {
    if (direction >= GRAPH_DIR_OTHER) return 0;
    const TravelRules *rules = travel(chapter);
    return rules->passage_destination ? rules->passage_destination(room, direction) : 0;
}

bool movable_container(unsigned chapter, unsigned container) {
    const TravelRules *rules = travel(chapter);
    return rules->movable_container && rules->movable_container(container);
}

bool observed_transfer(unsigned chapter, const GraphEdge *edge) {
    if (!edge->to) return false;
    if (edge->dir_flags & GRAPH_TRANSFER) return true;
    const TravelRules *rules = travel(chapter);
    return rules->observed_transfer && rules->observed_transfer(edge);
}

unsigned known_travel_destination(unsigned chapter, unsigned room, unsigned direction) {
    const TravelRules *rules = travel(chapter);
    if (direction >= GRAPH_DIR_OTHER || (rules->unplanned_exit && rules->unplanned_exit(room, direction)))
        return 0;
    unsigned destination = fixed_exit_destination(room, direction);
    if (destination == room) return 0;
    if (path_restriction(chapter, room, direction, destination)) return 0;
    return rules->known_destination ? rules->known_destination(room, direction, destination) : destination;
}

static unsigned path_exit_rank(unsigned chapter, unsigned room, unsigned direction, unsigned destination) {
    const TravelRules *rules = travel(chapter);
    if (rules->preferred_path && rules->preferred_path(room, direction)) return 0;
    unsigned opposite = world_graph_opposite(direction);
    unsigned axis = direction < opposite ? direction : opposite;
    const uint8_t *exit;
    bool returns = z_property(destination, path_properties[opposite], &exit) == 1 &&
                   exit[0] == room;
    // Prefer reversible directions, then a real Up/Down pair over a compass
    // shortcut. Opposite directions share a rank so both ends of a tie agree.
    if (returns && axis == 8) return 0;
    return axis + (returns ? 1 : 13);
}

static bool fixed_path_alias_allowed(unsigned chapter, unsigned room, unsigned destination) {
    // These cases shared a listed destination but did not produce successful
    // equivalent moves in the audit. Preserve both story choices.
    const TravelRules *rules = travel(chapter);
    return !(rules->path_alias_blocked && rules->path_alias_blocked(room, destination));
}

unsigned canonical_fixed_path(unsigned chapter, unsigned room, unsigned direction, unsigned destination) {
    if (!destination || destination == room || !fixed_path_alias_allowed(chapter, room, destination))
        return direction;
    unsigned best = direction, best_rank = path_exit_rank(chapter, room, direction, destination);
    for (unsigned candidate = 0; candidate < 12; candidate++) {
        if (candidate == direction || stream_boat_instruction(chapter, room, candidate)) continue;
        const uint8_t *exit;
        if (z_property(room, path_properties[candidate], &exit) != 1 || exit[0] != destination)
            continue;
        unsigned rank = path_exit_rank(chapter, room, candidate, destination);
        if (rank < best_rank || (rank == best_rank && candidate < best)) {
            best = candidate;
            best_rank = rank;
        }
    }
    return best;
}

unsigned routine_alias_path(const RoutineAlias *groups, unsigned count, unsigned room, unsigned direction) {
    for (unsigned i = 0; i < count; i++) {
        if (groups[i].room != room || !(groups[i].aliases & (1u << direction))) continue;
        unsigned primary = groups[i].primary;
        const uint8_t *property, *other;
        size_t size = z_property(room, path_properties[primary], &property);
        if (size < 2 || z_property(room, path_properties[direction], &other) != size) continue;
        size_t equal = 0;
        while (equal < size && property[equal] == other[equal]) equal++;
        if (equal == size) return primary;
    }
    return direction;
}

unsigned canonical_routine_path(unsigned chapter, unsigned room, unsigned direction) {
    const TravelRules *rules = travel(chapter);
    return rules->routine_path ? rules->routine_path(room, direction) : direction;
}

unsigned canonical_traversal_direction(unsigned chapter, unsigned room, unsigned direction, unsigned destination) {
    if (direction >= GRAPH_DIR_OTHER || !destination) return direction;
    const TravelRules *rules = travel(chapter);
    unsigned fixed = rules->fixed_traversal ? rules->fixed_traversal(room, direction, destination) : GRAPH_DIR_OTHER;
    if (fixed != GRAPH_DIR_OTHER) return fixed;
    const uint8_t *exit;
    if (z_property(room, path_properties[direction], &exit) == 1)
        return exit[0] == destination ? canonical_fixed_path(chapter, room, direction, destination) : direction;
    unsigned primary = canonical_routine_path(chapter, room, direction);
    unsigned known = primary != direction ? known_travel_destination(chapter, room, primary) : 0;
    return known && known != destination ? direction : primary;
}
