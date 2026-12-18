#include "rules.h"
#include "../../zmachine.h"

// Zork III's clocks and flags in release 25. Each reads 0 or false while
// another story is loaded.

static bool zork3_loaded(void) { return z_bundled_story() == 2; }

static unsigned zork3_clock(unsigned entry, unsigned routine) {
    return zork3_loaded() ? z_clock_turns_remaining(entry, routine, true) : 0;
}

unsigned zork3_lake_air_turns_remaining(void) {
    enum { AIR_CLOCK = 0x2208, AIR_TIMER = 0x8a11 };
    return zork3_clock(AIR_CLOCK, AIR_TIMER);
}

unsigned zork3_guardian_protection_turns_remaining(void) {
    // The story checks invisibility before ticking the potion clock.
    enum { INVISIBLE = 20, POTION_CLOCK = 0x219c, POTION_TIMER = 0x91d5 };
    return zork3_loaded() && z_global(INVISIBLE) ? zork3_clock(POTION_CLOCK, POTION_TIMER) : 0;
}

bool zork3_lake_roc_pending(void) {
    // The attack clock also expires while the player is underwater.
    enum { ROC_CLOCK = 0x21fc, ROC_TIMER = 0x8b26 };
    return zork3_clock(ROC_CLOCK, ROC_TIMER) != 0;
}

unsigned zork3_vista_return_turns_remaining(void) {
    enum { VISTA_RETURN_CLOCK = 0x21f6, VISTA_RETURN_TIMER = 0x8bbe };
    return zork3_clock(VISTA_RETURN_CLOCK, VISTA_RETURN_TIMER);
}

bool zork3_repellent_working(void) {
    enum { REPELLENT_WEARS_OFF = 0x8e36 };
    return zork3_loaded() && z_clock_turns_for(REPELLENT_WEARS_OFF);
}
