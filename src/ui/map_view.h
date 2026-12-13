#ifndef ZORK_UI_MAP_VIEW_H
#define ZORK_UI_MAP_VIEW_H

#include <stdbool.h>
#include <stdint.h>

#include "../world_graph.h"
#include "../world_map.h"
#include "../zmachine.h"

// The map screen: the explored rooms laid out around the player, the room the
// cursor is on. Selecting a destination starts the shared route guidance.

// What the map is showing: the room it was opened from (or loaded with L/R),
// the rooms laid out around it, the view's centre and the room under the cursor.
extern unsigned map_room;
extern WorldNode world_nodes[WORLD_NODE_CAP];
extern unsigned world_count;
extern int16_t world_cx, world_cy;
extern uint8_t world_selected;
extern bool world_ready;

void world_label(uint8_t room, char out[Z_NAME_MAX]);
const char *current_room_label(char out[Z_NAME_MAX]);
const char *path_entry_warning(unsigned room, unsigned direction);
void open_map(void);
void map_pressed(uint16_t pressed);
void draw_map(void);

// The map's own steps, exposed for the button replay test.
unsigned map_edge_direction(const GraphEdge *edge);
unsigned map_connection_style(const GraphEdge *edge);
bool world_node_present(unsigned room);
unsigned world_node_index(unsigned room);
WorldPatterns map_patterns(void);
unsigned world_node_ports(unsigned index);
void build_world_view(void);
unsigned vertical_exit(unsigned focus, unsigned direction);
unsigned map_vertical_destination(uint16_t key);
void map_select_room(unsigned room);
void map_move_cursor(int dx, int dy);
bool map_can_mark(void);
bool map_maze_directions(char cue[32]);
const char *map_transfer_hint(void);

#endif
