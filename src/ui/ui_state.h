#ifndef ZORK_UI_STATE_H
#define ZORK_UI_STATE_H

#include <stdbool.h>
#include <stdint.h>

#include "../chapter.h"
#include "../puzzle_map.h"
#include "../save.h"
#include "../world_graph.h"
#include "../zmachine.h"

// The state the app's screens share. trilogy.c owns these; screens that have
// moved into their own files read them through this header.

typedef enum {
    LAUNCHER, SLOT, EXPLORE, BAG, NEARBY, VERBS, CATEGORIES, GROUP, ORDERS_MENU,
    SECOND_OBJECT, HEADING, DIAL, ROOM_ACTIONS, SPEAK, LETTERS, WORDS,
    PATHS, PAUSE, MAP, TEXT_REVIEW, STORY_LOG, COMMAND, CONTROLS, RETURN_CONFIRM, FINISHED,
    FINISHED_MENU, RESTORE_CONFIRM, LEARNED_SPELLS, HINTS, HINT_BROWSER, NEXT_STEPS, AUDIO_SETTINGS,
    HINT_HOME, ACHIEVEMENTS, ACHIEVEMENT_DETAIL, DESCRIPTION_SETTINGS, DIFFICULTY_SETTINGS,
    TRILOGY_ACHIEVEMENTS, ACHIEVEMENT_RESET_CONFIRM
} Screen;

// Navigation: the screen showing and the row selected on it.
extern Screen screen;
extern unsigned selected;

// Where the player is: the story being played (0, 1 or 2 for Zork I, II and
// III), the room's object and name, and whether it is dark.
extern unsigned chapter, room_object;
extern char room_name[Z_NAME_MAX];
extern bool dark;

// What the player has learned of the world: the rooms visited, the exits seen,
// and the room where each item was last seen.
extern WorldGraph graph;
extern uint8_t visited[VISITED_BYTES];
extern uint8_t last_seen_item_room[ITEM_ROOM_COUNT];
// The targets the player can act on in the room, in story order.
extern Targets nearby;
// The Royal Puzzle's tiles as the player has seen them, in Zork III.
extern PuzzleMap puzzle_map;

// How the last turn left things: whether the story is still working on a
// command, whether the chapter has ended (and, for Zork III, ended well), and
// whether the room has a hint worth pointing out.
extern bool busy, finished_prompt, successful_ending, hint_nudge;

static inline bool room_seen(unsigned id) {
    return visited_has(visited, id);
}

#endif
