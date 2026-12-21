#ifndef ZORK_UI_PICKERS_H
#define ZORK_UI_PICKERS_H

#include <stdbool.h>
#include <stdint.h>

#include "../interaction.h"
#include "widgets.h"

// The two text-entry screens: the on-screen keyboard, used both for Enter
// command and for Say, Answer and Greet, and the number dial. Each keeps its
// own state and reports what a button press means; the app decides where that
// leads.

// The right column follows the typed prefix, or the highlighted letter between words. Navigation into it keeps
// the return key, including Space, Symbols or Delete, independent of the list.
enum { KEYBOARD_SPACE = 26, KEYBOARD_SYMBOLS, KEYBOARD_DELETE, KEYBOARD_ROWS = 7,
       SPEECH_WORDS_MAX = 1024 };
typedef struct {
    char text[COMMAND_SIZE];
    unsigned length, cursor, symbol, letter, word, word_count;
    unsigned prefix_length, first_match;
    bool browsing, symbols, after_word, speaking;
    WordMode mode;
    const uint16_t *indices;
    uint16_t first[27];
} Keyboard;
typedef enum {
    KEYBOARD_STAY, KEYBOARD_BACK, KEYBOARD_SEND, KEYBOARD_ACCEPT, KEYBOARD_MOVE, KEYBOARD_PAGE, KEYBOARD_FULL
} KeyboardResult;

void keyboard_open(Keyboard *kb, uint16_t indices[SPEECH_WORDS_MAX], bool (*allowed)(const char *));
// The same keyboard for a spoken line: fewer words, and a title naming how it is spoken.
void keyboard_open_speech(Keyboard *kb, uint16_t indices[SPEECH_WORDS_MAX], bool (*allowed)(const char *),
                          WordMode mode);
// The spoken words with any trailing space removed.
void keyboard_phrase(const Keyboard *kb, char phrase[COMMAND_SIZE]);
void keyboard_word(const Keyboard *kb, unsigned row, char word[Z_WORD_MAX]);
KeyboardResult keyboard_press(Keyboard *keyboard, uint16_t pressed);
void keyboard_draw(const Keyboard *keyboard);

// Dial: one position from 1 to 8, or a three-digit year.
typedef struct {
    uint8_t digits[3];
    unsigned count, cursor;
} Dial;
typedef enum { DIAL_STAY, DIAL_BACK, DIAL_CONFIRM } DialResult;

void dial_open(Dial *dial, bool year);
DialResult dial_press(Dial *dial, uint16_t pressed);
unsigned dial_value(const Dial *dial);
// sentence, when given, replaces the prompt with the command being built.
void dial_draw(const Dial *dial, const char *name, const MenuSentence *sentence);

#endif
