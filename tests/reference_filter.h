#ifndef ZORK_REFERENCE_FILTER_H
#define ZORK_REFERENCE_FILTER_H

// The menu filter as the tests see it. The game filters a primary menu a few
// probes per frame (src/menu_filter.c); these run every probe at once, using the
// same probe helpers, so the tests have a reference to compare the game against.

#include "interaction.h"

unsigned story_filter_defaults(unsigned chapter, unsigned id, Action list[MAX_ACTIONS], unsigned count);
// Unknown state keys fall back to the broader object mask, or all candidate verbs.
unsigned story_filter_defaults_masked(unsigned chapter, unsigned id, bool carried,
                                     Action list[MAX_ACTIONS], unsigned count);

#endif
