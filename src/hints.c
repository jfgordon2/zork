#include "hints.h"
#include "story/chapter_rules.h"

// Hint text, and the generic part of Next steps; each story's suggestions and
// room hints are in story/zorkN/next_steps.c. The screens that show them live in trilogy.c.

#include "invisiclues.inc"

const HintEntry *hint_guide(unsigned chapter) {
    return invisiclues[chapter];
}

const RoomHint *room_hint(unsigned chapter, unsigned room) {
    const StoryHints *hints = chapter_rules[chapter].hints;
    for (unsigned i = 0; i < hints->room_count; i++)
        if (hints->rooms[i].room == room) return &hints->rooms[i];
    return NULL;
}

static bool hint_target_nearby(const Targets *nearby, unsigned target) {
    if (!target) return true;
    for (unsigned i = 0; i < nearby->count; i++)
        if (nearby->id[i] == target) return true;
    return false;
}

const ContextHint *context_hint(unsigned chapter, unsigned room, const Targets *nearby, unsigned row) {
    for (unsigned i = 0; i < sizeof(contextual_hints) / sizeof(contextual_hints[0]); i++) {
        const ContextHint *hint = &contextual_hints[i];
        if (hint->chapter != chapter || hint->room != room || !hint_target_nearby(nearby, hint->target)) continue;
        if (!row) return hint;
        row--;
    }
    return NULL;
}

static const HintEntry *hint_find_topic(unsigned chapter, const char *title);

void next_steps_collect(NextStepList *list, unsigned chapter, unsigned room,
                        const uint8_t visited[VISITED_BYTES]) {
    list->count = 0;
    list->room = room;
    list->visited = visited;
    chapter_rules[chapter].next_steps(list, chapters[chapter].player);
    for (unsigned i = 0; i < list->count; i++) {
        NextStep *step = &list->items[i];
        if (step->text) continue;
        const HintEntry *topic = step->topic ? hint_find_topic(chapter, step->topic) : NULL;
        step->text = topic ? topic->clues[0] : step->topic;
    }
}

unsigned next_steps_ranked(unsigned chapter, unsigned room, const uint8_t visited[VISITED_BYTES],
                           NextStep steps[NEXT_STEP_LIMIT]) {
    NextStepList list;
    next_steps_collect(&list, chapter, room, visited);
    unsigned count = 0;
    for (unsigned pass = 0; pass < 2; pass++)
        for (unsigned i = 0; i < list.count && count < NEXT_STEP_LIMIT; i++)
            if ((list.items[i].room == room) == (pass == 0)) steps[count++] = list.items[i];
    return count;
}

static const HintEntry *find_hint_topic_in(const HintEntry *guide, unsigned menu, const char *title) {
    for (unsigned i = guide[menu].first; i < guide[menu].first + guide[menu].count; i++) {
        const HintEntry *found = guide[i].clues ? (text_equal(guide[i].title, title) ? &guide[i] : NULL) :
                                 find_hint_topic_in(guide, i, title);
        if (found) return found;
    }
    return NULL;
}

static const HintEntry *hint_find_topic(unsigned chapter, const char *title) {
    return find_hint_topic_in(invisiclues[chapter], 0, title);
}

const HintEntry *next_step_hint(unsigned chapter, const NextStep *step) {
    return step->topic ? hint_find_topic(chapter, step->topic) : NULL;
}

bool next_steps_nudge(unsigned chapter, unsigned room, const uint8_t visited[VISITED_BYTES]) {
    NextStepList list;
    next_steps_collect(&list, chapter, room, visited);
    bool nudge = false;
    for (unsigned i = 0; i < list.count && !nudge; i++)
        nudge = list.items[i].room == room && next_step_hint(chapter, &list.items[i]);
    return nudge;
}
