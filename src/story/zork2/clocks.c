#include "rules.h"
#include "../../zmachine.h"

// Zork II's clocks and flags in release 63. Each reads 0 or false while
// another story is loaded.

static bool zork2_loaded(void) { return z_bundled_story() == 1; }

bool zork2_player_always_lit(void) {
    // The Fluoresce spell sets ALWAYS-LIT for the rest of the game.
    enum { ALWAYS_LIT = 26 };
    return zork2_loaded() && z_global(ALWAYS_LIT);
}

unsigned zork2_dusty_room_collapse_turns_remaining(void) {
    enum { BLAST_ROOM = 50, DUSTY_ROOM = 182, COLLAPSE_CLOCK = 0x24c7, COLLAPSE_TIMER = 0x55c8 };
    return zork2_loaded() && z_global(BLAST_ROOM) == DUSTY_ROOM
        ? z_clock_turns_remaining(COLLAPSE_CLOCK, COLLAPSE_TIMER, true) : 0;
}

bool zork2_wide_ledge_collapse_pending(void) {
    // The Dusty Room collapse starts the ledge's second clock.
    enum { LEDGE_CLOCK = 0x24c1, LEDGE_TIMER = 0x5608 };
    return zork2_loaded() &&
           (zork2_dusty_room_collapse_turns_remaining() ||
            z_clock_turns_remaining(LEDGE_CLOCK, LEDGE_TIMER, true));
}
