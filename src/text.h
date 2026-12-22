#ifndef ZORK_TEXT_H
#define ZORK_TEXT_H

#include <stdbool.h>

// Small string helpers for story replies and names. The game avoids the C
// library's string functions, so these are the one shared copy.

// ASCII lower case, leaving other characters alone.
static inline char text_lower(char ch) { return ch >= 'A' && ch <= 'Z' ? ch + ('a' - 'A') : ch; }

// Where part first appears in text, matching case exactly, or NULL.
// An empty part is found at the start of text.
const char *text_find(const char *text, const char *part);
// True when part appears anywhere in text, ignoring ASCII case.
bool text_has(const char *text, const char *part);
// True when text holds one of the space-separated lower-case words whole.
bool text_has_word(const char *text, const char *words);
// True when the two texts match, ignoring ASCII case.
bool text_equal(const char *a, const char *b);
// True for a command that reads something ("read black book"), whose reply may
// be set out in lines like a poem.
bool command_reads(const char *command);
// Appends text to the string in out, cut to fit capacity; false if it was cut.
bool append_text(char *out, unsigned capacity, const char *text);

#endif
