#include "rules.h"
#include "ids.h"
#include "../sights.h"
#include "../../text.h"

// What Zork I's text shows: the troll's body vanishing, and the altar's
// commandment, which reveals the cyclops's name.

static bool troll_disappeared, cyclops_clue_read;

// Illustrate the one response in which the bird arrives, sings and flies away.
// The bauble itself remains a normal story object after that response.
static bool songbird_visible;

bool zork1_songbird_visible(void) { return songbird_visible; }

void zork1_show_songbird(bool visible) { songbird_visible = visible; }

static void zork1_reset(void) {
    songbird_visible = false;
    troll_disappeared = false;
    cyclops_clue_read = false;
}

static bool zork1_watches(unsigned room) { return room == ZORK1_TROLL_ROOM; }

static const SightPhrase phrases[] = {SIGHT_PHRASE("carcass has disappeared.")};

static void zork1_observe(unsigned room, const char *line) {
    (void)room;
    if (text_has(line, phrases[0].text)) troll_disappeared = true;
}

enum { TROLL_GONE = 1, CLUE_READ = 2 };

static uint32_t zork1_save(void) {
    return (troll_disappeared ? TROLL_GONE : 0) | (cyclops_clue_read ? CLUE_READ : 0);
}

static void zork1_restore(uint32_t bits) {
    troll_disappeared = (bits & TROLL_GONE) != 0;
    cyclops_clue_read = (bits & CLUE_READ) != 0;
}

const StorySights zork1_sights = {
    .phrases = phrases, .phrase_count = sizeof(phrases) / sizeof(*phrases),
    .reset = zork1_reset, .watches = zork1_watches, .observe = zork1_observe,
    .save = zork1_save, .restore = zork1_restore,
};

bool zork1_troll_disappeared(void) { return troll_disappeared; }
bool zork1_cyclops_clue_read(void) { return cyclops_clue_read; }
void zork1_mark_cyclops_clue_read(void) { cyclops_clue_read = true; }
