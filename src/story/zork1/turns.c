#include "rules.h"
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
