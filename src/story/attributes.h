#ifndef ZORK_STORY_ATTRIBUTES_H
#define ZORK_STORY_ATTRIBUTES_H

// Attribute and property numbers that mean the same thing in all three stories.
// Infocom's compiler numbered the lower flags differently in each game, so
// touched, worn, invisible and transparent live in each game's ids.h.
enum {
    ATTR_OPEN = 11, ATTR_NO_DESCRIPTION = 14, ATTR_READABLE = 16, ATTR_PORTABLE = 17,
    ATTR_CONTAINER = 18, ATTR_LIT = 19, ATTR_EDIBLE = 20, ATTR_DOOR = 22,
    ATTR_CLIMBABLE = 23,
    ATTR_RUINED = 24, // on a room: flooded, collapsed or blown up, and closed for good
    ATTR_WEAPON = 29, ATTR_ACTOR = 30, ATTR_LIGHT = 31
};

// Exit properties, the same in all three stories.
enum {
    PROP_NORTH = 31, PROP_EAST = 30, PROP_SOUTH = 28, PROP_WEST = 29,
    PROP_NORTHEAST = 27, PROP_SOUTHEAST = 25, PROP_SOUTHWEST = 24, PROP_NORTHWEST = 26,
    PROP_UP = 23, PROP_DOWN = 22, PROP_IN = 21, PROP_OUT = 20
};

#endif
