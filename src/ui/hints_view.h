#ifndef ZORK_UI_HINTS_VIEW_H
#define ZORK_UI_HINTS_VIEW_H

#include <stdbool.h>
#include <stdint.h>

#include "../hints.h"
#include "ui_state.h"

// The Hints screens opened from the pause menu: the home page, the room's
// hints and the whole guide in the browser, Objectives, and one question's
// hints revealed a step at a time.

// The Hints home rows, and the hint topics shown per page of the browser.
enum { ROOM_HINTS, OBJECTIVE_HINTS, ALL_HINTS, HINT_HOME_COUNT };
enum { HINT_BROWSER_ROWS = 4 };
// Objectives: one line for each objective under the goal band, with an open
// objective's parts indented under it, then a panel with the chosen objective's
// place, hints, count and next step.
enum {
    OBJECTIVE_ROWS = 6, OBJECTIVE_ROW_Y = 40, OBJECTIVE_ROW_H = 11, OBJECTIVE_TITLE_X = 24,
    OBJECTIVE_PART_X = 31, OBJECTIVE_RIGHT = 231, OBJECTIVE_PANEL_Y = 110, OBJECTIVE_TEXT_W = 212
};

// The open question: its guide topic (NULL for the room's own hints), the
// label of a room hint that leads to a guide topic, how many hints are
// revealed, and how far into the current one the page has scrolled.
extern unsigned hint_step, hint_offset;
extern const HintEntry *hint_topic;
extern const char *hint_context_label;

void open_hints(void);
void draw_hint_home(void);
void draw_hint_browser(void);
void draw_objectives(void);
// The chosen objective's notes: each clue the story showed, in its own words.
void draw_objective_notes(void);
void draw_hints(void);
// Buttons other than B on each screen, and B on any of them.
void hint_home_press(uint16_t pressed);
void hint_browser_press(uint16_t pressed);
void objectives_press(uint16_t pressed);
void objective_notes_press(uint16_t pressed);
void hints_press(uint16_t pressed);
void hints_back(void);

// What the screens list, for the screens and the tests.
const RoomHint *current_room_hint(void);
unsigned room_hint_rows(void);
const ContextHint *context_hint_at(unsigned row);
unsigned local_hint_rows(void);
unsigned hint_browser_count(void);
const HintEntry *hint_browser_entry(unsigned row);
const ContextHint *hint_browser_context(unsigned row);
bool hint_home_enabled(unsigned row);
const char *hint_text(void);
// Where the hint's next page of text starts (offset when it fits).
unsigned next_hint_page(const char *text, unsigned offset);
unsigned story_next_steps(NextStep steps[NEXT_STEP_LIMIT]);
// The guide question a suggestion links to, or NULL when it has none.
const HintEntry *next_step_topic(const NextStep *step);
void next_step_amount(const NextStep *step, char amount[16]);
// The objectives found so far, in the order the screen lists them.
const ObjectiveList *story_objectives_list(void);
bool objective_can_mark(const TrackedObjective *row);
// The objective's notes read so far; returns how many.
unsigned objective_notes_read_for(const TrackedObjective *row, const ObjectiveNote *notes[OBJECTIVE_NOTE_MAX]);
// Whether the Notes page can scroll further down from where it is.
bool objective_notes_scroll_down(void);

#endif
