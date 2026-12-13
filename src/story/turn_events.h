#ifndef ZORK_STORY_TURN_EVENTS_H
#define ZORK_STORY_TURN_EVENTS_H

// Outcomes of one story turn, before choosing which sound to play.
enum {
    TURN_VICTORY = 1u << 0,
    TURN_DEATH = 1u << 1,
    TURN_BAT_CARRY = 1u << 2,
    TURN_WRECK = 1u << 3,
    TURN_REVIVAL = 1u << 4,
    TURN_DUNGEON_ADMISSION = 1u << 5
};

#endif
