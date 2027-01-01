#ifndef ZORK_TRAVEL_RULES_H
#define ZORK_TRAVEL_RULES_H

#include <stdbool.h>
#include <stdint.h>

#include "audio.h"
#include "world_graph.h"

// What the three stories do when the player moves: exits that only ever refuse,
// passages that depend on the story's state, and moves that carry the player
// somewhere the exit does not say. Rules that differ by story take the chapter
// (0, 1 or 2 for Zork I, II and III); all of them read the story as it is now.
// They are in travel_rules.c, which asks each story's TravelRules
// (story/chapter_rules.h); each story's own helpers are declared in its
// story/zorkN/rules.h.

// An exit property's size gives its kind: one byte is a plain exit, and the rest are
// these. A routine exit takes three bytes.
enum { EXIT_REFUSED = 2, EXIT_FLAG = 4, EXIT_DOOR = 5 };

// A Paths row taken with a command, such as launching a boat from the shore.
// It takes no exit property, so it sits past GRAPH_DIR_OTHER and the map
// never records it as a direction.
enum { PATH_COMMAND = GRAPH_DIR_OTHER + 1 };

// A routine exit that goes the same way as another of the room's exits. The
// aliases are a bit set of directions that share the primary's routine.
typedef struct {
    uint8_t room, primary;
    uint16_t aliases;
} RoutineAlias;
unsigned routine_alias_path(const RoutineAlias *groups, unsigned count, unsigned room, unsigned direction);

bool always_refused(unsigned chapter, unsigned room, unsigned direction);
bool refusal_worth_reading(unsigned chapter, unsigned room, unsigned direction);
unsigned fixed_exit_destination(unsigned room, unsigned direction);
bool player_carries_through_containers(unsigned chapter, unsigned object);
const char *path_restriction(unsigned chapter, unsigned room, unsigned direction, unsigned fixed);
unsigned stateful_passage_destination(unsigned chapter, unsigned room, unsigned direction);
bool movable_container(unsigned chapter, unsigned container);
// The headings PUSH takes for object, as push_headings; 0 where any heading may be tried.
unsigned push_headings(unsigned chapter, unsigned object);
bool observed_transfer(unsigned chapter, const GraphEdge *edge);
bool reachable_in_bag(unsigned chapter, unsigned object);

// The story's answers to TravelRules' hooks, with a default where it has none.
unsigned swim_direction(unsigned chapter, unsigned room);
const char *swim_command(unsigned chapter);
// Where the room's command exit leads (0 where it has none), with its Paths
// name and command when name and command are not NULL.
unsigned command_exit(unsigned chapter, unsigned room, const char **name, const char **command);
// The room where Dive does more than the stock reply to jumping, or 0.
unsigned dive_room(unsigned chapter);
bool instruction_exit(unsigned chapter, unsigned room, unsigned direction);
bool spinning_room(unsigned chapter, unsigned room);
bool spin_stopped(unsigned chapter);
unsigned hatch_direction(unsigned chapter, unsigned from, unsigned to);
unsigned exit_shut_behind(unsigned chapter, unsigned from, unsigned to);
unsigned arrival_kind(unsigned chapter, unsigned from, unsigned to, const char *response, unsigned events);
bool moving_room(unsigned chapter, unsigned room);
unsigned passage_kind(unsigned chapter, unsigned from, unsigned direction, unsigned to);
unsigned return_turns_remaining(unsigned chapter, unsigned room);

unsigned room_list_number(const uint8_t *rooms, unsigned count, unsigned room);
unsigned angled_room_number(unsigned chapter, unsigned room);
unsigned maze_room_index(unsigned chapter, unsigned room);
unsigned known_travel_destination(unsigned chapter, unsigned room, unsigned direction);
unsigned canonical_fixed_path(unsigned chapter, unsigned room, unsigned direction, unsigned destination);
unsigned canonical_routine_path(unsigned chapter, unsigned room, unsigned direction);
unsigned canonical_traversal_direction(unsigned chapter, unsigned room, unsigned direction, unsigned destination);

#endif
