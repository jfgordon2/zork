#ifndef ZORK_STORY_ATTRIBUTES_H
#define ZORK_STORY_ATTRIBUTES_H

// Attribute numbers that mean the same thing in all three stories.
// Infocom's compiler numbered the lower flags differently in each game, so
// touched, worn, invisible and transparent live in each game's ids.h.
enum {
    ATTR_OPEN = 11, ATTR_NO_DESCRIPTION = 14, ATTR_READABLE = 16, ATTR_PORTABLE = 17,
    ATTR_CONTAINER = 18, ATTR_LIT = 19, ATTR_EDIBLE = 20, ATTR_DOOR = 22,
    ATTR_CLIMBABLE = 23, ATTR_WEAPON = 29, ATTR_ACTOR = 30, ATTR_LIGHT = 31
};

#endif
