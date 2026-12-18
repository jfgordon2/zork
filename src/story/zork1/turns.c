#include "rules.h"
#include "ids.h"
#include "../../zmachine.h"
#include "../attributes.h"
#include "../turn_events.h"
#include "../../chapter.h"

// What Zork I learns from the player's turns: the cyclops's name, which the
// speech keyboard keeps hidden until the player reads the altar's commandment.

bool zork1_clue_found(const char *response) {
    if (zork1_cyclops_clue_read() || !text_has(response, "Commandment #12592")) return false;
    zork1_mark_cyclops_clue_read();
    return true;
}

bool zork1_word_hidden(const char *word) {
    return !zork1_cyclops_clue_read() && (text_equal(word, "odysseus") || text_equal(word, "ulysses"));
}

unsigned zork1_turn_events(unsigned before, unsigned after, const char *response) {
    unsigned events = 0;
    if (zork1_barrow_finished() && text_has(response, "mastered the first part")) events |= TURN_VICTORY;
    if (before != after && text_has(response, "bat grabs you by the scruff")) events |= TURN_BAT_CARRY;
    return events;
}

// A run can't be won once the score can't reach 350: a death's 10-point
// penalty, or a treasure gone from play (the egg and canary broken, the
// painting burned, a treasure lost in the river). seen holds a bit for each
// treasure found in play since the game started or was restored.
const char *zork1_dead_end(uint32_t *seen, uint32_t alerted, uint32_t *kind) {
    static uint8_t treasures[ZORK1_TREASURE_COUNT];
    static unsigned treasure_count;
    if (!treasure_count)
        for (unsigned id = 1; id <= z_object_count() && treasure_count < ZORK1_TREASURE_COUNT; id++)
            if (award_zork1_treasure(id)) treasures[treasure_count++] = (uint8_t)id;
    if (z_death_penalty() && !(alerted & 1)) {
        *kind = 1;
        return "Dying cost 10 of the 350 points";
    }
    // Entering Hades takes the bell, the black book, the candles and a match:
    // ringing the bell drops the candles and puts them out, so they are lit
    // again from a match during the ceremony. A count of 1 is already empty.
    enum { EXORCISM_LOST = 1u << 20, CANDLES_BURNED = 1u << 24, MATCHES_GONE = 1u << 25 };
    static const uint8_t supplies[] = {ZORK1_BRASS_BELL, ZORK1_BLACK_BOOK, ZORK1_CANDLES, ZORK1_MATCHBOOK};
    bool exorcism_due = !z_global(ZORK1_HADES_CLEARED);
    for (unsigned i = 0; i < sizeof supplies; i++) {
        uint32_t bit = EXORCISM_LOST << i;
        // The bell turns red hot for a while during the ceremony.
        if (object_in_play(supplies[i]) || (supplies[i] == ZORK1_BRASS_BELL && object_in_play(ZORK1_HOT_BELL))) *seen |= bit;
        else if (exorcism_due && (*seen & bit) && !(alerted & bit)) {
            *kind = bit;
            static char reason[48];
            char name[Z_NAME_MAX];
            story_name(0, supplies[i], name);
            reason[0] = 0;
            append_text(reason, sizeof reason, "Lost for good: ");
            append_text(reason, sizeof reason, name);
            return reason;
        }
    }
    if (exorcism_due && z_parent(ZORK1_CANDLES) && !zork1_candle_turns_remaining() && !(alerted & CANDLES_BURNED)) {
        *kind = CANDLES_BURNED;
        return "The candles have burned down";
    }
    if (exorcism_due && z_parent(ZORK1_MATCHBOOK) && z_global(ZORK1_MATCH_COUNT) <= 1 && !z_attr(ZORK1_MATCHBOOK, ATTR_LIT) &&
        !(alerted & MATCHES_GONE)) {
        *kind = MATCHES_GONE;
        return "No match left for the candles";
    }
    for (unsigned i = 0; i < treasure_count; i++) {
        uint32_t bit = 2u << i;
        if (object_in_play(treasures[i])) *seen |= bit;
        else if ((*seen & bit) && !(alerted & bit)) {
            *kind = bit;
            if (treasures[i] == ZORK1_EGG || treasures[i] == ZORK1_CANARY) return "The egg and canary are broken";
            static char reason[48];
            char name[Z_NAME_MAX];
            story_name(0, treasures[i], name);
            reason[0] = 0;
            append_text(reason, sizeof reason, "Lost for good: ");
            append_text(reason, sizeof reason, name);
            return reason;
        }
    }
    return NULL;
}
