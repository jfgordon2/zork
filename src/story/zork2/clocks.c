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

// The Small Room's clocks: the curtain door closing behind the player, the gnome
// of Zurich arriving, and his leaving. Each entry moves as the story adds clocks,
// so they are found by routine.
enum { CURTAIN_CLOSES = 0x641a, GNOME_ARRIVES = 0x6445, GNOME_LEAVES = 0x65ee };

unsigned zork2_curtain_turns_remaining(void) {
    return zork2_loaded() ? z_clock_turns_for(CURTAIN_CLOSES) : 0;
}

bool zork2_gnome_coming(void) {
    return zork2_loaded() && z_clock_turns_for(GNOME_ARRIVES);
}

unsigned zork2_gnome_turns_remaining(void) {
    return zork2_loaded() ? z_clock_turns_for(GNOME_LEAVES) : 0;
}
