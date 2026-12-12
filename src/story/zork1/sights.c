#include "rules.h"
#include "../sights.h"
#include "../../text.h"

// What Zork I's text shows: the troll's body vanishing, and the altar's
// commandment, which reveals the cyclops's name.

static bool troll_disappeared, cyclops_clue_read;

static void zork1_reset(void) {
    troll_disappeared = false;
    cyclops_clue_read = false;
}

static bool zork1_watches(unsigned room) { return room == ZORK1_TROLL_ROOM; }

static void zork1_observe(unsigned room, const char *line) {
    (void)room;
    if (text_has(line, "carcass has disappeared.")) troll_disappeared = true;
}

static uint8_t zork1_save(void) {
    return (troll_disappeared ? 0x80 : 0) | (cyclops_clue_read ? 0x40 : 0);
}

static void zork1_restore(uint8_t bits) {
    troll_disappeared = (bits & 0x80) != 0;
    cyclops_clue_read = (bits & 0x40) != 0;
}

const StorySights zork1_sights = {
    .reset = zork1_reset, .watches = zork1_watches, .observe = zork1_observe,
    .save = zork1_save, .restore = zork1_restore,
};

bool zork1_troll_disappeared(void) { return troll_disappeared; }
bool zork1_cyclops_clue_read(void) { return cyclops_clue_read; }
void zork1_mark_cyclops_clue_read(void) { cyclops_clue_read = true; }
