#ifndef ZORK_UI_PICKERS_H
#define ZORK_UI_PICKERS_H

#include <stdbool.h>
#include <stdint.h>

#include "../interaction.h"

// The three text-entry screens: the on-screen keyboard, the word picker used
// for speech, and the number dial. Each keeps its own state and reports what
// a button press means; the app decides where that leads.

// Keyboard: letters, digits and punctuation in rows of ten, then Space and Delete.
// 44 character keys in rows of ten, then a wide Space key under columns 4-7
// and Delete under columns 8-9 on the bottom row.
enum { KEYBOARD_KEY_COUNT = 46, KEYBOARD_SPACE = 44, KEYBOARD_DELETE = 45 };
typedef struct {
    char text[COMMAND_SIZE];
    unsigned cursor;
} Keyboard;
typedef enum { KEYBOARD_STAY, KEYBOARD_BACK, KEYBOARD_SEND } KeyboardResult;

void keyboard_open(Keyboard *keyboard);
KeyboardResult keyboard_press(Keyboard *keyboard, uint16_t pressed);
void keyboard_draw(const Keyboard *keyboard);

// Word picker: choose a first letter, then a dictionary word under it, until
// the phrase is full. The letters and the words are two screens.
enum { LETTER_COLUMNS = 9, WORD_ROWS = 6, WORD_PAGE = WORD_ROWS * 2, SPEECH_WORDS_MAX = 1024 };
typedef struct {
    WordMode mode;
    unsigned letter, word, word_count, spoken_count;
    bool delete_focused;
    uint16_t words[SPEECH_WORDS_MAX], spoken[WORDS_PER_COMMAND];
} SpeechPicker;
typedef enum {
    SPEECH_STAY, SPEECH_SHOW_LETTERS, SPEECH_SHOW_WORDS, SPEECH_BACK, SPEECH_SEND
} SpeechResult;

void speech_open(SpeechPicker *speech, WordMode mode);
void speech_phrase(const SpeechPicker *speech, char phrase[WORDS_PER_COMMAND * Z_WORD_MAX]);
// word_allowed may hide words the player should not see yet; NULL allows all.
SpeechResult speech_press(SpeechPicker *speech, uint16_t pressed, bool showing_words,
                          bool (*word_allowed)(const char *word));
void speech_draw(const SpeechPicker *speech, bool showing_words);

// Dial: one position from 1 to 8, or a three-digit year.
typedef struct {
    uint8_t digits[3];
    unsigned count, cursor;
} Dial;
typedef enum { DIAL_STAY, DIAL_BACK, DIAL_CONFIRM } DialResult;

void dial_open(Dial *dial, bool year);
DialResult dial_press(Dial *dial, uint16_t pressed);
unsigned dial_value(const Dial *dial);
void dial_draw(const Dial *dial, const char *name);

#endif
