#ifndef ZORK_UI_WIDGETS_H
#define ZORK_UI_WIDGETS_H

#include <stdbool.h>
#include <stdint.h>

#include "../video.h"

// Drawing pieces every screen shares: the header bar, the footer and its
// button hints, list cursors and counters. None of them reads game state.

// Screen bands: the header above ART_Y, the art or menu area, the story text,
// and the footer from FOOT_Y down.
enum { ART_Y = 15, ART_HEIGHT = 76, TEXT_Y = 91, FOOT_Y = 145 };
// The height of one row in the pause menu and the room drawer.
enum { DRAWER_ROW_HEIGHT = 10 };

void number(char *out, int value);
// Every page or position counter reads "n/total".
void counter_text(char out[16], unsigned position, unsigned total);
// "1 hint", "3 hints", "16 topics".
void quantity_text(char out[16], unsigned count, const char *noun);

// Steps a cursor through count rows, wrapping at either end.
void rotate(unsigned *index, unsigned count, bool forward);
// Like rotate, but steps over rows that are shown dimmed and cannot be chosen.
void rotate_enabled(unsigned *index, unsigned count, bool forward, bool (*enabled)(unsigned));
// The first row that enabled accepts (0 when none does).
unsigned first_enabled(unsigned count, bool (*enabled)(unsigned));
// L/R move a long list's selection by one page, stopping at either end.
void page_selection(unsigned *selected, unsigned count, unsigned page_rows, bool forward);

// The header's background, rule and gold tick, without any text.
void header_bar(void);
// A menu header: the title in cream and, when it fits, short context on the right.
void header(const char *name, const char *right);

// Button hints in footers and the Controls reference share one renderer, so
// every screen formats, orders, and spaces them the same way.
#define DPAD_KEYS (KEY_UP | KEY_DOWN | KEY_LEFT | KEY_RIGHT)
#define ARROW_KEYS(keys) ((keys) & DPAD_KEYS)
typedef struct {
    uint16_t keys;      // Buttons the hint describes.
    const char *action;
    uint16_t dim;       // Buttons that do nothing right now; the action dims when all do.
} FootHint;
enum { FOOT_HINTS_MAX = 6, FOOT_LEFT = 4, FOOT_RIGHT = 236, FOOT_GAP_MAX = 16, BADGE_SIZE = 11 };
typedef struct { uint16_t keys; int x; } FooterSlot;
extern bool footer_overflowed; // Set if a footer ever needed more than the screen width; tests check it.
// Where the last footer drew each hint, so tests can find a button's badge.
extern FooterSlot footer_drawn[FOOT_HINTS_MAX];
extern unsigned footer_drawn_count;

void footer(void);
// The label on a non-D-pad button badge: "A", "L/R", "START" and so on.
const char *button_text(uint16_t keys);
// Draws (or, when draw is false, only measures) the badges for one hint.
int key_badges(int x, int y, uint16_t keys, uint16_t dim, bool draw);
void footer_hints(const FootHint *hints, unsigned count);

#define FOOTER(...) do { \
    const FootHint footer_list_[] = {__VA_ARGS__}; \
    footer_hints(footer_list_, sizeof footer_list_ / sizeof footer_list_[0]); \
} while (0)
#define DIM_IF(condition, keys) ((condition) ? (uint16_t)(keys) : (uint16_t)0)

// Matching chevrons beside a scrolling list's title: gold where more rows exist.
void scroll_arrows(int x, int y, bool above, bool below);
// The fill and gold edge behind a list's chosen row.
void draw_selected_row(int x, int y, int width, int height);
// The small gold star that marks an achievement.
void draw_award_star(int x, int y);

// A menu screen's frame: the header, then an art band down to art_end (the
// given rows of a scene, or black when art is NULL) closed by a rule.
void menu_banner(const char *name, const char *section, int art_end, const Color *art);
// A settings screen's frame: the header with no art band.
void settings_header(const char *name, const char *section);

// The command a menu is building, shown as its title: the words already chosen
// (gold), the highlighted choice (paper) or "..." where a later menu fills the
// gap (dim), then any words after it.
enum { SENTENCE_PART = 64 };
typedef struct {
    char before[SENTENCE_PART], live[SENTENCE_PART], after[SENTENCE_PART];
    bool open;
} MenuSentence;
int menu_sentence_width(const MenuSentence *sentence);
void draw_menu_sentence(int x, int y, const MenuSentence *sentence);

#endif
