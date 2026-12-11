#include "rules.h"
#include "../sights.h"
#include "../../text.h"

// What Zork II's text shows: the look the Wizard's quarters take this time,
// whether the Room of Red Mist's view is dark, and the spells the player
// overheard (learn_spells in turns.c records those).

static uint8_t quarters;
static bool mist_view_dark;
static uint16_t wizard_spells;

static void zork2_reset(void) {
    quarters = QUARTERS_UNKNOWN;
    mist_view_dark = false;
    wizard_spells = 0;
}

static bool zork2_watches(unsigned room) {
    return room == ZORK2_WIZARDS_QUARTERS || room == ZORK2_ROOM_OF_RED_MIST;
}

static void zork2_observe(unsigned room, const char *line) {
    if (room == ZORK2_ROOM_OF_RED_MIST) {
        if (text_has(line, "You see only darkness.")) mist_view_dark = true;
        else if (text_has(line, "You see a small room with a sign")) mist_view_dark = false;
        return;
    }
    if (text_has(line, "furs and old bones")) quarters = QUARTERS_CAVE;
    else if (text_has(line, "Louis XIV")) quarters = QUARTERS_LOUIS;
    else if (text_has(line, "bunk beds")) quarters = QUARTERS_BUNKS;
    else if (text_has(line, "hammock")) quarters = QUARTERS_HAMMOCK;
    else if (text_has(line, "monkish")) quarters = QUARTERS_AUSTERE;
    else if (text_has(line, "seraglio")) quarters = QUARTERS_ARABIAN;
    else if (text_has(line, "control deck of a spaceship")) quarters = QUARTERS_SPACESHIP;
    else if (text_has(line, "delicate and wispy cloud-stuffs")) quarters = QUARTERS_CLOUDS;
    else if (text_has(line, "The room is ")) quarters = QUARTERS_CAVE;
}

// The look takes three bits. Clouds came later, so they are the spaceship
// code with bit 3 set, which older saves never have.
enum { CLOUDS_MARK = 0x08 };

static uint8_t zork2_save(void) {
    uint8_t look = quarters == QUARTERS_CLOUDS ? QUARTERS_SPACESHIP | CLOUDS_MARK : quarters & 7;
    return look | (mist_view_dark ? 0x40 : 0);
}

static void zork2_restore(uint8_t bits) {
    quarters = bits & 7;
    if (quarters == QUARTERS_SPACESHIP && (bits & 0x38) == CLOUDS_MARK) quarters = QUARTERS_CLOUDS;
    mist_view_dark = (bits & 0x40) != 0;
}

static uint32_t zork2_save_tail(void) { return wizard_spells; }
static void zork2_restore_tail(uint32_t tail) { wizard_spells = (uint16_t)tail; }

const StorySights zork2_sights = {
    .reset = zork2_reset, .watches = zork2_watches, .observe = zork2_observe,
    .save = zork2_save, .restore = zork2_restore,
    .save_tail = zork2_save_tail, .restore_tail = zork2_restore_tail,
};

uint8_t zork2_quarters(void) { return quarters; }
bool zork2_mist_view_dark(void) { return mist_view_dark; }
uint16_t zork2_wizard_spells(void) { return wizard_spells; }
void zork2_set_wizard_spells(uint16_t spells) { wizard_spells = spells; }
