#ifndef ZORK_UI_MAP_VIEW_H
#define ZORK_UI_MAP_VIEW_H

#include <stdbool.h>
#include <stdint.h>

#include "../world_graph.h"
#include "../world_map.h"
#include "../zmachine.h"

// The map screen: the explored rooms laid out around the player, the room the
// cursor is on, and the route to a room the player has marked. Route guidance
// lives here too, because marking a room on the map is how a route starts; the
// room view reads it to point the way.

// The largest bundled story has 111 rooms with exits.
enum { WORLD_ROUTE_CAP = 128 };

// The marked room, and the route to it from where the player stands. The
// directions and the mark stay in IWRAM, which is where they fit.
extern uint8_t route_destination;
extern uint8_t world_route_rooms[WORLD_ROUTE_CAP];
extern uint8_t world_route_directions[WORLD_ROUTE_CAP];
extern unsigned world_route_len;
extern uint8_t world_route_direction;

// What the map is showing: the room it was opened from (or loaded with L/R),
// the rooms laid out around it, the view's centre and the room under the cursor.
extern unsigned map_room;
extern WorldNode world_nodes[WORLD_NODE_CAP];
extern unsigned world_count;
extern int16_t world_cx, world_cy;
extern uint8_t world_selected;
extern bool world_ready;

// What the status line can warn about. The room view works these out, since they
// depend on the room and the player's light; the map only decides which to show.
typedef struct {
    const char *preparation; // A step to take before the route is safe, or NULL.
    const char *hazard;      // A danger in the room, or NULL.
    const char *ledge;       // The Wide Ledge warning when there is no hazard, or NULL.
    unsigned escape;         // The direction out of the hazard, or GRAPH_DIR_OTHER.
} MapWarnings;

unsigned available_travel_destination(unsigned room, unsigned direction);
void world_label(uint8_t room, char out[Z_NAME_MAX]);
const char *current_room_label(char out[Z_NAME_MAX]);
void refresh_route_guidance(void);
const char *path_entry_warning(unsigned room, unsigned direction);
void open_map(void);
void map_pressed(uint16_t pressed);
void map_draw(const MapWarnings *warnings);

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
uint8_t route_path_destination(unsigned room, unsigned direction);
bool verified_route_edge(const GraphEdge *edge);
bool map_can_mark(void);
bool map_maze_directions(char cue[32]);
const char *map_transfer_hint(void);

#endif
