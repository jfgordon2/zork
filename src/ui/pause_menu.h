#ifndef ZORK_UI_PAUSE_MENU_H
#define ZORK_UI_PAUSE_MENU_H

#include <stdbool.h>
#include <stdint.h>

#include "ui_state.h"

// The pause menu: options on three tabs (Game, Story and Tools), shown
// over the current room's art. trilogy.c carries out the chosen option.

enum { PAUSE_OPTION_COUNT = 16 };
// Options are numbered in the order of the menu's labels; these are the ones
// other screens return to by number.
enum { PAUSE_HINTS_ROW = 9, PAUSE_AUDIO_ROW = 10, PAUSE_AWARDS_ROW = 11,
       PAUSE_DESCRIPTION_ROW = 12, PAUSE_DIFFICULTY_ROW = 13, PAUSE_OBJECTIVES_ROW = 14, PAUSE_TIPS_ROW = 15 };
enum { GAME_TAB, STORY_TAB, TOOLS_TAB, PAUSE_TAB_COUNT };
// Each tab's options in screen order, two to a row.
extern const unsigned pause_rows[PAUSE_TAB_COUNT][6];
extern const unsigned pause_counts[PAUSE_TAB_COUNT];

// Whether this story has a save to restore, checked when the menu opens.
extern bool pause_has_save;

bool pause_option_enabled(unsigned option);
unsigned pause_tab_for(unsigned option);
void draw_pause(void);

typedef enum { PAUSE_STAY, PAUSE_RESUME, PAUSE_CHOOSE } PausePress;
PausePress pause_press(uint16_t pressed);

// Screens opened from the pause menu, where Start resumes the game.
bool pause_subscreen(Screen s);
// Screens of the room view, where Start opens the pause menu.
bool can_pause_from_room(Screen s);

#endif
