#include "hints.h"
#include "story/chapter_rules.h"

// Hint text, and the generic part of Next steps; each story's suggestions are in
// story/zorkN/next_steps.c. The screens that show them live in trilogy.c.

static const RoomHint room_hints[] = {
    {0, ZORK1_CYCLOPS_ROOM, {"The Cyclops pays attention to what you carry.",
             "Offer him lunch, then think about what he asks for.",
             "Give him lunch and then the open bottle of water. He will fall asleep and leave the stairs unguarded."}},
    {0, ZORK1_ALTAR, {"The book on the altar is worth reading closely.",
              "Pay attention to where the original lines of the commandment begin.",
              "Read the first letters of the commandment's lines. They spell a name that frightens the Cyclops."}},
    {0, ZORK1_LOUD_ROOM, {"Try a harmless command and notice what comes back to you.",
              "The sound in this room is part of the puzzle.",
              "Send ECHO from Choose command words, then take the platinum bar."}},
    {1, ZORK2_RIDDLE_ROOM, {"The door expects a spoken answer.",
              "Think of a place where people draw up water.",
              "Use Speak, then Answer, and select WELL."}},
    {1, ZORK2_CIRCULAR_ROOM, {"Look at the bucket, and consider what you can put in it.",
              "The bucket follows the weight of the water.",
              "Enter the bucket and pour water into it. Recover the water with the teapot to come back down."}},
    {1, ZORK2_MENHIR_ROOM, {"The stone can be moved with help from magic.",
              "The white book explains how to direct the Wizard's wand.",
              "Aim or wave the wand at the menhir. Then use Say to cast FLOAT."}},
    {2, ZORK3_FLATHEAD_OCEAN_181, {"Watch the water for someone who might hear you.",
              "When the ship comes in sight, try getting the sailor's attention.",
              "Use Hail sailor while the ship is visible. Take what the sailor throws you."}},
    {2, ZORK3_BEAM_ROOM, {"The light beam is part of a mechanism.",
                          "Leave something solid in the beam, then try the controls nearby.",
                          "Use the sword to interrupt the beam. Press the red button in the Button Room, then go north into the mirror."}},
    {2, ZORK3_ROYAL_PUZZLE_ROOM, {"Look to survey the square around you.",
                                  "Sandstone walls can slide. Marble walls stay put.",
                                  "At the starting square, push the east wall, then use Paths to move south."}}
};

#include "invisiclues.inc"

const HintEntry *hint_guide(unsigned chapter) {
    return invisiclues[chapter];
}

const RoomHint *room_hint(unsigned chapter, unsigned room) {
    for (unsigned i = 0; i < sizeof(room_hints) / sizeof(room_hints[0]); i++)
        if (room_hints[i].chapter == chapter && room_hints[i].room == room) return &room_hints[i];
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

void next_steps_collect(NextStepList *list, unsigned chapter, unsigned room,
                        const uint8_t visited[VISITED_BYTES]) {
    list->count = 0;
    list->room = room;
    list->visited = visited;
    chapter_rules[chapter].next_steps(list, chapters[chapter].player);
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

const HintEntry *hint_find_topic(unsigned chapter, const char *title) {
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
