#ifndef ZORK_UI_SETTINGS_H
#define ZORK_UI_SETTINGS_H

#include <stdbool.h>
#include <stdint.h>

// The settings screens opened from the pause menu: description length,
// difficulty, audio levels and the controls reference.

// Description length: the story's own BRIEF, VERBOSE and SUPERBRIEF commands.
typedef struct { const char *name, *summary, *command; } DescriptionMode;
enum { DESCRIPTION_COUNT = 3 };
extern const DescriptionMode description_modes[DESCRIPTION_COUNT];
unsigned current_description_mode(void);
void draw_description_settings(void);

// Difficulty: each row toggles one of the difficulty options. chapters has a
// bit for each chapter (1 << 0 for Zork I) the option changes; in any other
// chapter its row is dimmed and the cursor steps over it.
typedef struct { const char *name, *summary; unsigned option; uint8_t chapters; } DifficultyChoice;
enum { DIFFICULTY_COUNT = 9, DIFFICULTY_ALL_CHAPTERS = 7 };
extern const DifficultyChoice difficulty_choices[DIFFICULTY_COUNT];
bool difficulty_row_applies(unsigned row);
void draw_difficulty_settings(void);

// Audio: music and sound effect levels.
void draw_audio_settings(void);
void audio_settings_press(uint16_t pressed, volatile uint8_t *sram);

// Controls: a reference page for each of three tabs.
extern unsigned controls_tab;
void draw_controls(void);
void controls_press(uint16_t pressed);

#endif
