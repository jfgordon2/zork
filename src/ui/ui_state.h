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
    SECOND_OBJECT, HEADING, DIAL, ROOM_ACTIONS, SPEAK, SPEECH,
    PATHS, PAUSE, MAP, TEXT_REVIEW, STORY_LOG, COMMAND, CONTROLS, RETURN_CONFIRM, FINISHED,
    FINISHED_MENU, RESTORE_CONFIRM, LEARNED_SPELLS, HINTS, HINT_BROWSER, OBJECTIVES, AUDIO_SETTINGS,
    HINT_HOME, ACHIEVEMENTS, ACHIEVEMENT_DETAIL, DESCRIPTION_SETTINGS, DIFFICULTY_SETTINGS,
    TRILOGY_ACHIEVEMENTS, ACHIEVEMENT_RESET_CONFIRM, HOW_TO_PLAY, OBJECTIVE_NOTES, DEAD_END, DEAD_END_CONFIRM,
    SAVE_CONFIRM, DEATH_REPLY, OTHER_ACTIONS
} Screen;

// Navigation: the screen showing and the row selected on it.
typedef struct {
    Screen screen;
    unsigned selected;
} Navigation;
extern Navigation nav;

// Where the player is: the story being played (0, 1 or 2 for Zork I, II and
// III), the room's object and name, whether it is dark, and the targets the
// player can act on there, in story order.
typedef struct {
    unsigned chapter, room_object;
    char room_name[Z_NAME_MAX];
    bool dark;
    Targets nearby;
} Location;
extern Location here;

// What the player has learned of the world: the rooms visited, the story's
// notes (books read, people met; each story's ids.h numbers them), the room
// where each item was last seen, and the Royal Puzzle's tiles as the player
// has seen them in Zork III. The objectives found and done stay marked once
// met, one bit for each of the story's objectives (story_objectives).
typedef struct {
    uint8_t visited[VISITED_BYTES];
    uint8_t notes;
    uint32_t objectives_found, objectives_done;
    uint16_t clues_read; // which of the story's objective notes the player has read
    uint16_t trips_made; // which of the story's logged trips the player has made
    uint8_t last_seen_item_room[ITEM_ROOM_COUNT];
    PuzzleMap puzzle_map;
} WorldKnowledge;
extern WorldKnowledge world;
// The exits the player has seen. It stays apart from the rest because it
// lives in IWRAM.
extern WorldGraph graph;

// How the last turn left things: whether the story is still working on a
// command, whether the chapter has ended (and been won), and
// whether the room has had full attention and has an open, hinted goal.
typedef struct {
    bool busy, finished_prompt, successful_ending, hint_nudge;
} TurnStatus;
extern TurnStatus status;

static inline bool room_seen(unsigned id) {
    return visited_has(world.visited, id);
}

#endif
