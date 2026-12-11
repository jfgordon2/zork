#ifndef ZORK_UI_PATHS_H
#define ZORK_UI_PATHS_H

#include <stdint.h>

// The Paths menu: the exits from the player's room, in clockwise order, with
// the marked route, the way back, and anything an exit asks of the player.

// The exits listed, as direction numbers (path_names and path_commands index
// them), and how many there are.
extern uint8_t path_options[12];
extern unsigned path_count;
// For each direction, the listed direction that takes the same exit, or
// GRAPH_DIR_OTHER for one the story does not let the player take here.
extern uint8_t path_alias[12];

// Lists the exits from the player's room.
void collect_paths(void);
// The listed exit back to the room the player came from, or GRAPH_DIR_OTHER.
unsigned direction_to_previous_room(void);
// The listed exit the room view and Paths point to: out of a danger first,
// then the next step of the marked route. GRAPH_DIR_OTHER when there is none.
unsigned displayed_route_direction(void);

// Paths menu drawing: the warning or destination line beside the title, and
// the marks beside each exit.
void draw_path_destination(void);
void draw_path_marks(unsigned direction, int y, unsigned route_direction, unsigned back_direction,
                     unsigned urgent_direction);
const char *path_uncertainty(unsigned direction);
const char *path_movement_cue(unsigned direction);

// The story command that takes an exit.
const char *path_command(unsigned direction);

#endif
