#ifndef ZORK_STORY_NEXT_STEPS_H
#define ZORK_STORY_NEXT_STEPS_H

#include "../hints.h"

// Shared by each story's Next steps rules.

static inline bool seen(const NextStepList *list, unsigned room) {
    return visited_has(list->visited, room);
}

static inline void suggest(NextStepList *list, bool when, unsigned room, const char *text, const char *topic) {
    if (when && list->count < NEXT_STEP_CANDIDATES)
        list->items[list->count++] = (NextStep){(uint8_t)room, text, topic};
}

static inline bool carried_by(unsigned object, unsigned player) {
    unsigned holder = z_parent(object);
    return holder && (holder == player || z_parent(holder) == player);
}

#endif
