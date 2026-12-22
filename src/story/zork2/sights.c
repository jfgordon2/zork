#include "rules.h"
#include "ids.h"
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

// The quarters' phrases come last, in the order they are tried.
enum { MIST_DARK_PHRASE, MIST_SIGN_PHRASE, QUARTERS_PHRASES };
static const SightPhrase phrases[] = {
    [MIST_DARK_PHRASE] = SIGHT_PHRASE("You see only darkness."),
    [MIST_SIGN_PHRASE] = SIGHT_PHRASE("You see a small room with a sign"),
    [QUARTERS_PHRASES] = SIGHT_PHRASE("furs and old bones"),
    SIGHT_PHRASE("Louis XIV"),
    SIGHT_PHRASE("bunk beds"),
    SIGHT_PHRASE("hammock"),
    SIGHT_PHRASE("monkish"),
    SIGHT_PHRASE("seraglio"),
    SIGHT_PHRASE("control deck of a spaceship"),
    SIGHT_PHRASE("delicate and wispy cloud-stuffs"),
    SIGHT_PHRASE("The room is "),
};
// The look each of those phrases names.
static const uint8_t looks[] = {
    QUARTERS_CAVE, QUARTERS_LOUIS, QUARTERS_BUNKS, QUARTERS_HAMMOCK, QUARTERS_AUSTERE,
    QUARTERS_ARABIAN, QUARTERS_SPACESHIP, QUARTERS_CLOUDS, QUARTERS_CAVE,
};
_Static_assert(sizeof(phrases) / sizeof(*phrases) == QUARTERS_PHRASES + sizeof(looks), "a phrase has no look");

static void zork2_observe(unsigned room, const char *line) {
    if (room == ZORK2_ROOM_OF_RED_MIST) {
        if (text_has(line, phrases[MIST_DARK_PHRASE].text)) mist_view_dark = true;
        else if (text_has(line, phrases[MIST_SIGN_PHRASE].text)) mist_view_dark = false;
        return;
    }
    for (unsigned i = 0; i < sizeof(looks); i++) {
        if (!text_has(line, phrases[QUARTERS_PHRASES + i].text)) continue;
        quarters = looks[i];
        return;
    }
}

// The look takes bits 0-3, the mist bit 4 and the spells bits 8-23.
enum { LOOK_MASK = 0x0f, MIST_DARK = 0x10, SPELLS_SHIFT = 8 };

static uint32_t zork2_save(void) {
    return (quarters & LOOK_MASK) | (mist_view_dark ? MIST_DARK : 0) | ((uint32_t)wizard_spells << SPELLS_SHIFT);
}

static void zork2_restore(uint32_t bits) {
    unsigned look = bits & LOOK_MASK;
    quarters = look <= QUARTERS_CLOUDS ? look : QUARTERS_UNKNOWN;
    mist_view_dark = (bits & MIST_DARK) != 0;
    wizard_spells = (uint16_t)(bits >> SPELLS_SHIFT);
}

const StorySights zork2_sights = {
    .phrases = phrases, .phrase_count = sizeof(phrases) / sizeof(*phrases),
    .reset = zork2_reset, .watches = zork2_watches, .observe = zork2_observe,
    .save = zork2_save, .restore = zork2_restore,
};

uint8_t zork2_quarters(void) { return quarters; }
bool zork2_mist_view_dark(void) { return mist_view_dark; }
uint16_t zork2_wizard_spells(void) { return wizard_spells; }
void zork2_set_wizard_spells(uint16_t spells) { wizard_spells = spells; }
