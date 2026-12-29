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

enum { NEXT_STEP_LIMIT = 4, NEXT_STEP_CANDIDATES = 24, OBJECTIVE_MAX = 32, NO_OBJECTIVE = 0xff };

// One goal on the Objectives tracker. Each story lists its objectives in story
// order, and its Next steps rules say which are found and done. The title names
// the goal and never its answer. `step` is what the panel says, and what Hint 1
// says, while no staged suggestion applies. `room` is where Mark puts the map
// mark, or 0 where the goal is not in one room or naming the room would give the
// answer away. A passing objective lists only while one of its suggestions
// applies, is never checked off, and is not saved: dying, or a warning that
// belongs to no goal of its own.
typedef struct {
    uint8_t room;
    bool passing;
    const char *title, *step, *topic;
} Objective;

// What the tracker shows beside an objective, or beside the chapter's goal: the
// parts it breaks into, or a count toward a total. The tracker lists a part
// under its open objective once it is shown (obvious from the story) or done,
// and crosses it out when done; the rest are counted as more steps, so their
// names never give an answer away.
enum { OBJECTIVE_PART_MAX = 3 };
typedef struct { const char *text; bool shown, done; } ObjectivePart;
typedef struct {
    ObjectivePart parts[OBJECTIVE_PART_MAX];
    unsigned part_count;
    unsigned counted, total; // total 0 when there is no count; shown as "counted/total"
} ObjectiveDetail;

// A clue the story shows the player, kept as a note on its objective in the
// story's own words. It counts as read once a turn's reply contains `match`.
// `where` names where it was read, and `text` is the part of the story's words
// the note keeps, with a newline where the story starts a line and spaces after
// it for the story's indent. A note that reveals shows its objective as found
// once read; the rest wait until the objective shows, so they spoil nothing.
// `gloss`, when set, is this cartridge's own line under the story's words,
// saying what a clue points at without giving the answer.
enum { OBJECTIVE_NOTE_MAX = 16 };
typedef struct {
    uint8_t objective;
    bool reveals;
    const char *where, *match, *text;
    const char *gloss;
} ObjectiveNote;

// Trips the story moves the player on by its own rule, which the player works
// out by trying them, kept as one more note on an objective. A trip counts when
// a turn starts in `through`, entered from `from`, and ends in `to`; the note
// lists each trip made, in this order, and none that has not been made.
enum { TRIP_LOG_MAX = 16 };
typedef struct { uint8_t from, to; const char *text; } LoggedTrip;
typedef struct {
    uint8_t objective, through;
    const char *where;
    const LoggedTrip *trips;
    unsigned count;
} TripLog;

// A story's objectives, with the chapter's goal shown above them and the score
// that completes it. `detail` fills in an objective's parts or count, or the
// goal's when objective is NO_OBJECTIVE; NULL when the story has none.
typedef struct {
    const Objective *items;
    unsigned count;
    const char *goal;
    uint16_t best_score;
    void (*detail)(unsigned objective, const uint8_t visited[VISITED_BYTES], ObjectiveDetail *detail);
    const ObjectiveNote *notes;
    unsigned note_count;
    const TripLog *trip_log; // NULL when the story keeps none
} StoryObjectives;

// A suggestion appears once the player has found the puzzle it is about and
// disappears when the story state shows it solved. `room` is where it happens,
// so suggestions for the current room are listed first; 0 means anywhere.
// `topic` is the title of the InvisiClues question that answers it, if any.
// A suggestion with no text of its own shows that question's first clue.
// `objective` is the goal it is a step of, and an urgent one is a warning that
// cannot wait, which puts its objective first with a Now tag.
typedef struct { uint8_t room, objective; bool urgent; const char *text, *topic; } NextStep;
typedef struct {
    unsigned room;            // Where the player is.
    const uint8_t *visited;   // The run's visited map.
    NextStep items[NEXT_STEP_CANDIDATES];
    unsigned count;
    unsigned came_from;       // The room this turn started in, while objectives update; 0 otherwise.
    uint8_t objective;        // The objective the next suggestions belong to.
    uint32_t found, done;     // Objectives the story state shows found, and done, now.
} NextStepList;

// Every suggestion that applies now, in story order.
void next_steps_collect(NextStepList *list, unsigned chapter, unsigned room,
                        const uint8_t visited[VISITED_BYTES]);
// Fills steps with up to NEXT_STEP_LIMIT suggestions: warnings first, then
// those for the current room, then the rest in story order.
unsigned next_steps_ranked(unsigned chapter, unsigned room, const uint8_t visited[VISITED_BYTES],
                           NextStep steps[NEXT_STEP_LIMIT]);
// The guide question a suggestion links to, or NULL when it has none.
const HintEntry *next_step_hint(unsigned chapter, const NextStep *step);
// Whether a suggestion for this room links to a guide question.
bool next_steps_nudge(unsigned chapter, unsigned room, const uint8_t visited[VISITED_BYTES]);

// What the Objectives tracker lists: the found objectives, warnings first, then
// those with something to do in this room, then the rest still open in story
// order, then those done. Each carries the suggestion to show for it: a staged
// one that applies now (`live`), or else the objective's own step.
typedef struct {
    uint8_t id;          // index in the story's objectives
    bool done, here, now, live;
    NextStep step;
} TrackedObjective;
typedef struct {
    TrackedObjective items[OBJECTIVE_MAX];
    unsigned count;
} ObjectiveList;

const StoryObjectives *story_objectives(unsigned chapter);
// Brings the saved found and done bits up to date with the story state now: an
// objective stays found, and stays done, once it has been. With list, also
// fills it for the tracker. came_from is the room the turn started in, or 0, so
// a trip no exit makes (such as the Zork I mirrors) can count as done.
void objectives_update(ObjectiveList *list, unsigned chapter, unsigned room, unsigned came_from,
                       const uint8_t visited[VISITED_BYTES], uint32_t *found, uint32_t *done);
// An objective's parts or count, or the chapter goal's for NO_OBJECTIVE. Empty
// when it has neither.
void objective_detail(unsigned chapter, unsigned objective, const uint8_t visited[VISITED_BYTES],
                      ObjectiveDetail *detail);
// Marks in read the notes whose clue this reply shows, and in found the
// objectives those that reveal belong to.
void objective_notes_read(unsigned chapter, const char *response, uint16_t *read, uint32_t *found);
// Marks in trips the logged trip this turn made: from the room the player
// entered `from` by, out of `from` and into `to`.
void trip_log_record(unsigned chapter, unsigned entered_from, unsigned from, unsigned to, uint16_t *trips);
// The objective's notes that have been read, in story order, then its trip log
// when a trip has been made, up to OBJECTIVE_NOTE_MAX of them; returns how many.
unsigned objective_notes(unsigned chapter, unsigned objective, uint16_t read, uint16_t trips,
                         const ObjectiveNote *notes[OBJECTIVE_NOTE_MAX]);

#endif
