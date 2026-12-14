#ifndef ZORK_HINTS_H
#define ZORK_HINTS_H

#include <stdbool.h>
#include <stdint.h>
#include "chapter.h"
#include "save.h"

// The hint text for each story, and the rules behind Next steps. These read
// story state but keep none of their own; trilogy.c draws the screens.

enum { HINT_STEPS = 3 };

// Three graded hints for one room puzzle.
typedef struct {
    uint8_t room;
    const char *steps[HINT_STEPS];
} RoomHint;

// A story's room puzzle hints, in story/zorkN/next_steps.c.
typedef struct {
    const RoomHint *rooms;
    unsigned room_count;
} StoryHints;

// One InvisiClues entry. A question has clues; a section has none and lists
// count entries starting at first. Entry 0 of each guide is its top menu.
typedef struct {
    const char *title;
    const char *const *clues;
    uint16_t parent, first, count;
} HintEntry;

// A guide question offered in a room, when target (0 for none) is nearby.
typedef struct {
    uint8_t chapter, room;
    uint16_t target, entry;
    const char *label;
} ContextHint;

const HintEntry *hint_guide(unsigned chapter);
// The guide question with this exact title, or NULL.
const RoomHint *room_hint(unsigned chapter, unsigned room);
// The row-th guide question offered in room, counting only those whose
// target is in nearby. NULL past the last one.
const ContextHint *context_hint(unsigned chapter, unsigned room, const Targets *nearby, unsigned row);

enum { NEXT_STEP_LIMIT = 4, NEXT_STEP_CANDIDATES = 24 };

// A suggestion appears once the player has found the puzzle it is about and
// disappears when the story state shows it solved. `room` is where it happens,
// so suggestions for the current room are listed first; 0 means anywhere.
// `topic` is the title of the InvisiClues question that answers it, if any.
// A suggestion with no text of its own shows that question's first clue.
typedef struct { uint8_t room; const char *text, *topic; } NextStep;
typedef struct {
    unsigned room;            // Where the player is.
    const uint8_t *visited;   // The run's visited map.
    NextStep items[NEXT_STEP_CANDIDATES];
    unsigned count;
} NextStepList;

// Every suggestion that applies now, in story order.
void next_steps_collect(NextStepList *list, unsigned chapter, unsigned room,
                        const uint8_t visited[VISITED_BYTES]);
// Fills steps with up to NEXT_STEP_LIMIT suggestions, those for the current
// room first and the rest in story order.
unsigned next_steps_ranked(unsigned chapter, unsigned room, const uint8_t visited[VISITED_BYTES],
                           NextStep steps[NEXT_STEP_LIMIT]);
// The guide question a suggestion links to, or NULL when it has none.
const HintEntry *next_step_hint(unsigned chapter, const NextStep *step);
// Whether a suggestion for this room links to a guide question.
bool next_steps_nudge(unsigned chapter, unsigned room, const uint8_t visited[VISITED_BYTES]);

#endif
