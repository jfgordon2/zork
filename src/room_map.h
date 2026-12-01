#ifndef ZORK_ROOM_MAP_H
#define ZORK_ROOM_MAP_H

#include <stdbool.h>
#include <stdint.h>

enum { MAP_CELLS = 9, MAP_CENTER = 4, MAP_NO_DIRECTION = 12 };
enum { MAP_STYLE_NONE, MAP_STYLE_TWO_WAY, MAP_STYLE_UNRETURNED,
       MAP_STYLE_CONDITIONAL, MAP_STYLE_ONE_WAY, MAP_STYLE_STATIC };

typedef struct {
    uint8_t room;
    uint8_t style;
} MapCell;

unsigned map_direction(bool vertical, unsigned cell);
void draw_room_map(const MapCell cells[MAP_CELLS], bool vertical, unsigned cursor, unsigned current);

#endif
