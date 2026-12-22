#ifndef ZORK_ROUTE_TEXT_H
#define ZORK_ROUTE_TEXT_H

// Plays the recorded routes in tests/fixtures through the interpreter alone, for
// tests that need the text the stories print along them.

#include <stddef.h>

enum { ROUTE_KINDS = 4 };
extern const char *const route_kinds[ROUTE_KINDS];

// Plays chapter's (0 to 2) route of that kind and checks that it wins. text gets each piece
// of output with the room it was printed in. turn, unless NULL, is called with
// each command once its reply is complete, and with "" after the opening.
void route_text_play(unsigned chapter, const char *kind,
                     void (*text)(unsigned room, const char *s, size_t size), void (*turn)(const char *command));

#endif
