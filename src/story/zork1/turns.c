#include "rules.h"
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
