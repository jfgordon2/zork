#include "rules.h"
#include "ids.h"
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
