#ifndef ZORK_STORY_NEXT_STEPS_H
#define ZORK_STORY_NEXT_STEPS_H

#include "../hints.h"

// Shared by each story's Next steps rules.

static inline bool seen(const NextStepList *list, unsigned room) {
    return visited_has(list->visited, room);
}

static inline void suggest(NextStepList *list, bool when, unsigned room, const char *text, const char *topic) {
    if (when && list->count < NEXT_STEP_CANDIDATES)
        list->items[list->count++] = (NextStep){(uint8_t)room, list->objective, false, text, topic};
}

// A suggestion that cannot wait: its objective goes first, tagged Now.
static inline void warn(NextStepList *list, bool when, unsigned room, const char *text, const char *topic) {
    unsigned before = list->count;
    suggest(list, when, room, text, topic);
    if (list->count > before) list->items[before].urgent = true;
}

// Notes whether an objective is found and done now, and makes the suggestions
// that follow its steps.
static inline void track(NextStepList *list, unsigned objective, bool found, bool done) {
    list->objective = (uint8_t)objective;
    if (found) list->found |= 1u << objective;
    if (done) list->done |= 1u << objective;
}

// Adds a part to an objective's detail: shown once it is obvious from the story.
static inline void objective_part(ObjectiveDetail *detail, const char *text, bool shown, bool done) {
    if (detail->part_count < OBJECTIVE_PART_MAX)
        detail->parts[detail->part_count++] = (ObjectivePart){text, shown, done};
}

static inline bool carried_by(unsigned object, unsigned player) {
    unsigned holder = z_parent(object);
    return holder && (holder == player || z_parent(holder) == player);
}

#endif
