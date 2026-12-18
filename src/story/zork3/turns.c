#include "rules.h"
#include "ids.h"
#include "../../zmachine.h"
#include "../turn_events.h"
#include "../../chapter.h"

unsigned zork3_turn_events(unsigned before, unsigned after, const char *response) {
    unsigned events = 0;
    if (after == ZORK3_TREASURY && text_has(response, "Your potential is")) events |= TURN_VICTORY;
    if (after == ZORK3_ENDLESS_STAIR && text_has(response, "You have died") && text_has(response, "awakening"))
        events |= TURN_REVIVAL;
    if (dungeon_admission(2, before, after) &&
        text_has(response, "The knock reverberates along the hall") &&
        text_has(response, "I am the Master of the Dungeon")) events |= TURN_DUNGEON_ADMISSION;
    return events;
}

// The bronze door needs the strange key from the Key Room, south of the lake.
// Lights can't cross the lake, so the dark beyond it needs the grue repellent,
// whose one spray lasts only a few turns; the way on is the aqueduct below the
// Key Room's manhole. Once the earthquake breaks the aqueduct, a key still in
// the Key Room, the dark between it and the lake, or the aqueduct short of the
// break can't be brought out.
const char *zork3_dead_end(uint32_t *seen, uint32_t alerted, uint32_t *kind) {
    (void)seen;
    if ((alerted & 1) || !z_global(ZORK3_EARTHQUAKE_DONE) || !z_global(ZORK3_REPELLENT_USED) ||
        zork3_repellent_working())
        return NULL;
    // Rooms hang from one object at the top of the tree; climb to the room.
    unsigned place = z_parent(ZORK3_STRANGE_KEY);
    for (unsigned depth = 0; place && z_parent(z_parent(place)) && depth < 8; depth++) {
        if (place == ZORK3_PLAYER) {
            place = z_global(Z_GLOBAL_LOCATION);
            break;
        }
        place = z_parent(place);
    }
    if (place != ZORK3_KEY_ROOM && place != ZORK3_DARK_PLACE_155 && place != ZORK3_DARK_PLACE_177 &&
        place != ZORK3_AQUEDUCT && place != ZORK3_HIGH_ARCH)
        return NULL;
    *kind = 1;
    return "The strange key is out of reach";
}
