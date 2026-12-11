#ifndef ZORK_UI_ROUTE_WARNINGS_H
#define ZORK_UI_ROUTE_WARNINGS_H

// What the room view, the Paths menu and the map warn about before the player
// moves: a step to take before the marked route is safe (a light or the rope),
// and dangers in the room itself, with the way out where there is one.

// A step the route needs first: "Tie rope to railing", or a light for a route
// that would leave the player in the dark. NULL when the route is ready.
const char *route_rope_hint(void);
const char *route_light_hint(void);

extern const char low_air_warning[], flood_warning[], vista_return_warning[],
    wide_ledge_warning_text[];

// A danger in the player's room, or NULL. When escape is not NULL it gets the
// direction out of the danger, or GRAPH_DIR_OTHER when there is none to show.
const char *room_hazard_warning(unsigned *escape);
// A danger with no single way out, such as Zork II's Wide Ledge collapsing.
const char *wide_ledge_warning(void);
// Either of the two above.
const char *room_warning(void);
// The direction out of the room's danger, or GRAPH_DIR_OTHER.
unsigned urgent_route_direction(void);

#endif
