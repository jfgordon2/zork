#ifndef ZORK_QA_HOOKS_H
#define ZORK_QA_HOOKS_H

// The hooks VISUAL_QA host builds use to watch and drive the game. The replay
// tests define the first group for the game to call; the game defines the
// second for the tests. Normal and PROFILE builds use none of them.

#include <stdbool.h>
#include <stdint.h>
#include "video.h"

// Defined by the replay tests. The drawing reports are no-ops in other
// builds, so the code that calls them needs no #ifdef.
void visual_qa_abort(void) __attribute__((noreturn));
#ifdef VISUAL_QA
void visual_qa_marker(int x, int y, int width, int height);
void visual_qa_focused_box(unsigned object, int x, int y, int width, int height);
void visual_qa_focused_visual(unsigned object, int kind, int x, int y, int width, int height);
#else
static inline void visual_qa_marker(int x, int y, int width, int height) {
    (void)x; (void)y; (void)width; (void)height;
}
static inline void visual_qa_focused_box(unsigned object, int x, int y, int width, int height) {
    (void)object; (void)x; (void)y; (void)width; (void)height;
}
static inline void visual_qa_focused_visual(unsigned object, int kind, int x, int y, int width, int height) {
    (void)object; (void)kind; (void)x; (void)y; (void)width; (void)height;
}
#endif

// Defined by the game.
Color visual_qa_pixel(int x, int y);
void visual_qa_menu_timer_set_ticks_per_poll(uint16_t ticks);
bool visual_qa_render_focus_frame(unsigned chapter_id, unsigned room, unsigned object);
unsigned visual_qa_vertical_routes(unsigned chapter, unsigned id, unsigned count);
void visual_qa_draw_contents_at(int x, int y);
void visual_qa_draw_boat_at(int x, int y);

#endif
