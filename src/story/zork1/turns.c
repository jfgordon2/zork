#include "rules.h"
#include "../../chapter.h"
#include "../../visual_state.h"

// What Zork I learns from the player's turns: the cyclops's name, which the
// speech keyboard keeps hidden until the player reads the altar's commandment.

bool zork1_clue_found(const char *response) {
    if (visual_state_cyclops_clue_read() || !text_has(response, "Commandment #12592")) return false;
    visual_state_mark_cyclops_clue_read();
    return true;
}

bool zork1_word_hidden(const char *word) {
    return !visual_state_cyclops_clue_read() && (text_equal(word, "odysseus") || text_equal(word, "ulysses"));
}
