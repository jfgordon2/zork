#ifndef ZORK_TRAVEL_RULES_H
#define ZORK_TRAVEL_RULES_H

#include <stdbool.h>
#include <stdint.h>

#include "world_graph.h"

// What the three stories do when the player moves: exits that only ever refuse,
// passages that depend on the story's state (the trapdoor, the carousel, the
// boat, the Guardian, the museum's eras), and moves that carry the player
// somewhere the exit does not say. Rules that differ by story take the chapter
// (0, 1 or 2 for Zork I, II and III); all of them read the story as it is now.
// The generic rules are in travel_rules.c and ask each story's TravelRules
// (story/chapter_rules.h); the story-specific helpers declared here live in
// story/zorkN/travel.c.

// An exit property's size gives its kind: one byte is a plain exit, and the rest are
// these. A routine exit takes three bytes.
enum { EXIT_REFUSED = 2, EXIT_FLAG = 4, EXIT_DOOR = 5 };

// Zork III's museum in each of its three years, and the rooms each year uses.
typedef struct {
    uint16_t year;
    uint8_t entrance, technology, jewel, puzzle_entrance, side_room;
} MuseumEra;
enum { MUSEUM_ERA_COUNT = 3 };
extern const MuseumEra museum_eras[MUSEUM_ERA_COUNT];

// Zork II's angular maze in story object order, which gives its rooms stable numbers.
enum { ZORK2_ANGLED_ROOM_COUNT = 9 };
extern const uint8_t zork2_angled_rooms[ZORK2_ANGLED_ROOM_COUNT];

// A routine exit that goes the same way as another of the room's exits. The
// aliases are a bit set of directions that share the primary's routine.
typedef struct {
    uint8_t room, primary;
    uint16_t aliases;
} RoutineAlias;
unsigned routine_alias_path(const RoutineAlias *groups, unsigned count, unsigned room, unsigned direction);

unsigned shore_swim_direction(unsigned chapter, unsigned room);
bool always_refused(unsigned chapter, unsigned room, unsigned direction);
bool refusal_worth_reading(unsigned chapter, unsigned room, unsigned direction);
bool stream_boat_instruction(unsigned chapter, unsigned room, unsigned direction);
bool carousel_room(unsigned chapter, unsigned room);
bool carousel_stopped(unsigned chapter);
unsigned fixed_exit_destination(unsigned room, unsigned direction);
bool river_drift(unsigned chapter, unsigned from, unsigned to);
bool requires_boat(unsigned chapter, unsigned from, unsigned to);
bool boat_occupied_at(unsigned room);
bool trapdoor_open(void);
unsigned trapdoor_direction(unsigned chapter, unsigned from, unsigned to);
unsigned trapdoor_shut_behind(unsigned chapter, unsigned from, unsigned to);
bool river_current(unsigned chapter, unsigned to, const char *response);
unsigned rainbow_exit(unsigned room, unsigned direction);
bool player_carries_through_containers(unsigned chapter, unsigned object);
bool bank_teller_connection(unsigned chapter, unsigned from, unsigned to);
bool dome_descent(unsigned chapter, unsigned room, unsigned direction);
bool altar_descent(unsigned chapter, unsigned room, unsigned direction);
const char *path_restriction(unsigned chapter, unsigned room, unsigned direction, unsigned fixed);
unsigned zork1_maze_descent(unsigned chapter, unsigned room, unsigned direction);
unsigned stateful_passage_destination(unsigned chapter, unsigned room, unsigned direction);
bool movable_container(unsigned chapter, unsigned container);
bool balloon_flight_room(unsigned room);
bool mirror_interior(unsigned chapter, unsigned room);
bool zork1_mirror_crossing(unsigned chapter, unsigned from, unsigned to);
bool cage_transfer(unsigned chapter, unsigned from, unsigned to);
bool volcano_escape(unsigned chapter, unsigned from, unsigned to);
bool bank_portal(unsigned chapter, unsigned from, unsigned to);
bool banker_escort(unsigned chapter, unsigned from, unsigned to);
bool museum_time_jump(unsigned chapter, unsigned from, unsigned to);
bool scenic_vista_return_edge(unsigned chapter, const GraphEdge *edge);
bool scenic_vista_return(unsigned chapter, unsigned to, const char *response);
bool forced_surface(unsigned chapter, unsigned from, unsigned to, const char *response);
bool cliff_rope_lift(unsigned chapter, unsigned from, unsigned to);
bool rotating_prison_cell(unsigned room);
bool prison_rotation(unsigned chapter, unsigned from, unsigned to);
bool dungeon_admission(unsigned chapter, unsigned from, unsigned to);
bool observed_transfer(unsigned chapter, const GraphEdge *edge);
bool reachable_in_bag(unsigned chapter, unsigned object);
bool dome_rope_available(unsigned chapter);

unsigned scenic_vista_turns_remaining(unsigned chapter, unsigned room);
unsigned room_list_number(const uint8_t *rooms, unsigned count, unsigned room);
unsigned angled_room_number(unsigned chapter, unsigned room);
unsigned maze_room_index(unsigned chapter, unsigned room);
unsigned known_travel_destination(unsigned chapter, unsigned room, unsigned direction);
unsigned canonical_fixed_path(unsigned chapter, unsigned room, unsigned direction, unsigned destination);
unsigned canonical_routine_path(unsigned chapter, unsigned room, unsigned direction);
unsigned canonical_traversal_direction(unsigned chapter, unsigned room, unsigned direction, unsigned destination);

#endif
