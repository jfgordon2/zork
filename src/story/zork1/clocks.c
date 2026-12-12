#include "rules.h"
#include "../../zmachine.h"

// Zork I's clocks and flags in release 119. Each reads 0 or false while
// another story is loaded.

static bool zork1_loaded(void) { return z_bundled_story() == 0; }

unsigned zork1_candle_turns_remaining(void) {
    // I-CANDLES, and CANDLE-TABLE's stages after it.
    enum { CANDLE_CLOCK = 0x244e, CANDLE_TIMER = 0x732b, CANDLE_TABLE = 106 };
    return zork1_loaded() ? z_staged_light_turns(CANDLE_CLOCK, CANDLE_TIMER, CANDLE_TABLE) : 0;
}

bool zork1_player_is_ghost(void) {
    enum { DEAD = 96 };
    return zork1_loaded() && z_global(DEAD) != 0;
}

bool zork1_treasure_room_thief_attack(void) {
    // The Thief is summoned on entry while I-THIEF is enabled and the player
    // is alive. This clock runs indefinitely.
    enum { THIEF_CLOCK = 0x2454, THIEF_TIMER = 0x8481 };
    return zork1_loaded() && !zork1_player_is_ghost() && z_clock_enabled(THIEF_CLOCK, THIEF_TIMER);
}
