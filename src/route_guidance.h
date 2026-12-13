#ifndef ZORK_ROUTE_GUIDANCE_H
#define ZORK_ROUTE_GUIDANCE_H

#include <stdint.h>

// Shared by the turn loop, Paths, the room view, and the map.
// The largest bundled story has 111 rooms with exits.
enum { WORLD_ROUTE_CAP = 128 };

// The marked room, and the route to it from where the player stands. The
// directions and the mark stay in IWRAM, which is where they fit.
extern uint8_t route_destination;
extern uint8_t world_route_rooms[WORLD_ROUTE_CAP];
extern uint8_t world_route_directions[WORLD_ROUTE_CAP];
extern unsigned world_route_len;
extern uint8_t world_route_direction;

unsigned available_travel_destination(unsigned room, unsigned direction);
uint8_t route_path_destination(unsigned room, unsigned direction);
void refresh_route_guidance(void);

#endif
