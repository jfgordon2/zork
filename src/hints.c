#include "hints.h"
#include "story/chapter_rules.h"
#include "text.h"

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

// The room this turn started in, while objectives_update collects; 0 otherwise.
static unsigned collect_came_from;

void next_steps_collect(NextStepList *list, unsigned chapter, unsigned room,
                        const uint8_t visited[VISITED_BYTES]) {
    list->count = 0;
    list->room = room;
    list->came_from = collect_came_from;
    list->visited = visited;
    list->objective = NO_OBJECTIVE;
    list->found = list->done = 0;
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
    // Warnings, then this room's, then the rest.
    for (unsigned pass = 0; pass < 3; pass++)
        for (unsigned i = 0; i < list.count && count < NEXT_STEP_LIMIT; i++)
            if ((list.items[i].urgent ? 0u : list.items[i].room == room ? 1u : 2u) == pass)
                steps[count++] = list.items[i];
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

const StoryObjectives *story_objectives(unsigned chapter) {
    return chapter_rules[chapter].objectives;
}

void objective_detail(unsigned chapter, unsigned objective, const uint8_t visited[VISITED_BYTES],
                      ObjectiveDetail *detail) {
    const StoryObjectives *goals = story_objectives(chapter);
    *detail = (ObjectiveDetail){0};
    if (goals->detail) goals->detail(objective, visited, detail);
}

void objective_notes_read(unsigned chapter, const char *response, uint16_t *read, uint32_t *found) {
    const StoryObjectives *goals = story_objectives(chapter);
    for (unsigned i = 0; i < goals->note_count; i++) {
        const ObjectiveNote *note = &goals->notes[i];
        if ((*read & (1u << i)) || !text_has(response, note->match)) continue;
        *read |= (uint16_t)(1u << i);
        if (note->reveals) *found |= 1u << note->objective;
    }
}

void trip_log_record(unsigned chapter, unsigned entered_from, unsigned from, unsigned to, uint16_t *trips) {
    const TripLog *log = story_objectives(chapter)->trip_log;
    if (!log || from != log->through) return;
    for (unsigned i = 0; i < log->count; i++)
        if (log->trips[i].from == entered_from && log->trips[i].to == to) *trips |= (uint16_t)(1u << i);
}

// The trip log as a note, one line for each trip made.
static char trip_log_text[TRIP_LOG_MAX * 48];
static ObjectiveNote trip_log_note;

static const ObjectiveNote *trip_log_as_note(const TripLog *log, uint16_t trips) {
    unsigned length = 0;
    trip_log_text[0] = 0;
    for (unsigned i = 0; i < log->count; i++) {
        if (!(trips & (1u << i))) continue;
        if (length && length + 1 < sizeof trip_log_text) trip_log_text[length++] = '\n';
        for (const char *c = log->trips[i].text; *c && length + 1 < sizeof trip_log_text; c++)
            trip_log_text[length++] = *c;
        trip_log_text[length] = 0;
    }
    trip_log_note = (ObjectiveNote){log->objective, false, log->where, NULL, trip_log_text, NULL};
    return &trip_log_note;
}

unsigned objective_notes(unsigned chapter, unsigned objective, uint16_t read, uint16_t trips,
                         const ObjectiveNote *notes[OBJECTIVE_NOTE_MAX]) {
    const StoryObjectives *goals = story_objectives(chapter);
    unsigned count = 0;
    for (unsigned i = 0; i < goals->note_count && count < OBJECTIVE_NOTE_MAX; i++)
        if ((read & (1u << i)) && goals->notes[i].objective == objective) notes[count++] = &goals->notes[i];
    const TripLog *log = goals->trip_log;
    uint16_t made = log ? (uint16_t)(trips & ((1u << log->count) - 1)) : 0;
    if (made && log->objective == objective && count < OBJECTIVE_NOTE_MAX)
        notes[count++] = trip_log_as_note(log, made);
    return count;
}

// The suggestion that speaks for an objective: a warning first, then one for
// this room, then the first in story order. -1 when none applies.
static int objective_step(const NextStepList *steps, unsigned id, unsigned room) {
    int best = -1, best_rank = 0;
    for (unsigned i = 0; i < steps->count; i++) {
        const NextStep *step = &steps->items[i];
        if (step->objective != id) continue;
        int rank = step->urgent ? 3 : step->room == room ? 2 : 1;
        if (rank > best_rank) {
            best_rank = rank;
            best = (int)i;
        }
    }
    return best;
}

void objectives_update(ObjectiveList *list, unsigned chapter, unsigned room, unsigned came_from,
                       const uint8_t visited[VISITED_BYTES], uint32_t *found, uint32_t *done) {
    const StoryObjectives *goals = story_objectives(chapter);
    NextStepList steps;
    collect_came_from = came_from;
    next_steps_collect(&steps, chapter, room, visited);
    collect_came_from = 0;
    uint32_t live = 0, passing = 0;
    for (unsigned i = 0; i < steps.count; i++)
        if (steps.items[i].objective < goals->count) live |= 1u << steps.items[i].objective;
    for (unsigned i = 0; i < goals->count; i++)
        if (goals->items[i].passing) passing |= 1u << i;
    // A staged step shows its objective has been found. Done counts only for a
    // found objective, so nothing is checked off before the player meets it.
    *found |= (steps.found | live) & ~passing;
    *done |= steps.done & *found;
    if (!list) return;

    // Warnings, then this room's, then the rest still open, then those done.
    list->count = 0;
    for (unsigned pass = 0; pass < 4; pass++)
        for (unsigned i = 0; i < goals->count; i++) {
            uint32_t bit = 1u << i;
            if (!(*found & bit) && !(passing & live & bit)) continue;
            const Objective *goal = &goals->items[i];
            TrackedObjective row;
            int step = objective_step(&steps, i, room);
            row.id = (uint8_t)i;
            row.done = (*done & bit) != 0;
            row.live = step >= 0;
            if (row.live) {
                row.step = steps.items[step];
            } else {
                row.step = (NextStep){goal->room, (uint8_t)i, false, goal->step, goal->topic};
                if (!row.step.text) {
                    const HintEntry *topic = goal->topic ? hint_find_topic(chapter, goal->topic) : NULL;
                    row.step.text = topic ? topic->clues[0] : goal->topic;
                }
            }
            row.now = row.live && row.step.urgent;
            row.here = row.live ? row.step.room == room : !row.done && goal->room == room;
            unsigned rank = row.now ? 0 : row.here ? 1 : row.done ? 3 : 2;
            if (rank != pass) continue;
            list->items[list->count++] = row;
        }
}
