#ifndef ZORK_UI_ACHIEVEMENTS_VIEW_H
#define ZORK_UI_ACHIEVEMENTS_VIEW_H

#include <stdbool.h>
#include <stdint.h>

#include "ui_state.h"

// The achievements screens: one story's list and an award's card, opened from
// the pause menu or the title, and the title's trilogy summary with its reset.

// The story whose list shows, whether the title opened it, and how the last
// reset went.
typedef enum { AWARD_RESET_NONE, AWARD_RESET_DONE, AWARD_RESET_FAILED } AwardResetStatus;
extern unsigned award_chapter;
extern bool award_from_launcher;
extern AwardResetStatus award_reset_status;

void open_achievements(unsigned chapter, bool from_launcher);
// The title's achievements screens, which play the title music and ignore Start.
bool title_achievement_screen(Screen s);
// An award the list names: earned, always shown, or hinted at where the player is.
bool award_revealed(unsigned id);
// Clear the story's New marks once its list has been seen.
void award_mark_read(volatile uint8_t *sram);

void draw_achievements(void);
void draw_trilogy_achievements(void);
// Buttons other than B on a story's list, and B on either of its screens.
void achievements_press(uint16_t pressed, volatile uint8_t *sram);
void achievements_back(volatile uint8_t *sram);
void trilogy_achievements_press(uint16_t pressed);
void achievement_reset_press(uint16_t pressed, volatile uint8_t *sram);

#endif
