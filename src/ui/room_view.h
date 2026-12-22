#ifndef ZORK_UI_ROOM_VIEW_H
#define ZORK_UI_ROOM_VIEW_H

#include <stdbool.h>
#include <stdint.h>

#include "../chapter.h"
#include "../video.h"

// The room view: the room's scene with its exits, score and moves above it,
// the target in focus, and the story's text below. Also the screen shown when
// a chapter ends.

// The target in focus, as an index into nearby. nearby.count means Room
// actions has the focus.
extern unsigned focus;
// The room's own text, shown after B, and the page of it showing.
extern bool show_room_text;
extern unsigned room_text_page, room_text_pages;
// How many pages the text on the room screen has: the room's or the reply's.
unsigned shown_story_pages(void);

// The choices offered when a chapter ends, in the dead end's order: Restore
// first, dimmed and skipped when there is no save.
enum { FINISHED_RESTORE, FINISHED_RESTART, FINISHED_RETURN, FINISHED_OPTION_COUNT };
// The choices offered when a command leaves the chapter unwinnable.
enum { DEAD_END_RESTORE, DEAD_END_RESTART, DEAD_END_CONTINUE, DEAD_END_OPTION_COUNT };

// The text the story gave when the player entered this room.
const char *room_entry_text(void);
// Which frame of an ending's animation the page showing has reached.
unsigned scene_animation_stage(void);

// Moves the focus to the next target to the right (or left), then Room actions.
void cycle_room_focus(bool forward);
// The order targets take changes when the room or what is in it changes.
void forget_focus_order(void);
// Focus one newly visible object or group several for shoulder-button browsing.
bool focus_revealed_objects(const Targets *previous);
// Resume the pinned room description at its last page read.
void open_room_entry_text(void);

// Shared by gameplay and Pause so the crop and room details stay aligned.
// Pass zero to draw without an object highlight.
void draw_room_scene(unsigned focused);

// reviewing shows the last response in place of the room text.
void draw_explore(bool reviewing);
void draw_finished_menu(bool can_restore);
// The title of a chapter that is over, won or lost.
const char *finished_title(void);
// The room with why the chapter can no longer be won where an achievement
// notice shows, and the choices below. save describes the save to restore,
// or is NULL when there is none.
void draw_dead_end(const char *reason, const char *save, unsigned selected);

// Draws one exit's letters in the header; diagonals are a small corner mark.
// Exposed for the button replay test.
void draw_direction_label(int x, int y, unsigned direction, const char *const directions[12], Color color);

#endif
